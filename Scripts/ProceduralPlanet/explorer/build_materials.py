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

TERRAIN = r'''
float3 n = normalize(N);
float3 w = pow(abs(n), 4.0);
w /= (w.x + w.y + w.z);
float dist = length(Camera);

// Triplanar albedo at two scales so tiling never reads from a distance.
#define TRI(T, S) (Texture2DSample(T, T##Sampler, P.yz / (S)).rgb * w.x + Texture2DSample(T, T##Sampler, P.xz / (S)).rgb * w.y + Texture2DSample(T, T##Sampler, P.xy / (S)).rgb * w.z)
// Up close only the true-size copy: a much larger one underfoot reads as stretched blades.
#define BLEND(T, S) lerp(TRI(T, S), TRI(T, (S) * 7.3), saturate((dist - 700.0) / 3500.0) * 0.8)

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
snow = lerp(float3(0.74, 0.76, 0.80), snow, 0.4);
ground = lerp(ground, snow * 1.15, snowAmount);

// Colour proper to the biome: straw savanna, black scoria, blue ice.
ground *= float3(TintRG, TintB.x);

// Water and snow (docs/specs/humidite.md): what the place holds (TintB.y), plus what the weather added.
float water = Forced >= 0.0 ? saturate(Forced) : saturate(TintB.y + Soak);
water = lerp(water, 0.1, sunk);
float parched = 1.0 - smoothstep(0.02, 0.1, water);
ground = lerp(ground, dot(ground, float3(0.3, 0.59, 0.11)) * float3(1.35, 1.2, 0.98), parched * 0.7);
ground *= 1.0 - saturate((water - 0.2) / 0.65) * 0.55;
float level = dot(n, normalize(P));
// Hollows: two octaves of value noise; they widen as the ground takes more water.
float hollow = 0;
for (int o = 0; o < 2; ++o)
{
    float3 q = P / (o ? 67.0 : 210.0), c = floor(q), f = frac(q);
    f = f * f * (3.0 - 2.0 * f);
    #define H3(v) frac(sin(dot(v, float3(12.9898, 78.233, 37.719))) * 43758.5453)
    hollow += (o ? 0.35 : 0.65) * lerp(lerp(lerp(H3(c), H3(c + float3(1,0,0)), f.x), lerp(H3(c + float3(0,1,0)), H3(c + float3(1,1,0)), f.x), f.y),
                                      lerp(lerp(H3(c + float3(0,0,1)), H3(c + float3(1,0,1)), f.x), lerp(H3(c + float3(0,1,1)), H3(c + float3(1,1,1)), f.x), f.y), f.z);
    #undef H3
}
float filled = smoothstep(0.75, 1.0, water);
float puddle = saturate(filled * 4.0) * saturate((level - 0.97) * 60.0) * smoothstep(0.02, -0.04, hollow - 0.3 - filled * 0.18);
// The sea covers what lies below it: no puddle there, and nothing to shine like one.
puddle *= 1.0 - sunk;
ground *= 1.0 - puddle * 0.35;
float cover = SnowCover * saturate((level - 0.55) * 3.0) * (1.0 - washed);
ground = lerp(ground, snow * 1.15, cover);
snowAmount = max(snowAmount, cover);

// Detail normals, same projections (whiteout blend).
#define NRM(T, S, U) (Texture2DSample(T, T##Sampler, U / (S)).rg * 2.0 - 1.0)
#define TRIN(T, S, OUT) { float2 a = NRM(T, S, P.yz); float2 b = NRM(T, S, P.xz); float2 c = NRM(T, S, P.xy); OUT = float3(0, a.x, a.y) * w.x + float3(b.x, 0, b.y) * w.y + float3(c.x, c.y, 0) * w.z; }
float3 gN, rN, sN, nN, fN;
TRIN(GrassN, 150.0, gN);
TRIN(ForestN, 220.0, fN);
TRIN(RockN, 900.0, rN);
TRIN(SandN, 220.0, sN);
TRIN(SnowN, 600.0, nN);
float3 detail = lerp(gN, fN, smoothstep(0.55, 0.95, lush));
detail = lerp(detail, sN, sandAmount);
detail = lerp(detail, rN * 1.4, rockAmount);
detail = lerp(detail, nN * 0.6, snowAmount);
float fade = 1.0 - saturate((dist - 4000.0) / 20000.0) * 0.7;
NormalOut = normalize(n + detail * 0.9 * fade);

Roughness = lerp(0.92, 0.78, rockAmount);
Roughness = lerp(Roughness, 0.3, smoothstep(0.45, 0.85, water));
Roughness = lerp(Roughness, 0.55, snowAmount);
Roughness = lerp(Roughness, 0.04, puddle * (1.0 - cover));
Roughness = lerp(Roughness, 0.9, sunk);
NormalOut = normalize(lerp(NormalOut, n, puddle * (1.0 - cover)));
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
radius = node(terrain, unreal.MaterialExpressionScalarParameter, -1000, 500, parameter_name='PlanetRadius', default_value=300000.0)

names = ['P', 'N', 'Weights', 'Snow', 'Camera', 'PlanetRadius', 'TintRG', 'TintB', 'Soak', 'SnowCover', 'Forced'] + list(TEXTURES)
shader = custom(terrain, TERRAIN, names,
                [('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Roughness', unreal.CustomMaterialOutputType.CMOT_FLOAT1)], -600, 0)
MEL.connect_material_expressions(position, '', shader, 'P')
MEL.connect_material_expressions(normal, '', shader, 'N')
MEL.connect_material_expressions(vertex, '', shader, 'Weights')
MEL.connect_material_expressions(vertex, 'A', shader, 'Snow')
MEL.connect_material_expressions(camera, '', shader, 'Camera')
MEL.connect_material_expressions(radius, '', shader, 'PlanetRadius')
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

OCEAN = r'''
float3 up = normalize(P);
float t = Time;
float3 slope = 0;
// A wave a few pixels long only draws a moire, in straight dark bands seen from a plane (T170): it fades
// out as its period nears two pixels, and the slope it takes away widens the reflection instead. It also fades
// once so many of its periods are in view that their repetition shows.
#define SEEN(len) saturate((16.0 - dist / (len)) / 12.0)
#if PIXELSHADER
#define KEPT(along, len) saturate((0.35 - fwidth(along) / (len)) * 5.0)
#else
#define KEPT(along, len) 1.0
#endif
float lost = 0;   // variance of the slopes no longer drawn
@BEND@// Twelve travelling waves; their analytic gradient gives the normal.
float3 dirs[6] = { float3(0.82,0.33,0.47), float3(-0.41,0.79,0.45), float3(0.21,-0.55,0.81),
                   float3(-0.76,-0.28,-0.59), float3(0.55,0.60,-0.58), float3(-0.12,0.95,-0.29) };
float dist = length(Camera);
for (int i = 0; i < 12; ++i)
{
    float3 d = dirs[i % 6];
    if (i >= 6) d = normalize(d.zxy * float3(1, -1, 1) + d * 0.3);
    float len = 2600.0 * pow(0.72, i);
    float k = 6.28318 / len;
    float along = dot(Q, d);
    float phase = along * k + t * sqrt(980.0 * k) + i * 1.7;
    float keep = KEPT(along, len) * SEEN(len);
    slope += d * cos(phase) * 0.055 * keep;
    lost += 0.5 * 0.055 * 0.055 * (1.0 - keep * keep);
}
slope -= up * dot(slope, up);
NormalOut = normalize(up - slope);

// The geometric swell (same table as PlanetWaves.cpp) tilts the normal too.
float3 swellDirs[4] = { float3(0.82,0.33,0.47), float3(-0.41,0.79,0.45), float3(0.21,-0.55,0.81), float3(-0.76,-0.28,-0.59) };
float lengths[4] = { 5200.0, 3100.0, 1900.0, 1100.0 };
float amps[4] = { 38.0, 22.0, 12.0, 7.0 };
float depth = saturate(Depth);
float gain = (1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17)) * saturate(depth * 1500.0 / 400.0);
float height = 0;
float3 tilt = 0;
for (int j = 0; j < 4; ++j)
{
    float k = 6.28318530718 / lengths[j];
    float along = dot(Q, swellDirs[j]);
    float phase = along * k + t * sqrt(980.0 * k) + j * 1.7;
    float keep = KEPT(along, lengths[j]) * SEEN(lengths[j]);
    float steep = amps[j] * gain * k;
    height += amps[j] * gain * sin(phase);
    tilt += swellDirs[j] * (steep * cos(phase) * keep);
    lost += 0.5 * steep * steep * (1.0 - keep * keep);
}
#undef KEPT
#undef SEEN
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
    #define H3(v) frac(sin(dot(v, float3(12.9898, 78.233, 37.719))) * 43758.5453)
    float n = lerp(lerp(lerp(H3(c), H3(c + float3(1,0,0)), f.x), lerp(H3(c + float3(0,1,0)), H3(c + float3(1,1,0)), f.x), f.y),
                   lerp(lerp(H3(c + float3(0,0,1)), H3(c + float3(1,0,1)), f.x), lerp(H3(c + float3(0,1,1)), H3(c + float3(1,1,1)), f.x), f.y), f.z);
    #undef H3
    breakup += (n - 0.5) * (fine ? 0.8 : 1.4) * (o < 2 ? 1.0 - blend : blend);
}
float foam = saturate((0.07 - depth) * 20.0) * saturate(surf * 0.5 + breakup * 0.8 + 0.35);
// Whitecaps on the highest crests when the wind picks up. The crests of four waves meet on a regular lattice,
// which shows from a plane (T170): from further away, where no crest can be told apart, they fall in gusts.
float3 gq = P / 3700.0 + t * float3(0.03, -0.02, 0.015);
float3 gc = floor(gq), gf = frac(gq);
gf = gf * gf * (3.0 - 2.0 * gf);
#define H3(v) frac(sin(dot(v, float3(12.9898, 78.233, 37.719))) * 43758.5453)
float gust = lerp(lerp(lerp(H3(gc), H3(gc + float3(1,0,0)), gf.x), lerp(H3(gc + float3(0,1,0)), H3(gc + float3(1,1,0)), gf.x), gf.y),
                  lerp(lerp(H3(gc + float3(0,0,1)), H3(gc + float3(1,0,1)), gf.x), lerp(H3(gc + float3(0,1,1)), H3(gc + float3(1,1,1)), gf.x), gf.y), gf.z);
#undef H3
float caps = lerp(saturate((height - 42.0) / 22.0), saturate((gust - 0.68) * 7.0), saturate((dist - 4000.0) / 6000.0));
foam = max(foam, caps * saturate(breakup * 1.6) * saturate(1.0 - dist / 40000.0));
// Streaks of foam where the current runs fast.
foam = max(foam, saturate((speed - 0.55) * 2.0) * saturate(breakup * 1.3 - 0.25) * saturate(1.0 - dist / 30000.0));
// GGX: alpha is roughness squared, and alpha squared grows by twice the variance of the unseen slopes.
Roughness = lerp(pow(pow(0.07, 4.0) + 2.0 * lost, 0.25), 0.6, foam);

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
// Only the foam covers the surface; elsewhere one looks through it.
Coverage = foam;
return float3(0.75, 0.78, 0.80);
'''

SWELL = r'''
float3 up = normalize(P);
float3 dirs[4] = { float3(0.82,0.33,0.47), float3(-0.41,0.79,0.45), float3(0.21,-0.55,0.81), float3(-0.76,-0.28,-0.59) };
float lengths[4] = { 5200.0, 3100.0, 1900.0, 1100.0 };
float amps[4] = { 38.0, 22.0, 12.0, 7.0 };
float t = Time;
float height = 0;
@BEND@for (int i = 0; i < 4; ++i)
{
    float k = 6.28318530718 / lengths[i];
    height += amps[i] * sin(dot(Q, dirs[i]) * k + t * sqrt(980.0 * k) + i * 1.7);
}
height *= (1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17)) * saturate(saturate(Depth) * 1500.0 / 400.0);
return up * height;
'''
OCEAN, SWELL = OCEAN.replace('@BEND@', BEND), SWELL.replace('@BEND@', BEND)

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
shader = custom(ocean, OCEAN, ['P', 'Depth', 'Camera', 'Time', 'World', 'Walker', 'Turbid', 'Mud'],
                [('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Roughness', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Scattering', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Absorption', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Coverage', unreal.CustomMaterialOutputType.CMOT_FLOAT1)], -600, 0)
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
MEL.connect_material_expressions(camera, '', shader, 'Camera')
MEL.connect_material_expressions(time, '', shader, 'Time')
MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(shader, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
to_world_normal(ocean, shader, 'NormalOut', -200, 250)
swell = custom(ocean, SWELL, ['P', 'Depth', 'Time'], [], -600, 500)
MEL.connect_material_expressions(position, '', swell, 'P')
MEL.connect_material_expressions(vertex, 'R', swell, 'Depth')
MEL.connect_material_expressions(time, '', swell, 'Time')
offset = node(ocean, unreal.MaterialExpressionTransform, -200, 500,
              transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
              transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
MEL.connect_material_expressions(swell, '', offset, '')
MEL.connect_material_property(offset, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
MEL.recompile_material(ocean)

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

for material in (terrain, ocean, mark):
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    stats = MEL.get_statistics(material)
    print(material.get_name(), 'ps instructions', stats.num_pixel_shader_instructions, 'samplers', stats.num_samplers)
