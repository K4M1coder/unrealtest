"""Build only the planet terrain material in /Game/ProceduralPlanet/Explorer."""
from pathlib import Path
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary
MEADOW = '/Game/Meadow_Environment_Set/Environment/Landscape/Textures/'
BRUSH = '/Game/Brushify/Materials/Landscape/Textures/'


def weathering():
    """The parameter collection shared with the wind, with the water and snow the materials read."""
    mpc = unreal.load_asset(FOLDER + '/MPC_PlanetWind')
    scalars = list(mpc.get_editor_property('scalar_parameters'))
    known = [str(p.get_editor_property('parameter_name')) for p in scalars]
    added = False
    for name, default in (('GroundSoak', 0.0), ('FoliageSoak', 0.0), ('SnowCover', 0.0), ('WaterForced', -1.0),
                          ('GroundRelief', 1.0)):
        if name not in known:
            p = unreal.CollectionScalarParameter()
            p.set_editor_property('parameter_name', name)
            p.set_editor_property('default_value', default)
            scalars.append(p)
            added = True
    if added:
        mpc.set_editor_property('scalar_parameters', scalars)
        assert unreal.EditorAssetLibrary.save_loaded_asset(mpc, False), 'collection not saved'
    vectors = list(mpc.get_editor_property('vector_parameters'))
    if 'SeaWet' not in [str(p.get_editor_property('parameter_name')) for p in vectors]:
        # What a tsunami has wetted (AProceduralPlanet::UpdateSurge).
        p = unreal.CollectionVectorParameter()
        p.set_editor_property('parameter_name', 'SeaWet')
        p.set_editor_property('default_value', unreal.LinearColor(0, 0, 0, 0))
        mpc.set_editor_property('vector_parameters', vectors + [p])
        assert unreal.EditorAssetLibrary.save_loaded_asset(mpc, False), 'collection not saved'
    return mpc


def new_material(name):
    path = FOLDER + '/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
        MEL.delete_all_material_expressions(material)
        # "Delete all" leaves custom output nodes behind; a second water output stops the compilation.
        for output in list(unreal.ObjectIterator(unreal.MaterialExpressionSingleLayerWaterMaterialOutput)):
            if output.get_outer() == material:
                unreal.log('MATERIAL %s: removing a leftover water output' % name)
                MEL.delete_material_expression(material, output)
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property('tangent_space_normal', False)
    return material


def node(material, cls, x, y, **props):
    expression = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def planet_space(material):
    """Position and normal relative to the planet, whatever its current orientation."""
    local = node(material, unreal.MaterialExpressionLocalPosition, -1500, -300)
    offset = node(material, unreal.MaterialExpressionVectorParameter, -1500, -150,
                  parameter_name='ChunkCenter', use_custom_primitive_data=True, primitive_data_index=0)
    position = node(material, unreal.MaterialExpressionAdd, -1250, -250)
    MEL.connect_material_expressions(local, '', position, 'A')
    MEL.connect_material_expressions(offset, '', position, 'B')
    world_normal = node(material, unreal.MaterialExpressionVertexNormalWS, -1500, 0)
    normal = node(material, unreal.MaterialExpressionTransform, -1250, 0,
                  transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                  transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    MEL.connect_material_expressions(world_normal, '', normal, '')
    return position, normal


def custom(material, code, inputs, outputs, x, y):
    expression = node(material, unreal.MaterialExpressionCustom, x, y, code=code,
                      output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    expression.set_editor_property('inputs', pins)
    extra = []
    for name, kind in outputs:
        pin = unreal.CustomOutput()
        pin.set_editor_property('output_name', name)
        pin.set_editor_property('output_type', kind)
        extra.append(pin)
    expression.set_editor_property('additional_outputs', extra)
    return expression


def to_world_normal(material, source, output, x, y):
    transform = node(material, unreal.MaterialExpressionTransform, x, y,
                     transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                     transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    MEL.connect_material_expressions(source, output, transform, '')
    MEL.connect_material_property(transform, '', unreal.MaterialProperty.MP_NORMAL)


# ---------------------------------------------------------------- terrain
# Photographs of real matter at their real size (T266, docs/ASSETS.md): pack_ground.py, then import_ground.py.
GROUND = FOLDER + '/Ground/T_Ground_'
TEXTURES = {'%s%s' % (layer, kind): '%s%s_%s' % (GROUND, layer, kind) for layer in ('Grass', 'Forest', 'Rock', 'Sand', 'Snow') for kind in 'CN'}
# Side of each picture, cm: that of the matter photographed. All divide 19800 (PlanetDetail::TexturePeriod).
SIZES = {'Grass': 200.0, 'Forest': 300.0, 'Rock': 825.0, 'Sand': 165.0, 'Snow': 200.0}

SNOW = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'Scripts/ProceduralPlanet/explorer/snow.hlsl').read_text(encoding='utf-8')

TERRAIN = SNOW + r'''
// How the ground reads its textures (T252). A picture laid side by side shows its period as rows and lanes. Here the place
// picks which part of the picture it shows: a slow noise cut in eight steps, each with its own shift, two neighbours fading
// into each other. The same shift serves the colour, the height and the normal. Projections that do not count are skipped.
struct FGroundRead
{
    float3 P, W, Dx, Dy;
    float Vast;   // 1 kilometres away: the copy of 50 m wide repeats there like a weave, one of 300 m takes over (T253)
    // Integer hash: frac(sin()) degenerates into patterns far from the origin.
    uint3 Hash(uint3 v)   // pcg3d
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    float Corner(float3 c) { return float(Hash(asuint(int3(c))).x >> 8u) / 16777215.0; }
    float Value(float3 q)
    {
        float3 c = floor(q), f = frac(q);
        f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(lerp(Corner(c), Corner(c + float3(1,0,0)), f.x), lerp(Corner(c + float3(0,1,0)), Corner(c + float3(1,1,0)), f.x), f.y),
                    lerp(lerp(Corner(c + float3(0,0,1)), Corner(c + float3(1,0,1)), f.x), lerp(Corner(c + float3(0,1,1)), Corner(c + float3(1,1,1)), f.x), f.y), f.z);
    }
    // Value noise and its gradient (xyz, then the value), repeating every `count` cells so that it lines up across PT.
    float4 Slope(float3 q, int count)
    {
        float3 c = floor(q), f = frac(q), g = 6.0 * f * (1.0 - f);
        f = f * f * (3.0 - 2.0 * f);
        int3 a = int3(c) % count; a += count * int3(a < 0);
        int3 b = (a + 1) % count;
        float n000 = Corner(float3(a.x, a.y, a.z)), n100 = Corner(float3(b.x, a.y, a.z)), n010 = Corner(float3(a.x, b.y, a.z)), n110 = Corner(float3(b.x, b.y, a.z));
        float n001 = Corner(float3(a.x, a.y, b.z)), n101 = Corner(float3(b.x, a.y, b.z)), n011 = Corner(float3(a.x, b.y, b.z)), n111 = Corner(float3(b.x, b.y, b.z));
        float x00 = lerp(n000, n100, f.x), x10 = lerp(n010, n110, f.x), x01 = lerp(n001, n101, f.x), x11 = lerp(n011, n111, f.x);
        float y0 = lerp(x00, x10, f.y), y1 = lerp(x01, x11, f.y);
        return float4(lerp(lerp(n100 - n000, n110 - n010, f.y), lerp(n101 - n001, n111 - n011, f.y), f.z) * g.x,
                      lerp(x10 - x00, x11 - x01, f.z) * g.y, (y1 - y0) * g.z, lerp(y0, y1, f.z));
    }
    // Slope of the ridges the wind carves in old snow: `cell` cm long, a sixth of that wide. `cell` divides 19800.
    float3 Carved(float3 q, float cell)
    {
        // Whole numbers keep the period of PT; the three rows draw the noise out 6 to 1 along (1,1,1).
        q /= cell;
        float4 s = Slope(float3(4.0 * q.x - 3.0 * q.y, 4.0 * q.y - 3.0 * q.z, 4.0 * q.z - 3.0 * q.x), int(round(19800.0 / cell)));
        float r = 2.0 * s.w - 1.0;
        float3 g = s.xyz * (-2.0 * r / sqrt(r * r + 0.03));
        return float3(4.0 * g.x - 3.0 * g.z, 4.0 * g.y - 3.0 * g.x, 4.0 * g.z - 3.0 * g.y) / cell;
    }
    // xy and zw: the two shifts at this place. mixed: how much of the second.
    float4 Shift(float size, out float mixed)
    {
        float k = Value(P / (size * 2.5)) * 8.0, i = floor(k);
        mixed = smoothstep(0.3, 0.7, k - i);
        return frac(float4(0.754877666, 0.569840296, 0.754877666, 0.569840296) * float4(i, i, i + 1.0, i + 1.0));
    }
    float4 One(Texture2D T, SamplerState Way, float2 uv, float2 gx, float2 gy, float4 shift, float mixed)
    {
        float4 c = 0;
        [branch] if (mixed < 0.999) c = T.SampleGrad(Way, uv + shift.xy, gx, gy) * (1.0 - mixed);
        [branch] if (mixed > 0.001) c += T.SampleGrad(Way, uv + shift.zw, gx, gy) * mixed;
        return c;
    }
    float4 Tri(Texture2D T, SamplerState Way, float3 q, float size)
    {
        float mixed;
        float4 shift = Shift(size, mixed), c = 0;
        float3 a = Dx / size, b = Dy / size;
        q /= size;
        [branch] if (W.x > 0.0) c += One(T, Way, q.yz, a.yz, b.yz, shift, mixed) * W.x;
        [branch] if (W.y > 0.0) c += One(T, Way, q.xz, a.xz, b.xz, shift, mixed) * W.y;
        [branch] if (W.z > 0.0) c += One(T, Way, q.xy, a.xy, b.xy, shift, mixed) * W.z;
        return c;
    }
    // Colour: the true size near the eye, a much larger copy mixed in with the distance.
    float4 Both(Texture2D T, SamplerState Way, float3 q, float size, float away)
    {
        float4 c = Tri(T, Way, q, size);
        [branch] if (away > 0.0)
        {
            float4 big = 0;
            [branch] if (Vast < 1.0) big += Tri(T, Way, P, size * 7.3) * (1.0 - Vast);
            [branch] if (Vast > 0.0) big += Tri(T, Way, P, size * 47.0) * Vast;
            c = lerp(c, big, away);
        }
        return c;
    }
    float3 Bump(Texture2D T, SamplerState Way, float3 q, float size)
    {
        float mixed;
        float4 shift = Shift(size, mixed);
        float3 a = Dx / size, b = Dy / size, bump = 0;
        q /= size;
        [branch] if (W.x > 0.0) bump.yz += (One(T, Way, q.yz, a.yz, b.yz, shift, mixed).rg * 2.0 - 1.0) * W.x;
        [branch] if (W.y > 0.0) bump.xz += (One(T, Way, q.xz, a.xz, b.xz, shift, mixed).rg * 2.0 - 1.0) * W.y;
        [branch] if (W.z > 0.0) bump.xy += (One(T, Way, q.xy, a.xy, b.xy, shift, mixed).rg * 2.0 - 1.0) * W.z;
        return bump;
    }
};
FGroundRead Read;
float3 n = normalize(N);
// On a steep facet the smoothed normal looks elsewhere, and its projection draws the texture out: follow the facet.
float3 facet = cross(ddx(PT), ddy(PT));
facet *= (dot(facet, n) < 0.0 ? -1.0 : 1.0) / max(length(facet), 1e-6);
// From afar a cliff is one or two quads high: its corners average it with the flat ground above and below, and light and
// rock drawn between them make saw teeth. There the facet tells how steep the ground is. Which way it faces stays smooth:
// where a cliff runs across the grid, one facet in two looks aside and would draw stripes.
float3 zenith = normalize(P);
float3 facing = n - zenith * dot(n, zenith);
float upright = dot(facet, zenith);
float3 leaning = zenith * upright + facing / max(length(facing), 1e-4) * sqrt(saturate(1.0 - upright * upright));
n = normalize(lerp(n, leaning, smoothstep(15000.0, 40000.0, length(Camera)) * smoothstep(0.985, 0.88, dot(facet, n)) * smoothstep(0.02, 0.1, length(facing))));
float3 side = normalize(lerp(n, facet, smoothstep(0.92, 0.65, dot(facet, n))));
float3 w = pow(abs(side), 4.0);
w /= (w.x + w.y + w.z);
w = max(w - 0.03, 0.0);
w /= (w.x + w.y + w.z);
float dist = length(Camera);

// Trace only the dominant projection near the camera. Blend out before the
// projection or material changes to avoid popping at a boundary. Camera, N
// and the wrapped PT coordinates are all in the rotating terrain frame.
float3 reliefPT = PT;
float3 ray = Camera / max(dist, 0.01);
float incidence = saturate(-dot(ray, n));
float dominant = max(w.x, max(w.y, w.z));
float strength = (1.0 - smoothstep(350.0, 900.0, dist)) * smoothstep(0.55, 0.95, dominant)
               * smoothstep(0.10, 0.32, incidence)
               * (1.0 - smoothstep(0.05, 0.4, Snow + SnowCover)) * Relief;
float3 dx = ddx(PT), dy = ddy(PT);
Read.Vast = smoothstep(50000.0, 180000.0, dist); Read.P = P; Read.W = w; Read.Dx = dx; Read.Dy = dy;
[branch] if (strength > 0.001)
{
    float stony = saturate(max(Weights.r * 1.2, (1.0 - dot(n, normalize(P))) * 5.0 - 0.45));
    bool rockLayer = stony > 0.5;
    bool sandLayer = !rockLayer && Weights.b > 0.38;
    bool forestLayer = !rockLayer && Weights.g > 0.75;
    float period = rockLayer ? @Rock : sandLayer ? @Sand : forestLayer ? @Forest : @Grass;
    float thickness = rockLayer ? 14.0 : sandLayer ? 2.0 : 1.4;
    int layers = rockLayer ? 20 : 8;
    float stride = 1.0 / layers;
    strength *= smoothstep(0.0, 0.35, abs(stony - 0.5));
    if (!rockLayer) strength *= smoothstep(0.0, 0.20, abs(Weights.b - 0.38));
    if (!rockLayer && !sandLayer) strength *= smoothstep(0.0, 0.16, abs(Weights.g - 0.75));
    float3 travel = (ray + n * incidence) * (strength * thickness / max(incidence, 0.25));
    #define PLANET_UV(X) ((dominant == w.z ? (X).xy : (dominant == w.x ? (X).yz : (X).xz)) / period)
    float2 gx = PLANET_UV(dx), gy = PLANET_UV(dy);
    float2 beginUV = PLANET_UV(PT - travel * 0.5);
    float2 spanUV = PLANET_UV(travel);
    #undef PLANET_UV
    float mixed;
    float4 shift = Read.Shift(period, mixed);
    float depth = 1.0;
    float previous = 1.0;
    [loop] for (int layer = 0; layer <= layers; ++layer)
    {
        float t = layer * stride;
        float2 uv = beginUV + spanUV * t;
        float h;
        [branch] if (rockLayer) h = Read.One(RockC, RockCSampler, uv, gx, gy, shift, mixed).a;
        else if (sandLayer) h = Read.One(SandC, SandCSampler, uv, gx, gy, shift, mixed).a;
        else if (forestLayer) h = Read.One(ForestC, ForestCSampler, uv, gx, gy, shift, mixed).a;
        else h = Read.One(GrassC, GrassCSampler, uv, gx, gy, shift, mixed).a;
        float gap = 1.0 - h - t;
        if (gap <= 0.0)
        {
            depth = max(0.0, t + stride * gap / max(previous - gap, 0.00001));
            break;
        }
        previous = gap;
    }
    reliefPT += travel * (depth - 0.5);
}

// PT is the position wrapped by the period of the textures (a whole number of times the side of each picture): far from
// the planet centre P has coarse 32-bit digits, PT keeps the fine ones and lines up from one square to the next.
// The larger copies, the noises and the macro colour are too coarse to care and use P.
// Up close only the true-size copy: a much larger one underfoot reads as stretched blades.
float away = saturate((dist - 700.0) / 3500.0) * 0.8;
#define BLEND(T, S) Read.Both(T, T##Sampler, reliefPT, S, away)

// Which layers this place needs: the others are not read.
float steep = saturate((1.0 - dot(n, normalize(P))) * 5.0 - 0.45);
// On a living world a dark tint is a volcano: bare rock and cinder. A dead one says itself whether it burns: the plains of a moon
// are as dark, and lava ran there (T267).
float volcano = Barren > 0.5 ? Fire : 1.0 - smoothstep(0.30, 0.45, TintRG.x);
float sandAmount = saturate(Weights.b * 1.3);
float rockAmount = saturate(max(Weights.r * 1.2, steep));
bool sandy = sandAmount > 0.0 && rockAmount < 1.0, stony2 = rockAmount > 0.0 || volcano > 0.0;
bool grown = sandAmount < 1.0 && rockAmount < 1.0, snowy = Snow > 0.17 || SnowCover > 0.0;
// Alpha: the height of the grass, of the leaves and of the sand. The rock has its own map.
float4 grass4 = 0, forest4 = 0, sand4 = 0;
float3 rock = 0, snow = 0;
float crag = 0;
[branch] if (grown) { grass4 = BLEND(GrassC, @Grass); forest4 = BLEND(ForestC, @Forest); }
[branch] if (sandy) sand4 = BLEND(SandC, @Sand);
[branch] if (stony2) { float4 rock4 = BLEND(RockC, @Rock); rock = rock4.rgb; crag = rock4.a; }
[branch] if (snowy) snow = BLEND(SnowC, @Snow).rgb;
float3 grass = grass4.rgb, forest = forest4.rgb, sand = sand4.rgb;

// Two layers never fade into each other like glass: where they meet, whatever stands higher shows and the other fills
// the hollows. Noise from a hand to twelve metres wide keeps the edge from following the mesh; each size goes out when a
// pixel covers it. Only from kilometres away is it a plain mix.
float pixel = max(length(dx), length(dy));
float standing = 1.0 - smoothstep(300.0, 1000.0, pixel);
float ragged = 0.0;
[branch] if (standing > 0.0)
{
    float4 size = float4(17.0, 60.0, 250.0, 1200.0);
    float4 share = float4(0.25, 0.3, 0.25, 0.2) * (1.0 - smoothstep(0.25, 0.7, pixel / size));
    [branch] if (share.x > 0.0) ragged += share.x * (Read.Value(P / size.x) - 0.5);
    [branch] if (share.y > 0.0) ragged += share.y * (Read.Value(P / size.y) - 0.5);
    [branch] if (share.z > 0.0) ragged += share.z * (Read.Value(P / size.z) - 0.5);
    ragged += share.w * (Read.Value(P / size.w) - 0.5);
    ragged *= 0.9 / max(dot(share, 1.0), 0.35);
}
#define SETTLE(A, TOP, UNDER) lerp(A, smoothstep(0.36, 0.64, (A) + ((TOP) - (UNDER) + ragged) * min(1.0, 4.0 * (A) * (1.0 - (A)))), standing)

// Very large colour drift: patches of dry and fresh ground.
// Noise, not a picture stretched over it: the fissures of the rock, 230 m wide, drew cracked mud over the meadows (T266).
float drift = 0.65 * Read.Value(P / 23000.0) + 0.35 * Read.Value(P / 6100.0), drift2 = 0.6 * Read.Value(P / 7300.0) + 0.4 * Read.Value(P / 1700.0);
float macro = 0.22 * (0.45 + 1.1 * drift);
float macro2 = 0.25 * (0.45 + 1.1 * drift2);
float lush = saturate(Weights.g + (macro2 - 0.25) * 0.8);

// Living grass sends back a quarter less red than green, dry grass a little more. The picture has as much of each and
// hardly any blue: khaki (T261). Its grain and light are kept, not its hue. Fresh and dry patches, forty to two hundred metres.
float fresh = saturate(lush + (Read.Value(P / 19000.0) * 0.6 + Read.Value(P / 4100.0) * 0.4 - 0.5) * 1.5);
grass = lerp(dot(grass, float3(0.3, 0.59, 0.11)), grass, 0.2);
float3 meadow = grass * lerp(float3(1.26, 1.08, 0.70), float3(0.50, 0.72, 0.34), fresh);
float leaves = smoothstep(0.55, 0.95, lush);
// Under trees what shows between the leaves is dark humus and thin moss, not the blades of a meadow.
meadow = lerp(meadow, dot(meadow, float3(0.3, 0.59, 0.11)) * float3(0.62, 0.55, 0.38), 0.75 * leaves);
leaves = SETTLE(leaves, forest4.a, grass4.a);
// Last year's leaves have lost most of their colour.
forest = lerp(dot(forest, float3(0.3, 0.59, 0.11)) * float3(1.12, 0.98, 0.74), forest, 0.45);
float standsAt = lerp(grass4.a, forest4.a, leaves);   // height of what lies there
float3 ground = lerp(meadow, forest * float3(0.62, 0.80, 0.45), leaves);
ground *= 0.75 + macro * 1.1;
// Past the dense trees (700 m) one in sixteen is left: between them a wood is its crowns, not the dead leaves under
// them. Savanna (light tint) and marsh (dark tint) keep their open ground.
float wood = smoothstep(0.42, 0.62, Weights.g) * smoothstep(0.58, 0.68, TintRG.x) * (1.0 - smoothstep(1.05, 1.20, TintRG.x));
float crowns = 0.25 * (0.4 + 1.2 * Read.Value(P / 1100.0));
float3 canopy = float3(0.028, 0.050, 0.017) * (0.7 + macro * 1.1) * (0.45 + 2.2 * crowns);
// Damp or not, hardly a tree grows where the snow stays (the snow biome starts at 0.5).
wood *= smoothstep(45000.0, 90000.0, dist) * (1.0 - smoothstep(0.42, 0.55, Snow));
ground = lerp(ground, canopy, wood);

sandAmount = SETTLE(sandAmount, sand4.a, standsAt);
standsAt = lerp(standsAt, sand4.a, sandAmount);
ground = lerp(ground, sand * float3(1.20, 1.05, 0.82), sandAmount);

// Rock strata follow the altitude.
float altitude = length(P) - PlanetRadius;
// Under the sea nothing shows: the bed keeps its own look, neither darkened by water nor ever snowed on.
float sunk = saturate(-altitude / 40.0);
// The swell washes the foot of the shore: no snow holds there either.
float washed = 1.0 - saturate((altitude - 10.0) / 70.0);
// Beds of uneven tone, bent a little, one passing into the next over a hand or two: a hard step drew level lines (T253).
float strata = 1.0;
float3 weathered = float3(1.02, 0.94, 0.85);
[branch] if (rockAmount > 0.0)
{
    float bed = (altitude + 260.0 * (Read.Value(P / 1900.0) - 0.5)) / 260.0, layer = floor(bed);
    float2 tone = frac(sin(float2(layer, layer + 1.0) * 12.9898) * 43758.5453);
    // Thinner than a pixel, the beds draw a weave: from there on, their mean tone.
    strata = 0.82 + 0.3 * lerp(lerp(tone.x, tone.y, smoothstep(0.7, 1.0, bed - layer)), 0.5, smoothstep(40.0, 130.0, pixel));
    // Old faces are stained, fresh breaks pale: tones a few metres wide, warmer here, colder there.
    // Turned off the axes, and each size gone when a pixel covers it: the cells of the noise lined up on far cliffs.
    float3 askew = float3(dot(P, float3(0.48, 0.6, 0.64)), dot(P, float3(-0.8, 0.6, 0.0)), dot(P, float3(-0.36, -0.52, 0.77)));
    float3 kept = float3(0.35, 0.4, 0.25) * (1.0 - smoothstep(0.08, 0.3, pixel / float3(9100.0, 1300.0, 290.0)));
    float stain = 0.5 + kept.x * (Read.Value(askew / 9100.0) - 0.5);
    [branch] if (kept.y > 0.0) stain += kept.y * (Read.Value(askew / 1300.0) - 0.5);
    [branch] if (kept.z > 0.0) stain += kept.z * (Read.Value(askew / 290.0) - 0.5);
    weathered = lerp(float3(1.08, 0.94, 0.78), float3(0.92, 0.95, 0.96), smoothstep(0.3, 0.7, Read.Value(askew / 47000.0))) * lerp(0.74, 1.22, stain);
    // Water runs down the steep faces and leaves dark streaks: noise drawn out along the fall line.
    float run = Read.Value(zenith * (PlanetRadius + altitude * 0.06) / 75.0) * 0.65 + Read.Value(zenith * (PlanetRadius + altitude * 0.1) / 28.0) * 0.35;
    // Neither rain nor lichen where there is no life, and hardly a bed.
    strata = lerp(strata, 1.0, 0.6 * Barren);
    weathered *= 1.0 - 0.42 * (1.0 - Barren) * smoothstep(0.5, 0.75, run) * smoothstep(0.35, 0.65, stain) * smoothstep(0.75, 0.45, dot(n, zenith)) * (1.0 - smoothstep(12.0, 40.0, pixel));
    // Lichen on what lies open to the sky, never on sand countries' bare stone (light tint).
    float lichen = smoothstep(0.56, 0.7, Read.Slope(PT / 22.0, 900).w * 0.5 + Read.Value(P / 170.0) * 0.5);
    lichen *= smoothstep(0.35, 0.8, dot(n, zenith)) * (1.0 - sandAmount) * (1.0 - volcano) * (1.0 - Barren) * (1.0 - smoothstep(5.0, 16.0, pixel));
    weathered = lerp(weathered, weathered * float3(0.78, 0.84, 0.55), lichen * 0.7);
}
rockAmount = SETTLE(rockAmount, crag, standsAt);
standsAt = lerp(standsAt, crag, rockAmount);
ground = lerp(ground, rock * strata * weathered, rockAmount);

// A trace of snow weight must not bleach the meadow: it starts to show where the grass thins out.
float snowAmount = saturate(smoothstep(0.18, 0.6, Snow) - steep * 0.8) * (1.0 - washed);
// Crowns shed most of theirs: from the air a cold wood stays dark in a white country.
snowAmount *= 1.0 - 0.8 * wood;
snowAmount = SETTLE(snowAmount, 0.5, standsAt);
// Fresh snow is nearly uniform: keep only a hint of the texture's dark pebbles.
snow = lerp(float3(0.74, 0.76, 0.80), snow, 0.05);
ground = lerp(ground, snow * 1.15, snowAmount);

// A volcano is bare rock and cinder: no blade of grass shows through.
ground = lerp(ground, lerp(0.35, dot(lerp(rock, sand, Barren * sandAmount), float3(0.3, 0.59, 0.11)), 0.8) * float3(1.0, 0.95, 0.93) * (0.55 + 0.9 * macro), volcano);

// Colour proper to the biome: straw savanna, black scoria, blue ice.
ground *= float3(TintRG, TintB.x);

// Water and snow (docs/specs/humidite.md): what the place holds (TintB.y), plus what the weather added.
// The damp of the bank, given at the foot of a cliff one quad high, does not climb to its top and make it shine.
float damp = lerp(TintB.y, min(TintB.y, 0.4), saturate(steep) * smoothstep(15000.0, 40000.0, dist));
float water = Forced >= 0.0 ? saturate(Forced) : saturate(damp + Soak);
water = lerp(water, 0.1, sunk);
// What a tsunami laid bare or flooded stays wet for some minutes (AProceduralPlanet::UpdateSurge): height it reached, and how wet still.
float drained = SeaWet.y * (1.0 - smoothstep(SeaWet.x - 60.0, SeaWet.x + 20.0, altitude + 50.0 * (macro - 0.5)));
water = max(water, 0.92 * drained);
float parched = (1.0 - smoothstep(0.02, 0.1, water)) * (1.0 - snowAmount) * (1.0 - wood);
ground = lerp(ground, dot(ground, float3(0.3, 0.59, 0.11)) * float3(1.35, 1.2, 0.98), parched * 0.7);
// Snow holds its water without darkening like earth, and has no pools: they drew grey stains on it (T253).
ground *= 1.0 - saturate((water - 0.2) / 0.65) * 0.55 * (1.0 - 0.85 * snowAmount);
// The ocean draws the sheet that runs up the beach (PlanetSurge::Swash); the sand it has just left shines.
float film = 0.6 * drained * sandAmount * (1.0 - rockAmount);
if (altitude > -40.0 && altitude < 110.0 && sandAmount > 0.0 && Forced < 0.0 && SurfHs > 0.0)
{
    float omega = 6.28318530718 / max(SurfPeriod, 0.5);
    float phase = omega * Time;
    float group = 0.8 + 0.2 * sin(phase / 6.0);
    float reach = min(90.0, SurfHs * 0.85) * group;
    float edge = altitude + 6.0 * (sand.r - 0.5);
    film = max(film, (1.0 - smoothstep(reach - 6.0, reach + 6.0, edge))
         * sandAmount * (1.0 - rockAmount) * (1.0 - sunk));
    ground *= 1.0 - 0.22 * film;
}
float level = dot(n, normalize(P));
// Hollows: two octaves of value noise; they widen as the ground takes more water.
float hollow = 0;
for (int o = 0; o < 2; ++o)
{
    hollow += (o ? 0.35 : 0.65) * Read.Value(P / (o ? 67.0 : 210.0));
}
float filled = smoothstep(0.75, 1.0, water);
float puddle = saturate(filled * 4.0) * saturate((level - 0.97) * 60.0) * smoothstep(0.02, -0.04, hollow - 0.3 - filled * 0.18);
// The sea covers what lies below it: no puddle there, and nothing to shine like one.
puddle *= 1.0 - sunk;
// Sand drinks: it darkens evenly, without pools. They drew a camouflage on every wet beach (T251).
puddle *= (1.0 - 0.9 * sandAmount) * (1.0 - snowAmount);
// From the air the grass and the crowns hide the water at their feet: a wet country is dark, not a mirror; a few glints stay.
float hidden = smoothstep(15000.0, 60000.0, dist) * (1.0 - sandAmount) * (1.0 - rockAmount);
puddle *= 1.0 - 0.85 * hidden;
ground *= 1.0 - puddle * 0.35;
// Settled snow by stage: dusting, patches, blanket, deep. The forest canopy keeps part of it off the floor.
float snowDepth;
float shelter = 0.3 * smoothstep(0.55, 0.95, lush);
SnowLaw.Mask(SnowCover, level, shelter, PT, snowDepth);
// Same law, but the edge follows the ground: thin snow settles between the blades, leaves and stones, whatever stands
// out stays bare. The last of the cover closes over everything.
float relief = dot(ground, float3(0.3, 0.59, 0.11));
relief = saturate(relief / (relief + 0.10));
float settled = (SnowCover * SnowLaw.Lean(SnowCover, level) * (1.0 - shelter) - SnowLaw.Noise(PT, SnowCover) * 0.9) / lerp(0.34, 0.1, smoothstep(0.15, 0.65, SnowCover));
float cover = saturate(settled * lerp(0.16, 1.0, SnowCover * SnowCover) + (0.55 - relief) * 1.8 * (1.0 - SnowCover) * step(0.01, SnowCover));
cover *= smoothstep(-2.5, 0.5, settled);
// A dusting is grains with the ground between them, not white paint: no patch with a sharp outline.
float grains = SnowLaw.Value(PT / 1.1) * 0.6 + SnowLaw.Value(PT / 0.45) * 0.4;
cover *= lerp(smoothstep(0.25, 0.75, grains + cover * 0.25), 1.0, smoothstep(0.25, 0.7, SnowCover));
// A volcano's ground (dark tint) is warm: it melts what falls.
cover *= (1.0 - volcano) * (1.0 - washed) * (1.0 - sunk) * (1.0 - 0.6 * wood);
ground = lerp(ground, snow * 1.15, cover);
snowAmount = max(snowAmount, cover);
// Thick snow rounds the ground off: the detail normals fade.
float smoothing = saturate(snowDepth / 18.0) * cover;

// Detail normals, same projections and same shifts (whiteout blend). From afar the cliffs keep the relief of the larger copy.
float3 gN = 0, rN = 0, sN = 0, nN = 0, fN = 0;
[branch] if (grown) { gN = Read.Bump(GrassN, GrassNSampler, reliefPT, @Grass); fN = Read.Bump(ForestN, ForestNSampler, reliefPT, @Forest); }
[branch] if (sandy) sN = Read.Bump(SandN, SandNSampler, reliefPT, @Sand);
[branch] if (stony2)
{
    rN = Read.Bump(RockN, RockNSampler, reliefPT, @Rock);
    [branch] if (away > 0.0) 
    {
        [branch] if (Read.Vast < 1.0) rN += Read.Bump(RockN, RockNSampler, P, 7.3 * @Rock) * away * 0.8 * (1.0 - Read.Vast);
        [branch] if (Read.Vast > 0.0) rN += Read.Bump(RockN, RockNSampler, P, 47.0 * @Rock) * away * 0.8 * Read.Vast;
    }
}
[branch] if (snowy) nN = Read.Bump(SnowN, SnowNSampler, reliefPT, @Snow);
float3 detail = lerp(gN, fN, leaves);
detail = lerp(detail, sN, sandAmount);
detail = lerp(detail, rN * 1.4, rockAmount);
// Snow is smooth where it fell and carved where the wind blows. The pits of the picture, all of one size, only show at
// the feet and in places; ridges 36 cm and 1 m wide do the rest, each going out when a pixel covers it (T253).
[branch] if (snowAmount > 0.0)
{
    float exposed = smoothstep(0.35, 0.7, Read.Value(P / 2700.0) * 0.7 + Read.Value(P / 640.0) * 0.3) * (1.0 - smoothing);
    float3 carved = 0;
    float3 seen = (1.0 - smoothstep(0.15, 0.5, pixel / float3(36.0, 99.0, 16.0))) * float3(exposed, exposed, 0.35 + 0.65 * exposed);
    [branch] if (seen.x > 0.0) carved += Read.Carved(PT, 220.0) * 3.0 * seen.x;
    [branch] if (seen.z > 0.0) carved += Read.Carved(PT.yzx, 99.0) * 0.6 * seen.z;
    [branch] if (seen.y > 0.0) carved += Read.Carved(PT, 600.0) * 9.0 * seen.y;
    carved = n * dot(carved, n) - carved;
    float pits = 0.32 * smoothstep(0.45, 0.75, Read.Value(P / 410.0)) * (1.0 - smoothstep(600.0, 2500.0, dist));
    detail = lerp(detail, nN * pits + carved, snowAmount);
}
float fade = 1.0 - saturate((dist - 4000.0) / 20000.0) * 0.7;
NormalOut = normalize(n + detail * 0.9 * fade * (1.0 - 0.8 * smoothing));

Roughness = lerp(0.92, 0.78, rockAmount);
Roughness = lerp(Roughness, lerp(0.3, 0.8, hidden), smoothstep(0.45, 0.85, water));
Roughness = lerp(Roughness, 0.55, snowAmount);
Roughness = lerp(Roughness, 0.13, film * (1.0 - cover));
Roughness = lerp(Roughness, 0.04, puddle * (1.0 - cover));
Roughness = lerp(Roughness, 0.9, sunk);
NormalOut = normalize(lerp(NormalOut, n, puddle * (1.0 - cover)));
// Dry earth, sand and dust hold the light between their grains: with the reflection of a smooth solid, a low sun made dry
// ground shine like a wet one (T249). Water gives the sheen back.
Shine = lerp(0.03, 0.5, saturate(max(max(smoothstep(0.15, 0.5, water), film), max(puddle, sunk))));
Shine = lerp(Shine, 0.35, snowAmount);
// Lava in the cracks of the volcano: thin ridges of noise, only in some stretches, dull red at the rims, orange inside.
Glow = 0;
if (volcano > 0.01)
{
    float3 bent = P + 90.0 * (float3(SnowLaw.Value(P / 130.0), SnowLaw.Value(P.yzx / 130.0), SnowLaw.Value(P.zxy / 130.0)) - 0.5);
    float ridge = abs(SnowLaw.Value(bent / 420.0) - 0.5);
    float field = smoothstep(0.56, 0.74, SnowLaw.Value(P / 5200.0));
    float width = 0.012 + 0.02 * SnowLaw.Value(P / 170.0);
    float hot = (1.0 - smoothstep(0.0, width, ridge)) * field * volcano;
    float crust = 1.0 - smoothstep(width, width * 4.0, ridge) * 1.0;
    Glow = (float3(6.0, 1.1, 0.12) * hot * hot + float3(1.2, 0.08, 0.0) * hot) * (0.5 + 0.8 * SnowLaw.Value(P / 23.0));
    // From afar the cracks are thinner than a pixel: they would sparkle.
    Glow *= 1.0 - smoothstep(40000.0, 160000.0, dist);
    ground = lerp(ground, ground * 0.35, crust * field * volcano);
}
return ground;
'''

# The worlds without life (T267): instances of the same material with their own pictures of dust and of rock, and their sizes.
WORLDS = {'MI_Terrain_Moon': ('Regolith', 330.0, 'Bare', 275.0, 0.0), 'MI_Terrain_Volcano': ('Cinder', 165.0, 'Bare', 275.0, 1.0),
          'MI_Terrain_Dry': ('Sand', 165.0, 'Bare', 275.0, 0.0)}
for layer, size in list(SIZES.items()) + [(w[0], w[1]) for w in WORLDS.values()] + [(w[2], w[3]) for w in WORLDS.values()]:
    assert 19800.0 % size == 0.0, layer
for layer, size in SIZES.items():
    TERRAIN = TERRAIN.replace('@' + layer, layer + 'Size' if layer in ('Rock', 'Sand') else repr(size))
assert '@' not in TERRAIN

terrain = new_material('M_PlanetTerrain')
position, normal = planet_space(terrain)
# Both looks of the ground, its own and that of the coarser square, travel with each vertex (UPlanetGroundMesh); Blend says how much of the second.
# Blended before the triangles are drawn: a square that takes over from another is its very picture, light and colours too (T319).
vertex = node(terrain, unreal.MaterialExpressionVertexColor, -2300, 200)
blend = node(terrain, unreal.MaterialExpressionScalarParameter, -2300, 60, parameter_name='Blend', default_value=0.0,
             use_custom_primitive_data=True, primitive_data_index=9)
uvs = {i: node(terrain, unreal.MaterialExpressionTextureCoordinate, -2300, 350 + i * 80, coordinate_index=i) for i in range(8)}
own = node(terrain, unreal.MaterialExpressionLocalPosition, -2300, -200)
own.set_editor_property('included_offsets', unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
centre = node(terrain, unreal.MaterialExpressionVectorParameter, -2300, -100, parameter_name='ChunkCenter', use_custom_primitive_data=True, primitive_data_index=0)


def blended(kind, code, sources, x, y):
    expression = custom(terrain, code, list(sources), [], x, y)
    expression.set_editor_property('output_type', kind)
    for pin, (source, output) in sources.items():
        assert MEL.connect_material_expressions(source, output, expression, pin), pin
    return expression


def to_pixels(source, x, y):
    carried = node(terrain, unreal.MaterialExpressionVertexInterpolator, x, y)
    assert MEL.connect_material_expressions(source, '', carried, '')
    return carried


FLOAT3, FLOAT4 = unreal.CustomMaterialOutputType.CMOT_FLOAT3, unreal.CustomMaterialOutputType.CMOT_FLOAT4
look = {'Normal': (FLOAT3, 'return lerp(N, float3(A.y, B.xy), Blend);', {'N': (normal, ''), 'A': (uvs[0], ''), 'B': (uvs[3], ''), 'Blend': (blend, '')}),
        'Weights': (FLOAT4, 'return lerp(float4(Rgb, Snow), float4(A.xy, B.xy), Blend);', {'Rgb': (vertex, ''), 'Snow': (vertex, 'A'), 'A': (uvs[4], ''), 'B': (uvs[5], ''), 'Blend': (blend, '')}),
        'Tint': (FLOAT4, 'return lerp(float4(Rg.xy, Ba.xy), float4(A.xy, B.xy), Blend);', {'Rg': (uvs[1], ''), 'Ba': (uvs[2], ''), 'A': (uvs[6], ''), 'B': (uvs[7], ''), 'Blend': (blend, '')})}
look = {name: to_pixels(blended(kind, code, sources, -2000, 200 * i), -1700, 200 * i) for i, (name, (kind, code, sources)) in enumerate(look.items())}
rise = node(terrain, unreal.MaterialExpressionTransform, -1700, -500, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
            transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
assert MEL.connect_material_expressions(blended(FLOAT3, 'return normalize(Place + Centre) * (A.x * Blend);',
                                                {'Place': (own, ''), 'Centre': (centre, ''), 'A': (uvs[0], ''), 'Blend': (blend, '')}, -2000, -500), '', rise, '')


def part(source, channels, x, y):
    mask = node(terrain, unreal.MaterialExpressionComponentMask, x, y, **{c: c in channels for c in 'rgba'})
    assert MEL.connect_material_expressions(source, '', mask, '')
    return mask


camera = node(terrain, unreal.MaterialExpressionSubtract, -1000, 350)
world = node(terrain, unreal.MaterialExpressionWorldPosition, -1250, 400)
eye = node(terrain, unreal.MaterialExpressionCameraPositionWS, -1250, 520)
MEL.connect_material_expressions(world, '', camera, 'A')
MEL.connect_material_expressions(eye, '', camera, 'B')
# The radius and the wrapped texture offset come with each square (primitive data 3 and 4 to 6, set by the C++).
radius = node(terrain, unreal.MaterialExpressionScalarParameter, -1000, 500, parameter_name='PlanetRadius', default_value=10000000.0,
              use_custom_primitive_data=True, primitive_data_index=3)
local_texture = node(terrain, unreal.MaterialExpressionLocalPosition, -1500, -550)
texture_offset = node(terrain, unreal.MaterialExpressionVectorParameter, -1500, -400, parameter_name='TextureOffset',
                      use_custom_primitive_data=True, primitive_data_index=4)
texture_position = node(terrain, unreal.MaterialExpressionAdd, -1250, -450)
MEL.connect_material_expressions(local_texture, '', texture_position, 'A')
MEL.connect_material_expressions(texture_offset, '', texture_position, 'B')

names = ['P', 'PT', 'N', 'Weights', 'Snow', 'Camera', 'PlanetRadius', 'TintRG', 'TintB', 'Soak', 'SnowCover', 'Forced', 'Relief',
         'Time', 'SurfHs', 'SurfPeriod', 'RockSize', 'SandSize', 'Barren', 'Fire', 'SeaWet'] + list(TEXTURES)
shader = custom(terrain, TERRAIN, names,
                [('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Roughness', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Shine', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Glow', unreal.CustomMaterialOutputType.CMOT_FLOAT3)], -600, 0)
assert MEL.connect_material_expressions(position, '', shader, 'P')
assert MEL.connect_material_expressions(texture_position, '', shader, 'PT')
assert MEL.connect_material_expressions(look['Normal'], '', shader, 'N')
assert MEL.connect_material_expressions(part(look['Weights'], 'rgb', -1250, 200), '', shader, 'Weights')
assert MEL.connect_material_expressions(part(look['Weights'], 'a', -1250, 280), '', shader, 'Snow')
local_ray = node(terrain, unreal.MaterialExpressionTransform, -800, 350,
                 transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                 transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
assert MEL.connect_material_expressions(camera, '', local_ray, '')
assert MEL.connect_material_expressions(local_ray, '', shader, 'Camera')
assert MEL.connect_material_expressions(radius, '', shader, 'PlanetRadius')
assert MEL.connect_material_expressions(node(terrain, unreal.MaterialExpressionTime, -1250, 1300), '', shader, 'Time')
for index, pin in ((7, 'SurfHs'), (8, 'SurfPeriod')):
    scalar = node(terrain, unreal.MaterialExpressionScalarParameter, -1250, 1400 + (index - 7) * 90,
                  parameter_name=pin, default_value=0.0, use_custom_primitive_data=True, primitive_data_index=index)
    assert MEL.connect_material_expressions(scalar, '', shader, pin), pin
for index, (pin, parameter) in enumerate((('Soak', 'GroundSoak'), ('SnowCover', 'SnowCover'), ('Forced', 'WaterForced'),
                                          ('Relief', 'GroundRelief'), ('SeaWet', 'SeaWet'))):
    value = node(terrain, unreal.MaterialExpressionCollectionParameter, -1250, 1000 + index * 90,
                 collection=weathering(), parameter_name=parameter)
    assert MEL.connect_material_expressions(value, '', shader, pin), pin
for index, (pin, channels) in enumerate((('TintRG', 'rg'), ('TintB', 'ba'))):
    assert MEL.connect_material_expressions(part(look['Tint'], channels, -1250, 830 + index * 80), '', shader, pin), pin
for i, (pin, path) in enumerate(TEXTURES.items()):
    texture = unreal.load_asset(path)
    obj = node(terrain, unreal.MaterialExpressionTextureObjectParameter, -1000, 650 + i * 90, texture=texture, parameter_name=pin,
               sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if pin.endswith('N') else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    assert MEL.connect_material_expressions(obj, '', shader, pin), pin
for i, (pin, value) in enumerate((('RockSize', SIZES['Rock']), ('SandSize', SIZES['Sand']), ('Barren', 0.0), ('Fire', 0.0))):
    scalar = node(terrain, unreal.MaterialExpressionScalarParameter, -1500, 1000 + i * 90, parameter_name=pin, default_value=value)
    assert MEL.connect_material_expressions(scalar, '', shader, pin), pin
# Connecting a material output triggers compilation. Wire all inputs first.
assert MEL.connect_material_property(rise, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
assert MEL.connect_material_property(shader, 'Glow', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
assert MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_BASE_COLOR)
assert MEL.connect_material_property(shader, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
assert MEL.connect_material_property(shader, 'Shine', unreal.MaterialProperty.MP_SPECULAR)
to_world_normal(terrain, shader, 'NormalOut', -200, 250)
MEL.recompile_material(terrain)

if __name__ == '__main__':
    assert unreal.EditorAssetLibrary.save_loaded_asset(terrain, False)
    for name, (dust, dust_size, stone, stone_size, fire) in WORLDS.items():
        path = FOLDER + '/' + name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            instance = unreal.load_asset(path)
        else:
            instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(instance, terrain)
        for layer, picture in (('Sand', dust), ('Rock', stone)):
            for kind in 'CN':
                assert MEL.set_material_instance_texture_parameter_value(instance, layer + kind, unreal.load_asset('%s%s_%s' % (GROUND, picture, kind))), picture
        for pin, value in (('RockSize', stone_size), ('SandSize', dust_size), ('Barren', 1.0), ('Fire', fire)):
            assert MEL.set_material_instance_scalar_parameter_value(instance, pin, value), pin
        MEL.update_material_instance(instance)
        assert unreal.EditorAssetLibrary.save_loaded_asset(instance, False), name
