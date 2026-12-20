"""Creates the planet terrain and ocean materials in /Game/ProceduralPlanet/Explorer."""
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
    for name, default in (('GroundSoak', 0.0), ('FoliageSoak', 0.0), ('SnowCover', 0.0), ('WaterForced', -1.0)):
        if name not in known:
            p = unreal.CollectionScalarParameter()
            p.set_editor_property('parameter_name', name)
            p.set_editor_property('default_value', default)
            scalars.append(p)
            added = True
    if added:
        mpc.set_editor_property('scalar_parameters', scalars)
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
TEXTURES = {
    'GrassC': MEADOW + 'T_ground_meadow_grass_01_BC_H', 'GrassN': MEADOW + 'T_ground_meadow_grass_01_N',
    'ForestC': MEADOW + 'T_forest_ground_leaves_01_BC_H', 'ForestN': MEADOW + 'T_forest_ground_leaves_01_N',
    'RockC': BRUSH + 'Cliffs/T_CliffSurface_D', 'RockN': BRUSH + 'Cliffs/T_CliffSurface_N',
    'SandC': MEADOW + 'T_Ground_Sand_01_BC_H', 'SandN': MEADOW + 'T_Ground_Sand_01_N',
    'SnowC': BRUSH + 'Snow/T_Snow_D', 'SnowN': BRUSH + 'Snow/T_Snow_N',
}

SNOW = open('h:/ue5.8/CodexMCPTest/Scripts/ProceduralPlanet/explorer/snow.hlsl', encoding='utf-8').read()

TERRAIN = SNOW + r'''
float3 n = normalize(N);
float3 w = pow(abs(n), 4.0);
w /= (w.x + w.y + w.z);
float dist = length(Camera);

// Triplanar albedo at two scales so tiling never reads from a distance.
// PT is the position wrapped by the period of the textures (a whole number of 150, 220, 600 and 900 cm): far from
// the planet centre P has coarse 32-bit digits, PT keeps the fine ones and lines up from one square to the next.
// The larger copies and the macro colour are too coarse to care and use P.
#define TRIP(T, S, Q) (Texture2DSample(T, T##Sampler, Q.yz / (S)).rgb * w.x + Texture2DSample(T, T##Sampler, Q.xz / (S)).rgb * w.y + Texture2DSample(T, T##Sampler, Q.xy / (S)).rgb * w.z)
#define TRI(T, S) TRIP(T, S, P)
// Up close only the true-size copy: a much larger one underfoot reads as stretched blades.
#define BLEND(T, S) lerp(TRIP(T, S, PT), TRI(T, (S) * 7.3), saturate((dist - 700.0) / 3500.0) * 0.8)

float3 grass = BLEND(GrassC, 150.0);
float3 forest = BLEND(ForestC, 220.0);
float3 rock = BLEND(RockC, 900.0);
float3 sand = BLEND(SandC, 220.0);
float3 snow = BLEND(SnowC, 600.0);

// Very large colour drift: patches of dry and fresh ground.
float macro = TRI(RockC, 23000.0).g;
float macro2 = TRI(GrassC, 7300.0).g;
float lush = saturate(Weights.g + (macro2 - 0.25) * 0.8);

float3 meadow = grass * lerp(float3(1.55, 1.30, 0.70), float3(0.72, 1.12, 0.55), lush);
float3 ground = lerp(meadow, forest * float3(0.62, 0.80, 0.45), smoothstep(0.55, 0.95, lush));
ground *= 0.75 + macro * 1.1;

float sandAmount = saturate(Weights.b * 1.3);
ground = lerp(ground, sand * float3(1.20, 1.05, 0.82), sandAmount);

// Rock strata follow the altitude.
float altitude = length(P) - PlanetRadius;
// Under the sea nothing shows: the bed keeps its own look, neither darkened by water nor ever snowed on.
float sunk = saturate(-altitude / 40.0);
// The swell washes the foot of the shore: no snow holds there either.
float washed = 1.0 - saturate((altitude - 10.0) / 70.0);
float strata = 0.82 + 0.3 * frac(sin(floor(altitude / 260.0) * 12.9898) * 43758.5453);
float steep = saturate((1.0 - dot(n, normalize(P))) * 5.0 - 0.45);
float rockAmount = saturate(max(Weights.r * 1.2, steep));
ground = lerp(ground, rock * strata * float3(1.02, 0.94, 0.85), rockAmount);

// A trace of snow weight must not bleach the meadow: it starts to show where the grass thins out.
float snowAmount = saturate(smoothstep(0.18, 0.6, Snow) - steep * 0.8) * (1.0 - washed);
// Fresh snow is nearly uniform: keep only a hint of the texture's dark pebbles.
snow = lerp(float3(0.74, 0.76, 0.80), snow, 0.25);
ground = lerp(ground, snow * 1.15, snowAmount);

// A volcano (dark tint) is bare rock and cinder: no blade of grass shows through.
float volcano = 1.0 - smoothstep(0.30, 0.45, TintRG.x);
ground = lerp(ground, lerp(0.35, dot(rock, float3(0.3, 0.59, 0.11)), 0.8) * float3(1.0, 0.95, 0.93) * (0.55 + 0.9 * macro), volcano);

// Colour proper to the biome: straw savanna, black scoria, blue ice.
ground *= float3(TintRG, TintB.x);

// Water and snow (docs/specs/humidite.md): what the place holds (TintB.y), plus what the weather added.
float water = Forced >= 0.0 ? saturate(Forced) : saturate(TintB.y + Soak);
water = lerp(water, 0.1, sunk);
float parched = (1.0 - smoothstep(0.02, 0.1, water)) * (1.0 - snowAmount);
ground = lerp(ground, dot(ground, float3(0.3, 0.59, 0.11)) * float3(1.35, 1.2, 0.98), parched * 0.7);
ground *= 1.0 - saturate((water - 0.2) / 0.65) * 0.55;
// Swash extends the ocean roller phase up the dry beach. The damp bank remains after the film drains.
float film = 0.0;
if (altitude > -40.0 && altitude < 110.0 && sandAmount > 0.0 && Forced < 0.0 && SurfHs > 0.0)
{
    float omega = 6.28318530718 / max(SurfPeriod, 0.5);
    float phase = omega * Time;
    float group = 0.8 + 0.2 * sin(phase / 6.0);
    float crest = 0.5 + 0.5 * sin(phase - 0.016 * max(altitude, 0.0));
    float reach = min(90.0, SurfHs * 0.85) * group * (0.18 + 0.82 * crest);
    float edge = altitude + 6.0 * (sand.r - 0.5);
    film = (1.0 - smoothstep(reach - 6.0, reach + 6.0, edge))
         * sandAmount * (1.0 - rockAmount) * (1.0 - sunk);
    ground *= 1.0 - 0.22 * film;
}
float level = dot(n, normalize(P));
// Hollows: two octaves of value noise; they widen as the ground takes more water.
// Integer hash: frac(sin()) degenerates into patterns far from the origin.
struct FGroundHash
{
    uint3 Hash(uint3 v)   // pcg3d
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
};
FGroundHash Pcg;
float hollow = 0;
for (int o = 0; o < 2; ++o)
{
    float3 q = P / (o ? 67.0 : 210.0), c = floor(q), f = frac(q);
    f = f * f * (3.0 - 2.0 * f);
    #define H3(v) (float(Pcg.Hash(asuint(int3(v))).x >> 8u) / 16777215.0)
    hollow += (o ? 0.35 : 0.65) * lerp(lerp(lerp(H3(c), H3(c + float3(1,0,0)), f.x), lerp(H3(c + float3(0,1,0)), H3(c + float3(1,1,0)), f.x), f.y),
                                      lerp(lerp(H3(c + float3(0,0,1)), H3(c + float3(1,0,1)), f.x), lerp(H3(c + float3(0,1,1)), H3(c + float3(1,1,1)), f.x), f.y), f.z);
    #undef H3
}
float filled = smoothstep(0.75, 1.0, water);
float puddle = saturate(filled * 4.0) * saturate((level - 0.97) * 60.0) * smoothstep(0.02, -0.04, hollow - 0.3 - filled * 0.18);
// The sea covers what lies below it: no puddle there, and nothing to shine like one.
puddle *= 1.0 - sunk;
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
cover *= (1.0 - volcano) * (1.0 - washed) * (1.0 - sunk);
ground = lerp(ground, snow * 1.15, cover);
snowAmount = max(snowAmount, cover);
// Thick snow rounds the ground off: the detail normals fade.
float smoothing = saturate(snowDepth / 18.0) * cover;

// Detail normals, same projections (whiteout blend).
#define NRM(T, S, U) (Texture2DSample(T, T##Sampler, U / (S)).rg * 2.0 - 1.0)
#define TRIN(T, S, OUT) { float2 a = NRM(T, S, PT.yz); float2 b = NRM(T, S, PT.xz); float2 c = NRM(T, S, PT.xy); OUT = float3(0, a.x, a.y) * w.x + float3(b.x, 0, b.y) * w.y + float3(c.x, c.y, 0) * w.z; }
float3 gN, rN, sN, nN, fN;
TRIN(GrassN, 150.0, gN);
TRIN(ForestN, 220.0, fN);
TRIN(RockN, 900.0, rN);
TRIN(SandN, 220.0, sN);
TRIN(SnowN, 600.0, nN);
float3 detail = lerp(gN, fN, smoothstep(0.55, 0.95, lush));
detail = lerp(detail, sN, sandAmount);
detail = lerp(detail, rN * 1.4, rockAmount);
detail = lerp(detail, nN * 0.4, snowAmount);
float fade = 1.0 - saturate((dist - 4000.0) / 20000.0) * 0.7;
NormalOut = normalize(n + detail * 0.9 * fade * (1.0 - 0.8 * smoothing));

Roughness = lerp(0.92, 0.78, rockAmount);
Roughness = lerp(Roughness, 0.3, smoothstep(0.45, 0.85, water));
Roughness = lerp(Roughness, 0.55, snowAmount);
Roughness = lerp(Roughness, 0.13, film * (1.0 - cover));
Roughness = lerp(Roughness, 0.04, puddle * (1.0 - cover));
Roughness = lerp(Roughness, 0.9, sunk);
NormalOut = normalize(lerp(NormalOut, n, puddle * (1.0 - cover)));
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

terrain = new_material('M_PlanetTerrain')
position, normal = planet_space(terrain)
vertex = node(terrain, unreal.MaterialExpressionVertexColor, -1250, 200)
camera = node(terrain, unreal.MaterialExpressionSubtract, -1000, 350)
world = node(terrain, unreal.MaterialExpressionWorldPosition, -1250, 400)
eye = node(terrain, unreal.MaterialExpressionCameraPositionWS, -1250, 520)
MEL.connect_material_expressions(world, '', camera, 'A')
MEL.connect_material_expressions(eye, '', camera, 'B')
# The radius and the wrapped texture offset come with each square (primitive data 3 and 4 to 6, set by the C++).
radius = node(terrain, unreal.MaterialExpressionScalarParameter, -1000, 500, parameter_name='PlanetRadius', default_value=300000.0,
              use_custom_primitive_data=True, primitive_data_index=3)
local_texture = node(terrain, unreal.MaterialExpressionLocalPosition, -1500, -550)
texture_offset = node(terrain, unreal.MaterialExpressionVectorParameter, -1500, -400, parameter_name='TextureOffset',
                      use_custom_primitive_data=True, primitive_data_index=4)
texture_position = node(terrain, unreal.MaterialExpressionAdd, -1250, -450)
MEL.connect_material_expressions(local_texture, '', texture_position, 'A')
MEL.connect_material_expressions(texture_offset, '', texture_position, 'B')

names = ['P', 'PT', 'N', 'Weights', 'Snow', 'Camera', 'PlanetRadius', 'TintRG', 'TintB', 'Soak', 'SnowCover', 'Forced',
         'Time', 'SurfHs', 'SurfPeriod'] + list(TEXTURES)
shader = custom(terrain, TERRAIN, names,
                [('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Roughness', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Glow', unreal.CustomMaterialOutputType.CMOT_FLOAT3)], -600, 0)
MEL.connect_material_property(shader, 'Glow', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_expressions(position, '', shader, 'P')
MEL.connect_material_expressions(texture_position, '', shader, 'PT')
MEL.connect_material_expressions(normal, '', shader, 'N')
MEL.connect_material_expressions(vertex, '', shader, 'Weights')
MEL.connect_material_expressions(vertex, 'A', shader, 'Snow')
MEL.connect_material_expressions(camera, '', shader, 'Camera')
MEL.connect_material_expressions(radius, '', shader, 'PlanetRadius')
MEL.connect_material_expressions(node(terrain, unreal.MaterialExpressionTime, -1250, 1300), '', shader, 'Time')
for index, pin in ((7, 'SurfHs'), (8, 'SurfPeriod')):
    scalar = node(terrain, unreal.MaterialExpressionScalarParameter, -1250, 1400 + (index - 7) * 90,
                  parameter_name=pin, default_value=0.0, use_custom_primitive_data=True, primitive_data_index=index)
    MEL.connect_material_expressions(scalar, '', shader, pin)
for index, (pin, parameter) in enumerate((('Soak', 'GroundSoak'), ('SnowCover', 'SnowCover'), ('Forced', 'WaterForced'))):
    value = node(terrain, unreal.MaterialExpressionCollectionParameter, -1250, 1000 + index * 90,
                 collection=weathering(), parameter_name=parameter)
    MEL.connect_material_expressions(value, '', shader, pin)
for index, pin in ((1, 'TintRG'), (2, 'TintB')):
    coordinate = node(terrain, unreal.MaterialExpressionTextureCoordinate, -1250, 750 + index * 80, coordinate_index=index)
    MEL.connect_material_expressions(coordinate, '', shader, pin)
for i, (pin, path) in enumerate(TEXTURES.items()):
    texture = unreal.load_asset(path)
    obj = node(terrain, unreal.MaterialExpressionTextureObject, -1000, 650 + i * 90, texture=texture)
    MEL.connect_material_expressions(obj, '', shader, pin)
MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(shader, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
to_world_normal(terrain, shader, 'NormalOut', -200, 250)
MEL.recompile_material(terrain)

# ---------------------------------------------------------------- ocean
# Where the waves are read (same table as PlanetWaves::Bent): four straight plane waves would draw a lattice
# seen from a plane (T170), slow undulations bend their fronts.
BEND = '''float3 Q = P + 1200.0 * float3(sin(dot(P, float3(0.000231, 0.000147, -0.000309))),
                              sin(dot(P, float3(-0.000283, 0.000197, 0.000119))),
                              sin(dot(P, float3(0.000101, -0.000337, 0.000173))));
'''

# Rings spreading from whatever crosses the surface (PlanetRipples.h): world space slope of the water, and foam.
RING_COUNT = 12
RINGS = r'''
float3 tilt = 0;
Foam = 0;
float away = length(World - Eye);
if (away > 9000.0) return 0;
float4 rings[@COUNT@] = { @LIST@ };
for (int i = 0; i < @COUNT@; ++i)
{
    if (rings[i].w <= 0.0) continue;
    float strength = floor(rings[i].w / 10.0);
    float age = rings[i].w - strength * 10.0;
    strength *= 0.5;   // cm
    float3 from = World - rings[i].xyz;
    from -= Up * dot(from, Up);
    float d = length(from);
    // A packet of wavelets runs outwards, widens and flattens.
    float front = 25.0 + 115.0 * age;
    float width = 22.0 + 26.0 * age;
    float x = (d - front) / width;
    if (abs(x) > 3.0) continue;
    float wave = 26.0 + 10.0 * age;
    float k = 6.2831853 / wave;
    float amp = strength * exp(-x * x) * exp(-0.75 * age) * saturate((5.0 - age) * 2.0) * saturate(d / 20.0);
    tilt += from / max(d, 1.0) * (amp * k * cos((d - front) * k));
    // The bigger the splash, the whiter its first second.
    Foam += saturate(strength * 0.16 - 0.25) * exp(-x * x * 2.0) * saturate(1.0 - age * 0.9);
}
Foam = saturate(Foam);
return tilt * saturate(1.0 - away / 9000.0);
'''.replace('@COUNT@', str(RING_COUNT)).replace('@LIST@', ', '.join('Ring%d' % i for i in range(RING_COUNT)))


def rings(material, world, eye, up):
    """The ring shader of one water material: the slope in the space of the mesh, and the node whose Foam output to read."""
    mpc = unreal.load_asset(FOLDER + '/MPC_PlanetWind')
    vectors = list(mpc.get_editor_property('vector_parameters'))
    known = [str(p.get_editor_property('parameter_name')) for p in vectors]
    for i in range(RING_COUNT):
        if 'Ring%d' % i not in known:
            p = unreal.CollectionVectorParameter()
            p.set_editor_property('parameter_name', 'Ring%d' % i)
            p.set_editor_property('default_value', unreal.LinearColor(0, 0, 0, 0))
            vectors.append(p)
    if len(vectors) > len(known):
        mpc.set_editor_property('vector_parameters', vectors)
        assert unreal.EditorAssetLibrary.save_loaded_asset(mpc, False), 'collection not saved'
    names = ['Ring%d' % i for i in range(RING_COUNT)]
    shader = custom(material, RINGS, ['World', 'Eye', 'Up'] + names, [('Foam', unreal.CustomMaterialOutputType.CMOT_FLOAT1)], -1000, 1400)
    for pin, source in (('World', world), ('Eye', eye), ('Up', up)):
        assert MEL.connect_material_expressions(source, '', shader, pin), pin
    for i, name in enumerate(names):
        ring = node(material, unreal.MaterialExpressionCollectionParameter, -1250, 1400 + 60 * i, collection=mpc, parameter_name=name)
        assert MEL.connect_material_expressions(ring, '', shader, name), name
    local = node(material, unreal.MaterialExpressionTransform, -800, 1400,
                 transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                 transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    assert MEL.connect_material_expressions(shader, '', local, '')
    return local, shader


OCEAN = r'''
float3 up = normalize(P);
float t = Time;
float3 slope = 0;
// Wind ripples: seven octaves of gradient noise. They have no period, so nothing lines up from a plane (T170)
// and they need no fading with distance, which left a smooth sea (T174): an octave fades only when its cells
// become a few pixels wide, and the slopes it takes away widen the reflection instead.
struct FWaterNoise
{
    uint3 Hash(uint3 v)   // pcg3d: exact at large coordinates, unlike frac(sin())
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    // Gradient of 3D Perlin noise; its tangential standard deviation is 0.705.
    float3 Slope(float3 q)
    {
        int3 c = int3(floor(q));
        float3 f = frac(q);
        float3 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
        float3 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);
        float3 sum = 0;
        for (int k = 0; k < 8; ++k)
        {
            int3 o = int3(k & 1, (k >> 1) & 1, (k >> 2) & 1);
            float3 g = float3(Hash(asuint(c + o))) / 2147483647.5 - 1.0;
            float v = dot(g, f - float3(o));
            float3 w = lerp(1.0 - u, u, float3(o));
            float3 dw = du * (float3(o) * 2.0 - 1.0);
            sum += g * (w.x * w.y * w.z) + v * dw * w.yzx * w.zxy;
        }
        return sum;
    }
};
FWaterNoise Ripple;
#if PIXELSHADER
#define KEPT(along, len) saturate((0.35 - fwidth(along) / (len)) * 5.0)
// The width of the pixel on the water: between its two axes, the long one counted at four times the short at most.
float wideA = length(ddx(P)), wideB = length(ddy(P));
float footprint = max(sqrt(wideA * wideB), max(wideA, wideB) / 4.0);
#else
#define KEPT(along, len) 1.0
float footprint = 0.0;
#endif
// The four swell waves below are periodic: they also fade once so many of their periods are in view that the
// lattice they draw shows from a plane (T170). The noise ripples need no such thing.
#define SEEN(len) saturate((16.0 - dist / (len)) / 12.0)
float lost = 0;   // variance of the slopes no longer drawn
@BEND@float dist = length(Camera);
float breeze = 1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17);
// Rivers and lakes (tinted water) are more sheltered than the sea.
float sheltered = lerp(1.0, 0.75, saturate(Turbid * 6.0));
const float3x3 Turn = float3x3(0.00, 0.80, 0.60, -0.80, 0.36, -0.48, -0.60, -0.48, 0.64);
float3x3 R = Turn;
for (int i = 0; i < 7; ++i)
{
    float cell = 800.0 * pow(0.5, i);
    float speed = sqrt(980.0 * 2.0 * cell / 6.28318);   // deep water dispersion, a wave about two cells long
    float3 way = normalize(float3(sin(i * 2.4), cos(i * 1.7), sin(i * 3.1 + 1.0)));
    float keep = saturate((cell / max(footprint, 0.001) - 1.5) / 3.0);
    float rms = @RMS@ * breeze * sheltered;
    if (keep > 0.0)
        slope += mul(Ripple.Slope(mul(R, P - way * speed * t) / cell), R) * (rms / 0.705 * keep);
    lost += rms * rms * (1.0 - keep * keep);
    R = mul(Turn, R);
}
slope -= up * dot(slope, up);
NormalOut = normalize(up - slope);

// The geometric swell (same table as PlanetWaves.cpp) tilts the normal too.
float3 swellDirs[5] = { float3(0.82,0.33,0.47), float3(-0.41,0.79,0.45), float3(0.21,-0.55,0.81), float3(-0.76,-0.28,-0.59), float3(0.62,-0.35,0.70) };
float lengths[5] = { 5200.0, 3100.0, 1900.0, 1100.0, 15000.0 };
float amps[5] = { 38.0, 22.0, 12.0, 7.0, 24.0 };
// How open the sea is here (vertex alpha, PlanetShape::Exposure): the short waves keep 0.35 of their height in sheltered
// water, the long one only comes with the open sea (PlanetWaves::ExposureScale and LongShare).
float openness = saturate(Exposure);
float swellScale = 0.35 + 0.65 * openness;
float longShare = saturate(2.0 * openness - 1.0);
float depth = saturate(Depth);
float gain = (1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17)) * saturate(depth * 1500.0 / 400.0);
float height = 0;
float3 tilt = 0;
for (int j = 0; j < 5; ++j)
{
    float k = 6.28318530718 / lengths[j];
    float along = dot(Q, swellDirs[j]);
    float phase = along * k + t * sqrt(980.0 * k) + j * 1.7;
    float keep = KEPT(along, lengths[j]) * SEEN(lengths[j]);
    float amp = amps[j] * (j < 4 ? swellScale : longShare);
    float steep = amp * gain * k;
    height += amp * gain * sin(phase);
    tilt += swellDirs[j] * (steep * cos(phase) * keep);
    lost += 0.5 * steep * steep * (1.0 - keep * keep);
}

// Rollers on the shores (same function as PlanetSurf in PlanetWaves.cpp): crests parallel to the isobaths, running to the shore,
// sized by the fetch (primitive data), shaped by the slope of the bed and broken where the depth no longer holds them.
struct FSurf
{
    float Height(float depthCm, float tanB, float hsCm, float period, float time, out float foam)
    {
        foam = 0;
        float hsM = hsCm / 100.0;
        float roll = smoothstep(0.10, 0.14, hsM);
        if (depthCm <= 0.0 || depthCm >= 1000.0 || tanB < 0.002 || roll <= 0.0) return 0;
        float xi = tanB / sqrt(max(hsM, 0.0001) / (1.56 * period * period));
        float skew = lerp(0.3, 0.85, smoothstep(0.4, 0.8, xi)) * (1.0 - smoothstep(3.3, 4.5, xi));
        float fade = 1.0 - smoothstep(600.0, 1000.0, depthCm);
        float omega = 6.28318530718 / max(period, 0.5);
        float group = 0.8 + 0.2 * sin(omega * time / 6.0);
        float dM = depthCm / 100.0;
        float shoaled = hsM * pow(15.0 / max(dM, 0.05), 0.25);
        float hM = min(dM >= 15.0 ? hsM : shoaled, 0.78 * dM) * 100.0 * group;
        float phase = 2.0 * omega * sqrt(depthCm / 981.0) / max(tanB, 0.001) + omega * time;
        float prof = sin(phase + skew * sin(phase));
        // Breaking: where the wave the shoaling asks for is taller than the water allows; foam rides the crest.
        float broken = saturate((shoaled / max(0.78 * dM, 0.001) - 0.9) * 4.0);
        foam = broken * saturate(prof * 1.2) * 0.85 * (1.0 - smoothstep(3.3, 4.5, xi)) * roll * fade;
        return 0.5 * hM * fade * roll * prof;
    }
};
FSurf Surf;
float3 bedSlope = float3(UV0.x, UV0.y, UV1.x);
float bedTan = clamp(length(bedSlope), 0.4 * SurfSlope, 2.5 * SurfSlope);
float3 bedDown = -normalize(bedSlope + 0.000001) * bedTan;
float surfFoam = 0;
if (bedTan > 0.002 && SurfHs > 0.0)
{
    float depthCm = depth * 1500.0, unused;
    float h0 = Surf.Height(depthCm, bedTan, SurfHs, SurfPeriod, t, surfFoam);
    float h1 = Surf.Height(depthCm + 4.0, bedTan, SurfHs, SurfPeriod, t, unused);
    height += h0;
    // The surface falls away from the shore as the water deepens: its gradient is (dh/dd) times the downhill slope.
    tilt += bedDown * ((h1 - h0) / 4.0) * saturate(1.0 - dist / 9000.0);
}
#undef KEPT
#undef SEEN
tilt += Rings;
NormalOut = normalize(NormalOut - (tilt - up * dot(tilt, up)));

// Sea current (same table as PlanetWaves::Current).
float3 gyreA = float3(0.62,-0.35,0.70), gyreB = float3(-0.48,0.80,0.36);
float3 current = cross(up, gyreA) * 90.0 * cos(dot(P, gyreA) * 6.28318530718 / 90000.0)
               + cross(up, gyreB) * 60.0 * cos(dot(P, gyreB) * 6.28318530718 / 37000.0 + 1.3);
float speed = saturate(length(current) / 150.0);

// The stripes of the surf follow the depth of each triangle: from afar they would draw the mesh.
float surf = sin(depth * 160.0 - t * 1.8 + sin(dot(P, float3(0.011, 0.013, 0.009))) * 2.0)
             * saturate(1.0 - (dist - 3000.0) / 9000.0);
// Two octaves of drifting value noise: irregular foam, never a grid.
float breakup = 0;
// Froth closes in a web, not in sheets: the ridges of the same noise.
float web = 0;
#define LACE(a) (smoothstep(1.02 - (a), 1.42 - (a), web) * 0.9)
// Foam rides the current: two half-cycle copies, cross-faded, so the pattern never stretches.
float cycle = frac(t / 8.0);
float blend = abs(cycle * 2.0 - 1.0);
for (int o = 0; o < 4; ++o)
{
    float drift = (frac(cycle + (o < 2 ? 0.0 : 0.5)) - 0.5) * 8.0;
    float fine = o % 2;
    float3 q = (P - current * drift) / (fine ? 47.0 : 190.0) + t * float3(0.04, -0.03, 0.02) * (fine + 1.0) + (o < 2 ? 0.0 : 7.3);
    float3 c = floor(q), f = frac(q);
    f = f * f * (3.0 - 2.0 * f);
    #define H3(v) (float(Ripple.Hash(asuint(int3(v))).x >> 8u) / 16777215.0)
    float n = lerp(lerp(lerp(H3(c), H3(c + float3(1,0,0)), f.x), lerp(H3(c + float3(0,1,0)), H3(c + float3(1,1,0)), f.x), f.y),
                   lerp(lerp(H3(c + float3(0,0,1)), H3(c + float3(1,0,1)), f.x), lerp(H3(c + float3(0,1,1)), H3(c + float3(1,1,1)), f.x), f.y), f.z);
    #undef H3
    breakup += (n - 0.5) * (fine ? 0.8 : 1.4) * (o < 2 ? 1.0 - blend : blend);
    float ridge = 1.0 - abs(n * 2.0 - 1.0);
    web += ridge * ridge * (fine ? 0.6 : 0.4) * (o < 2 ? 1.0 - blend : blend);
}
// The last hand of water before the sand, then the broken rollers.
float foam = LACE(saturate((0.03 - depth) * 45.0) * saturate(surf * 0.45 + 0.35));
foam = max(foam, LACE(surfFoam * saturate(0.75 + breakup * 0.6)) * saturate(surfFoam * 3.0));
#undef LACE
// Whitecaps on the highest crests when the wind picks up. The crests of four waves meet on a regular lattice,
// which shows from a plane (T170): from further away, where no crest can be told apart, they fall in gusts.
float3 gq = P / 3700.0 + t * float3(0.03, -0.02, 0.015);
float3 gc = floor(gq), gf = frac(gq);
gf = gf * gf * (3.0 - 2.0 * gf);
#define H3(v) (float(Ripple.Hash(asuint(int3(v))).x >> 8u) / 16777215.0)
float gust = lerp(lerp(lerp(H3(gc), H3(gc + float3(1,0,0)), gf.x), lerp(H3(gc + float3(0,1,0)), H3(gc + float3(1,1,0)), gf.x), gf.y),
                  lerp(lerp(H3(gc + float3(0,0,1)), H3(gc + float3(1,0,1)), gf.x), lerp(H3(gc + float3(0,1,1)), H3(gc + float3(1,1,1)), gf.x), gf.y), gf.z);
#undef H3
float caps = lerp(saturate((height - 42.0) / 22.0), saturate((gust - 0.68) * 7.0), saturate((dist - 4000.0) / 6000.0));
foam = max(foam, caps * saturate(breakup * 1.6) * saturate(1.0 - dist / 40000.0));
foam = max(foam, RingFoam * saturate(0.55 + breakup));
// Streaks of foam where the current runs fast.
foam = max(foam, saturate((speed - 0.55) * 2.0) * saturate(breakup * 1.3 - 0.25) * saturate(1.0 - dist / 30000.0));
// GGX: alpha is roughness squared, and alpha squared grows by the variance of the unseen slopes.
Roughness = lerp(pow(pow(0.07, 4.0) + lost, 0.25), 0.6, foam);

// Murk: sand lifted by the surf, the current over shallows, and whatever moves through the water.
float wake = saturate(1.0 - length(World - Walker.xyz) / 160.0);
float murk = saturate(saturate((0.12 - depth) * 9.0) * 0.55 + speed * saturate(1.0 - depth * 2.0) * 0.45
                      + wake * wake * (0.45 + breakup * 0.6));
// Per centimetre. Red dies first, so depth alone turns clear water from turquoise to deep blue.
Absorption = float3(0.0045, 0.0009, 0.0006) * (1.0 + murk * 0.6);
Scattering = lerp(float3(0.00006, 0.00016, 0.00020), float3(0.0042, 0.0050, 0.0036), murk);
// The body of water itself: green in lakes and bogs, brown in rivers (same table as FPlanetShape::WaterVisibility).
Absorption = lerp(Absorption, lerp(float3(0.009, 0.0045, 0.012), float3(0.006, 0.009, 0.016), Mud), Turbid);
Scattering = lerp(Scattering, lerp(float3(0.002, 0.006, 0.002), float3(0.006, 0.0045, 0.002), Mud), Turbid);
// A shadow on water darkens less than on the ground: light entering the lit water around it scatters into the
// shaded column. The engine takes all the scattered sunlight away, so a share of it (Spread) is moved out of the
// water body and given back as emissive light, which no shadow touches. Lit water keeps the same brightness.
float3 spread = Scattering * Spread * saturate(Side);   // nothing changes seen from below
Absorption += spread;   // the same extinction: the water is not clearer
Scattering -= spread;
float3 extinction = max(Absorption + Scattering, 0.00001);
float fresnel = 0.02 + 0.98 * pow(1.0 - saturate(dot(-normalize(Camera), WorldUp)), 5.0);
// Deep water sends it all back, shallows only what their column holds. Sun and sky light the water, as in the engine.
Glow = (SunLight + 3.14159 * SkyLight) * spread / extinction * (1.0 - exp(-extinction * depth * 3000.0))
       * (1.0 - fresnel) / 12.56637 * (1.0 - foam);
// Only the foam covers the surface; elsewhere one looks through it.
Coverage = foam;
return float3(0.75, 0.78, 0.80);
'''

SWELL = r'''
float3 up = normalize(P);
float3 dirs[5] = { float3(0.82,0.33,0.47), float3(-0.41,0.79,0.45), float3(0.21,-0.55,0.81), float3(-0.76,-0.28,-0.59), float3(0.62,-0.35,0.70) };
float lengths[5] = { 5200.0, 3100.0, 1900.0, 1100.0, 15000.0 };
float amps[5] = { 38.0, 22.0, 12.0, 7.0, 24.0 };
float t = Time;
float height = 0;
float openness = saturate(Exposure);
float swellScale = 0.35 + 0.65 * openness;
float longShare = saturate(2.0 * openness - 1.0);
@BEND@for (int i = 0; i < 5; ++i)
{
    float k = 6.28318530718 / lengths[i];
    height += amps[i] * (i < 4 ? swellScale : longShare) * sin(dot(Q, dirs[i]) * k + t * sqrt(980.0 * k) + i * 1.7);
}

// Rollers on the shores (same function as PlanetSurf in PlanetWaves.cpp): crests parallel to the isobaths, running to the shore,
// sized by the fetch (primitive data), shaped by the slope of the bed and broken where the depth no longer holds them.
struct FSurf
{
    float Height(float depthCm, float tanB, float hsCm, float period, float time, out float foam)
    {
        foam = 0;
        float hsM = hsCm / 100.0;
        float roll = smoothstep(0.10, 0.14, hsM);
        if (depthCm <= 0.0 || depthCm >= 1000.0 || tanB < 0.002 || roll <= 0.0) return 0;
        float xi = tanB / sqrt(max(hsM, 0.0001) / (1.56 * period * period));
        float skew = lerp(0.3, 0.85, smoothstep(0.4, 0.8, xi)) * (1.0 - smoothstep(3.3, 4.5, xi));
        float fade = 1.0 - smoothstep(600.0, 1000.0, depthCm);
        float omega = 6.28318530718 / max(period, 0.5);
        float group = 0.8 + 0.2 * sin(omega * time / 6.0);
        float dM = depthCm / 100.0;
        float shoaled = hsM * pow(15.0 / max(dM, 0.05), 0.25);
        float hM = min(dM >= 15.0 ? hsM : shoaled, 0.78 * dM) * 100.0 * group;
        float phase = 2.0 * omega * sqrt(depthCm / 981.0) / max(tanB, 0.001) + omega * time;
        float prof = sin(phase + skew * sin(phase));
        // Breaking: where the wave the shoaling asks for is taller than the water allows; foam rides the crest.
        float broken = saturate((shoaled / max(0.78 * dM, 0.001) - 0.9) * 4.0);
        foam = broken * saturate(prof * 1.6) * (1.0 - smoothstep(3.3, 4.5, xi)) * roll * fade;
        return 0.5 * hM * fade * roll * prof;
    }
};
FSurf Surf;
height *= (1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17)) * saturate(saturate(Depth) * 1500.0 / 400.0);
float3 bedSlope = float3(UV0.x, UV0.y, UV1.x);
float surfFoam;
height += Surf.Height(saturate(Depth) * 1500.0, clamp(length(bedSlope), 0.4 * SurfSlope, 2.5 * SurfSlope), SurfHs, SurfPeriod, t, surfFoam);
return up * height;
'''
# Slope each ripple octave adds (standard deviation).
RIPPLE_RMS = 0.07
# Share of the sunlight scattered by the water that shadows do not take away (T174).
SHADOW_SPREAD = 0.5
OCEAN = OCEAN.replace('@BEND@', BEND).replace('@RMS@', str(RIPPLE_RMS))
SWELL = SWELL.replace('@BEND@', BEND)

ocean = new_material('M_PlanetOcean')
ocean.set_editor_property('two_sided', True)   # the surface is also seen from below
position, _ = planet_space(ocean)
vertex = node(ocean, unreal.MaterialExpressionVertexColor, -1250, 200)
camera = node(ocean, unreal.MaterialExpressionSubtract, -1000, 350)
world = node(ocean, unreal.MaterialExpressionWorldPosition, -1250, 400)
eye = node(ocean, unreal.MaterialExpressionCameraPositionWS, -1250, 520)
MEL.connect_material_expressions(world, '', camera, 'A')
MEL.connect_material_expressions(eye, '', camera, 'B')
time = node(ocean, unreal.MaterialExpressionTime, -1000, 500)
# See-through water: the seabed shows, tinted by absorption and scattering along the path.
ocean.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
walker = node(ocean, unreal.MaterialExpressionCollectionParameter, -1000, 650,
              collection=unreal.load_asset(FOLDER + '/MPC_PlanetWind'), parameter_name='Walker')
sunlight = node(ocean, unreal.MaterialExpressionSkyAtmosphereLightIlluminance, -1000, 800)
skylight = node(ocean, unreal.MaterialExpressionSkyAtmosphereDistantLightScatteredLuminance, -1000, 850)
side = node(ocean, unreal.MaterialExpressionTwoSidedSign, -1000, 900)
world_up = node(ocean, unreal.MaterialExpressionVertexNormalWS, -1000, 960)
spread = node(ocean, unreal.MaterialExpressionScalarParameter, -1000, 1020, parameter_name='ShadowSpread',
              default_value=SHADOW_SPREAD)
shader = custom(ocean, OCEAN, ['P', 'Depth', 'Camera', 'Time', 'World', 'Walker', 'Turbid', 'Mud', 'Exposure', 'UV0', 'UV1', 'SurfHs', 'SurfPeriod', 'SurfSlope',
                               'SunLight', 'SkyLight', 'Side', 'WorldUp', 'Spread', 'Rings', 'RingFoam'],
                [('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Roughness', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Scattering', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Absorption', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Coverage', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Glow', unreal.CustomMaterialOutputType.CMOT_FLOAT3)], -600, 0)
for pin, source in (('SunLight', sunlight), ('SkyLight', skylight), ('Side', side), ('WorldUp', world_up), ('Spread', spread)):
    assert MEL.connect_material_expressions(source, '', shader, pin), pin
ring_slope, ring_shader = rings(ocean, world, eye, world_up)
assert MEL.connect_material_expressions(ring_slope, '', shader, 'Rings')
assert MEL.connect_material_expressions(ring_shader, 'Foam', shader, 'RingFoam')
assert MEL.connect_material_property(shader, 'Glow', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(shader, 'Coverage', unreal.MaterialProperty.MP_OPACITY)
MEL.connect_material_expressions(world, '', shader, 'World')
MEL.connect_material_expressions(walker, '', shader, 'Walker')
water = node(ocean, unreal.MaterialExpressionSingleLayerWaterMaterialOutput, -100, 100)
assert MEL.connect_material_expressions(shader, 'Scattering', water, 'ScatteringCoefficients')
assert MEL.connect_material_expressions(shader, 'Absorption', water, 'AbsorptionCoefficients')
MEL.connect_material_expressions(position, '', shader, 'P')
MEL.connect_material_expressions(vertex, 'R', shader, 'Depth')
MEL.connect_material_expressions(vertex, 'G', shader, 'Turbid')
MEL.connect_material_expressions(vertex, 'B', shader, 'Mud')
MEL.connect_material_expressions(vertex, 'A', shader, 'Exposure')
uv0 = node(ocean, unreal.MaterialExpressionTextureCoordinate, -1250, 700, coordinate_index=0)
uv1 = node(ocean, unreal.MaterialExpressionTextureCoordinate, -1250, 800, coordinate_index=1)
surf_hs = node(ocean, unreal.MaterialExpressionScalarParameter, -1250, 900, parameter_name='SurfHs', default_value=0.0,
               use_custom_primitive_data=True, primitive_data_index=7)
surf_period = node(ocean, unreal.MaterialExpressionScalarParameter, -1250, 1000, parameter_name='SurfPeriod', default_value=5.0,
                   use_custom_primitive_data=True, primitive_data_index=8)
surf_slope = node(ocean, unreal.MaterialExpressionScalarParameter, -1250, 1100, parameter_name='SurfSlope', default_value=0.05,
                  use_custom_primitive_data=True, primitive_data_index=9)
for target in (shader,):
    MEL.connect_material_expressions(uv0, '', target, 'UV0')
    MEL.connect_material_expressions(uv1, '', target, 'UV1')
    MEL.connect_material_expressions(surf_hs, '', target, 'SurfHs')
    MEL.connect_material_expressions(surf_period, '', target, 'SurfPeriod')
    MEL.connect_material_expressions(surf_slope, '', target, 'SurfSlope')
MEL.connect_material_expressions(camera, '', shader, 'Camera')
MEL.connect_material_expressions(time, '', shader, 'Time')
MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(shader, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
to_world_normal(ocean, shader, 'NormalOut', -200, 250)
swell = custom(ocean, SWELL, ['P', 'Depth', 'Time', 'Exposure', 'UV0', 'UV1', 'SurfHs', 'SurfPeriod', 'SurfSlope'], [], -600, 500)
MEL.connect_material_expressions(position, '', swell, 'P')
MEL.connect_material_expressions(vertex, 'R', swell, 'Depth')
MEL.connect_material_expressions(vertex, 'A', swell, 'Exposure')
MEL.connect_material_expressions(uv0, '', swell, 'UV0')
MEL.connect_material_expressions(uv1, '', swell, 'UV1')
MEL.connect_material_expressions(surf_hs, '', swell, 'SurfHs')
MEL.connect_material_expressions(surf_period, '', swell, 'SurfPeriod')
MEL.connect_material_expressions(surf_slope, '', swell, 'SurfSlope')
MEL.connect_material_expressions(time, '', swell, 'Time')
offset = node(ocean, unreal.MaterialExpressionTransform, -200, 500,
              transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
              transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
MEL.connect_material_expressions(swell, '', offset, '')
MEL.connect_material_property(offset, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
MEL.recompile_material(ocean)

# ---------------------------------------------------------------- rivers, lakes and waterfalls (R88)
# The surfaces laid by FPlanetHydrology::Sheets: vertex colour R white water, G turbidity, B brown;
# texture coordinates 1 and 2 hold the direction of the flow in planet space and its speed in m/s.
RIVER = r'''
struct FFlowNoise
{
    uint3 Hash(uint3 v)
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    float3 Corner(int3 c) { return float3(Hash(asuint(c))) / 2147483647.5 - 1.0; }
    // Value of 3D Perlin noise in xyz's gradient (returned) and itself (in value).
    float3 Slope(float3 q, out float value)
    {
        int3 c = int3(floor(q));
        float3 f = frac(q);
        float3 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
        float3 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);
        float3 sum = 0;
        value = 0;
        for (int k = 0; k < 8; ++k)
        {
            int3 o = int3(k & 1, (k >> 1) & 1, (k >> 2) & 1);
            float3 g = Corner(c + o);
            float v = dot(g, f - float3(o));
            float3 w = lerp(1.0 - u, u, float3(o));
            float3 dw = du * (float3(o) * 2.0 - 1.0);
            sum += g * (w.x * w.y * w.z) + v * dw * w.yzx * w.zxy;
            value += v * w.x * w.y * w.z;
        }
        return sum;
    }
};
FFlowNoise Noise;
float3 face = normalize(N);
float3 flow = float3(FlowXY, FlowZ.x);
float speed = FlowZ.y * 100.0;
#if PIXELSHADER
float wideA = length(ddx(P)), wideB = length(ddy(P));
float footprint = max(sqrt(wideA * wideB), max(wideA, wideB) / 4.0);
#else
float footprint = 0.0;
#endif
// The water carries its ripples: two copies half a cycle apart, cross-faded, so that they never stretch.
float cycle = frac(Time / 1.6);
float blend = abs(cycle * 2.0 - 1.0);
float3 slope = 0;
float lost = 0;
float froth = 0;
const float3x3 Turn = float3x3(0.00, 0.80, 0.60, -0.80, 0.36, -0.48, -0.60, -0.48, 0.64);
for (int c = 0; c < 2; ++c)
{
    float3 carried = P - flow * speed * (frac(cycle + 0.5 * c) - 0.5) * 1.6 + c * 317.0;
    float weight = c == 0 ? 1.0 - blend : blend;
    float3x3 R = Turn;
    for (int i = 0; i < 4; ++i)
    {
        float cell = 180.0 * pow(0.45, i);
        float keep = saturate((cell / max(footprint, 0.001) - 1.5) / 3.0);
        // Faster water is rougher.
        float rms = 0.045 + 0.02 * saturate(speed / 300.0) + 0.12 * White;
        float value;
        float3 g = Noise.Slope(mul(R, carried + Time * float3(3.0, -2.0, 2.5) * (i + 1)) / cell, value);
        slope += mul(g, R) * (rms / 0.705 * keep * weight);
        lost += 0.5 * rms * rms * (1.0 - keep * keep);
        R = mul(Turn, R);
    }
    // Foam drawn out along the flow.
    float3 drawn = carried - flow * dot(carried, flow) * 0.5;
    float a, b;
    Noise.Slope(drawn / 90.0, a);
    Noise.Slope(drawn / 31.0 + 5.1, b);
    froth += (a * 1.3 + b * 0.7) * weight;
}
slope += Rings;
slope -= face * dot(slope, face);
NormalOut = normalize(face - slope);
// Still water wears no foam; white water is almost covered.
float foam = saturate(White * 1.15 - 0.35 + froth * 1.3 * White) * saturate(White * 3.0);
foam = max(foam, RingFoam * saturate(0.6 + froth));
Roughness = lerp(pow(pow(0.07, 4.0) + lost, 0.25), 0.65, foam);
Absorption = lerp(float3(0.0045, 0.0009, 0.0006), lerp(float3(0.009, 0.0045, 0.012), float3(0.006, 0.009, 0.016), Mud), Turbid);
Scattering = lerp(float3(0.00006, 0.00016, 0.00020), lerp(float3(0.002, 0.006, 0.002), float3(0.006, 0.0045, 0.002), Mud), Turbid);
// As on the sea (T174): a share of the scattered sunlight escapes the shadows.
float3 spread = Scattering * @SPREAD@ * saturate(Side);
Absorption += spread;
Scattering -= spread;
float3 extinction = max(Absorption + Scattering, 0.00001);
float fresnel = 0.02 + 0.98 * pow(1.0 - saturate(dot(-normalize(Camera), WorldUp)), 5.0);
Glow = (SunLight + 3.14159 * SkyLight) * spread / extinction * (1.0 - exp(-extinction * 250.0))
       * (1.0 - fresnel) / 12.56637 * (1.0 - foam);
Coverage = foam;
return float3(0.75, 0.78, 0.80);
'''.replace('@SPREAD@', str(SHADOW_SPREAD))

river = new_material('M_PlanetRiver')
river.set_editor_property('two_sided', True)
river.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
position, normal = planet_space(river)
vertex = node(river, unreal.MaterialExpressionVertexColor, -1250, 200)
camera = node(river, unreal.MaterialExpressionSubtract, -1000, 350)
world = node(river, unreal.MaterialExpressionWorldPosition, -1250, 400)
eye = node(river, unreal.MaterialExpressionCameraPositionWS, -1250, 520)
MEL.connect_material_expressions(world, '', camera, 'A')
MEL.connect_material_expressions(eye, '', camera, 'B')
sources = {
    'P': (position, ''), 'N': (normal, ''), 'Camera': (camera, ''),
    'Time': (node(river, unreal.MaterialExpressionTime, -1000, 500), ''),
    'White': (vertex, 'R'), 'Turbid': (vertex, 'G'), 'Mud': (vertex, 'B'),
    'FlowXY': (node(river, unreal.MaterialExpressionTextureCoordinate, -1000, 600, coordinate_index=1), ''),
    'FlowZ': (node(river, unreal.MaterialExpressionTextureCoordinate, -1000, 660, coordinate_index=2), ''),
    'SunLight': (node(river, unreal.MaterialExpressionSkyAtmosphereLightIlluminance, -1000, 800), ''),
    'SkyLight': (node(river, unreal.MaterialExpressionSkyAtmosphereDistantLightScatteredLuminance, -1000, 850), ''),
    'Side': (node(river, unreal.MaterialExpressionTwoSidedSign, -1000, 900), ''),
    'WorldUp': (node(river, unreal.MaterialExpressionVertexNormalWS, -1000, 960), ''),
}
ring_slope, ring_shader = rings(river, world, eye, sources['WorldUp'][0])
sources['Rings'] = (ring_slope, '')
sources['RingFoam'] = (ring_shader, 'Foam')
shader = custom(river, RIVER, list(sources),
                [('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Roughness', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Scattering', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Absorption', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Coverage', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Glow', unreal.CustomMaterialOutputType.CMOT_FLOAT3)], -600, 0)
for pin, (source, output) in sources.items():
    assert MEL.connect_material_expressions(source, output, shader, pin), pin
water = node(river, unreal.MaterialExpressionSingleLayerWaterMaterialOutput, -100, 100)
assert MEL.connect_material_expressions(shader, 'Scattering', water, 'ScatteringCoefficients')
assert MEL.connect_material_expressions(shader, 'Absorption', water, 'AbsorptionCoefficients')
assert MEL.connect_material_property(shader, 'Glow', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(shader, 'Coverage', unreal.MaterialProperty.MP_OPACITY)
MEL.connect_material_property(shader, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
to_world_normal(river, shader, 'NormalOut', -200, 250)
MEL.recompile_material(river)

# ---------------------------------------------------------------- footprints and ruts (deferred decal)
mark = new_material('M_PlanetMark')
mark.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
mark.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
mark.set_editor_property('tangent_space_normal', True)
MARK = r'''
float2 d = UV * 2.0 - 1.0;
// A ragged edge: a sole never leaves a perfect oval.
float r2 = dot(d, d) * (1.0 + 0.22 * sin(d.x * 9.0 + d.y * 4.0) * sin(d.y * 11.0));
float hollow = saturate(1.0 - r2);
Opacity = smoothstep(0.0, 0.5, hollow) * 0.72;
// The rim of the hollow leans toward its centre.
NormalOut = normalize(float3(-d * smoothstep(0.1, 0.9, r2) * hollow * 4.0, 1.0));
return float3(0.33, 0.39, 0.52);
'''
uv = node(mark, unreal.MaterialExpressionTextureCoordinate, -800, 0)
shape = custom(mark, MARK, ['UV'], [('Opacity', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                                   ('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3)], -500, 0)
MEL.connect_material_expressions(uv, '', shape, 'UV')
MEL.connect_material_property(shape, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(shape, 'Opacity', unreal.MaterialProperty.MP_OPACITY)
MEL.connect_material_property(shape, 'NormalOut', unreal.MaterialProperty.MP_NORMAL)
MEL.recompile_material(mark)

for material in (terrain, ocean, river, mark):
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    stats = MEL.get_statistics(material)
    print(material.get_name(), 'ps instructions', stats.num_pixel_shader_instructions, 'samplers', stats.num_samplers)
