"""Matériaux des grottes (B12, T197) : M_PlanetCave (roche, mousse, coulures, sable, lichen luisant) et M_CaveMushroom
(champignons bioluminescents, couleur par instance). Lancer sans éditeur ouvert :
UnrealEditor-Cmd UnrealMCPTest.uproject -run=pythonscript -script=<ce fichier> -AgentMode"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary
MEADOW = '/Game/Meadow_Environment_Set/Environment/Landscape/Textures/'
BRUSH = '/Game/Brushify/Materials/Landscape/Textures/'


def new_material(name):
    path = FOLDER + '/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
        MEL.delete_all_material_expressions(material)
        return material
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())


def node(material, cls, x, y, **props):
    expression = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def custom(material, code, inputs, outputs, x, y):
    expression = node(material, unreal.MaterialExpressionCustom, x, y, code=code, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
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


FLOAT1, FLOAT3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3

# ---------------------------------------------------------------- roche
# Vertex colours (PlanetCaves::FMesh): R moss, G glowing lichen, B sand, A where water runs first. UV1 and UV2.x: colour
# of the lichen; UV2.y: share of the weather that gets through the rock. Custom floats 10 and 11: water of the land above,
# and rain sunk into it (PlanetSitesView.cpp).
CAVE = r'''
float3 n = normalize(N);
float3 w = pow(abs(n), 4.0);
w /= (w.x + w.y + w.z);
#define TRIP(T, S) (Texture2DSample(T, T##Sampler, PT.yz / (S)).rgb * w.x + Texture2DSample(T, T##Sampler, PT.xz / (S)).rgb * w.y + Texture2DSample(T, T##Sampler, PT.xy / (S)).rgb * w.z)
#define NRM(T, S, U) (Texture2DSample(T, T##Sampler, U / (S)).rg * 2.0 - 1.0)
#define TRIN(T, S, OUT) { float2 a = NRM(T, S, PT.yz); float2 b = NRM(T, S, PT.xz); float2 c = NRM(T, S, PT.xy); OUT = float3(0, a.x, a.y) * w.x + float3(b.x, 0, b.y) * w.y + float3(c.x, c.y, 0) * w.z; }

// Rock at two sizes: the beds, and the grain one sees from a metre away.
float3 wide = TRIP(RockC, 900.0), fine = TRIP(RockC, 225.0);
float3 rock = wide * lerp(0.55, 1.5, fine.g) * float3(0.95, 0.9, 0.84);
float3 ground = lerp(rock, TRIP(SandC, 220.0) * float3(0.75, 0.66, 0.54), saturate(Cover.b) * 0.75);

// Moss takes the hollows of the grain first.
float grain = fine.g;
float moss = smoothstep(0.15, 0.55, Cover.r + (0.35 - grain) * 0.5 * step(0.02, Cover.r));
float3 green = TRIP(GrassC, 75.0) * float3(0.42, 0.58, 0.24);
ground = lerp(ground, green, moss);

// Water darkens the stone and makes it shine: the same sum as PlanetUnderground::Damp, then more streaks as it grows.
float damp = saturate(0.08 + (0.6 + 0.15 * Through) * Surface + 0.65 * Through * Soak);
float wet = smoothstep(0.9 - damp, 1.2 - damp, Cover.a + (0.35 - grain) * 0.3) * (1.0 - moss * 0.6);
ground *= 1.0 - 0.45 * max(wet, 0.45 * damp);

// Lichen: small crusts, brighter at the rim, only near the mushrooms.
// Round crusts of every size, one at most in each 17 cm cell, sparser away from the patch.
struct FCrust
{
    float3 Hash(float3 c)
    {
        uint3 v = asuint(int3(c)) * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return float3(v >> 8u) / 16777215.0;
    }
    float At(float3 p, float share)
    {
        float most = 0;
        for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) for (int k = -1; k <= 1; ++k)
        {
            float3 c = floor(p) + float3(i, j, k), h = Hash(c), g = Hash(c + 71.0);
            if (g.x > share) continue;
            float size = lerp(0.08, 0.42, g.y * g.y);
            float d = length(p - c - h) / size;
            most = max(most, smoothstep(1.0, 0.35, d) * lerp(0.3, 1.0, g.z));   // no sharp disc: it thins out to its edge
        }
        return most;
    }
};
FCrust Crust;
float lichen = Cover.g > 0.02 ? Crust.At(PT / 17.0 + (float3(grain, wide.g, fine.r) - 0.4) * 1.1, saturate(Cover.g * 0.9)) : 0.0;
ground = lerp(ground, Hue * 0.05 + 0.09, lichen * 0.6);   // a pale crust by day
Glow = Hue * lichen * grain * 1.6 * (0.3 + 0.7 * Cover.g) * GlowNits;

float3 rN, rF, gN;
TRIN(RockN, 900.0, rN);
TRIN(RockN, 225.0, rF);
TRIN(GrassN, 75.0, gN);
float3 detail = lerp(rN * 1.3 + rF * 1.1, gN * 1.2, moss);
NormalOut = normalize(n + detail * (1.0 - 0.3 * wet));
Roughness = lerp(lerp(0.88 - 0.25 * damp, 0.95, moss), 0.3, wet);
return ground;
'''
TEXTURES = {'RockC': BRUSH + 'Cliffs/T_CliffSurface_D', 'RockN': BRUSH + 'Cliffs/T_CliffSurface_N',
            'SandC': MEADOW + 'T_Ground_Sand_01_BC_H',
            'GrassC': MEADOW + 'T_ground_meadow_grass_01_BC_H', 'GrassN': MEADOW + 'T_ground_meadow_grass_01_N'}

cave = new_material('M_PlanetCave')
cave.set_editor_property('tangent_space_normal', False)
local = node(cave, unreal.MaterialExpressionLocalPosition, -1500, -550)
offset = node(cave, unreal.MaterialExpressionVectorParameter, -1500, -400, parameter_name='TextureOffset',
              use_custom_primitive_data=True, primitive_data_index=4)
place = node(cave, unreal.MaterialExpressionAdd, -1250, -450)
MEL.connect_material_expressions(local, '', place, 'A')
MEL.connect_material_expressions(offset, '', place, 'B')
world_normal = node(cave, unreal.MaterialExpressionVertexNormalWS, -1500, 0)
normal = node(cave, unreal.MaterialExpressionTransform, -1250, 0,
              transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
              transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
MEL.connect_material_expressions(world_normal, '', normal, '')
vertex = node(cave, unreal.MaterialExpressionVertexColor, -1500, 200)
cover = node(cave, unreal.MaterialExpressionAppendVector, -1250, 200)
MEL.connect_material_expressions(vertex, '', cover, 'A')
MEL.connect_material_expressions(vertex, 'A', cover, 'B')
uv1 = node(cave, unreal.MaterialExpressionTextureCoordinate, -1500, 400, coordinate_index=1)
uv2 = node(cave, unreal.MaterialExpressionTextureCoordinate, -1500, 500, coordinate_index=2)
blue = node(cave, unreal.MaterialExpressionComponentMask, -1350, 500, r=True, g=False, b=False, a=False)
MEL.connect_material_expressions(uv2, '', blue, '')
through = node(cave, unreal.MaterialExpressionComponentMask, -1350, 560, r=False, g=True, b=False, a=False)
MEL.connect_material_expressions(uv2, '', through, '')
above = {pin: node(cave, unreal.MaterialExpressionScalarParameter, -1250, 400 + slot * 20, parameter_name=pin, default_value=0.0,
                   use_custom_primitive_data=True, primitive_data_index=slot) for slot, pin in ((10, 'Surface'), (11, 'Soak'))}
hue = node(cave, unreal.MaterialExpressionAppendVector, -1200, 450)
MEL.connect_material_expressions(uv1, '', hue, 'A')
MEL.connect_material_expressions(blue, '', hue, 'B')
nits = node(cave, unreal.MaterialExpressionScalarParameter, -1250, 600, parameter_name='GlowNits', default_value=0.05)
shader = custom(cave, CAVE, ['PT', 'N', 'Cover', 'Hue', 'GlowNits', 'Through', 'Surface', 'Soak'] + list(TEXTURES),
                [('NormalOut', FLOAT3), ('Roughness', FLOAT1), ('Glow', FLOAT3)], -600, 0)
for source, pin in ((place, 'PT'), (normal, 'N'), (cover, 'Cover'), (hue, 'Hue'), (nits, 'GlowNits'), (through, 'Through'),
                    (above['Surface'], 'Surface'), (above['Soak'], 'Soak')):
    assert MEL.connect_material_expressions(source, '', shader, pin), pin
for i, (pin, path) in enumerate(TEXTURES.items()):
    texture = unreal.load_asset(path)
    assert texture, path
    MEL.connect_material_expressions(node(cave, unreal.MaterialExpressionTextureObject, -1000, 700 + i * 90, texture=texture), '', shader, pin)
MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(shader, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
MEL.connect_material_property(shader, 'Glow', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
turned = node(cave, unreal.MaterialExpressionTransform, -200, 250,
              transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
              transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
MEL.connect_material_expressions(shader, 'NormalOut', turned, '')
MEL.connect_material_property(turned, '', unreal.MaterialProperty.MP_NORMAL)
MEL.recompile_material(cave)
assert unreal.EditorAssetLibrary.save_asset(FOLDER + '/M_PlanetCave', only_if_is_dirty=False), 'save failed'

# ---------------------------------------------------------------- champignons
MUSHROOM = r'''
// The gills and the rim of the cap glow most, the top hardly: one reads a shape, not a lamp.
float under = saturate(0.55 - 0.6 * dot(normalize(N), normalize(Up)));
float wave = 0.75 + 0.25 * sin(Time * 0.6 + Random * 6.28);
Glow = Hue * (0.12 + 0.88 * under * under) * wave * GlowNits;
return Hue * 0.25 + 0.12;
'''
shroom = new_material('M_CaveMushroom')
shroom.set_editor_property('used_with_instanced_static_meshes', True)
shroom.set_editor_property('used_with_nanite', True)
wn = node(shroom, unreal.MaterialExpressionVertexNormalWS, -900, 0)
up = node(shroom, unreal.MaterialExpressionConstant3Vector, -900, 100, constant=unreal.LinearColor(0, 0, 1, 0))
glow_hue = node(shroom, unreal.MaterialExpressionPerInstanceCustomData3Vector, -900, 200, data_index=0,
                const_default_value=unreal.LinearColor(0.08, 0.9, 0.62, 1.0))
clock = node(shroom, unreal.MaterialExpressionTime, -900, 300)
chance = node(shroom, unreal.MaterialExpressionPerInstanceRandom, -900, 400)
bright = node(shroom, unreal.MaterialExpressionScalarParameter, -900, 500, parameter_name='GlowNits', default_value=0.3)
body = custom(shroom, MUSHROOM, ['N', 'Up', 'Hue', 'Time', 'Random', 'GlowNits'], [('Glow', FLOAT3)], -500, 100)
for source, pin in ((wn, 'N'), (up, 'Up'), (glow_hue, 'Hue'), (clock, 'Time'), (chance, 'Random'), (bright, 'GlowNits')):
    assert MEL.connect_material_expressions(source, '', body, pin), pin
rough = node(shroom, unreal.MaterialExpressionConstant, -300, 300, r=0.45)
MEL.connect_material_property(body, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(body, 'Glow', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
MEL.recompile_material(shroom)
assert unreal.EditorAssetLibrary.save_asset(FOLDER + '/M_CaveMushroom', only_if_is_dirty=False), 'save failed'

# ---------------------------------------------------------------- cascade
# UV1: across the sheet (-1..1) and way fallen (cm); UV2.x: number of the sheet (PlanetCaves::Build).
FALL = r'''
struct FThread
{
    float Hash(float2 c) { uint2 v = asuint(int2(c)) * uint2(1664525u, 1013904223u); v.x ^= v.y >> 13u; v.x *= 2654435761u; v.x += v.y; v.x ^= v.x >> 15u; v.x *= 2246822519u; return float((v.x ^ (v.x >> 13u)) >> 8u) / 16777215.0; }
    float At(float2 p) { float2 c = floor(p), f = p - c; f = f * f * (3.0 - 2.0 * f); return lerp(lerp(Hash(c), Hash(c + float2(1, 0)), f.x), lerp(Hash(c + float2(0, 1)), Hash(c + 1.0), f.x), f.y); }
};
FThread Thread;
// A drop keeps the pattern it left the lip with: threads stretch as the water gains speed.
float left = Time - sqrt(max(Across.y, 0.0) / 490.0);
float s = Sheet * 17.0, x = Across.x + 0.12 * sin(left * 2.3 + s);
float wide = Thread.At(float2(x * 2.2 + s, left * 4.0)), thin = Thread.At(float2(x * 9.0 + s, left * 9.0)), fine = Thread.At(float2(x * 24.0 + s, left * 26.0));
float fallen = saturate(Across.y / 330.0);
float body = 0.5 * wide + 0.45 * thin + 0.35 * fine;
body *= smoothstep(1.0, 0.25, abs(Across.x) + 0.45 * (wide - 0.5));
Mask = saturate((body - lerp(0.22, 0.4, fallen)) * 2.2) * (Sheet < 0.5 ? 0.85 : 0.6);
Mask = Mask > InterleavedGradientNoise(Parameters.SvPosition.xy, View.StateFrameIndexMod8) ? 1.0 : 0.0;
return lerp(float3(0.32, 0.38, 0.40), float3(0.78, 0.82, 0.84), saturate(0.3 + fallen + 0.5 * fine - 0.25));
'''
fall = new_material('M_CaveFall')
fall.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
fall.set_editor_property('two_sided', True)
across = node(fall, unreal.MaterialExpressionTextureCoordinate, -900, 0, coordinate_index=1)
sheet_uv = node(fall, unreal.MaterialExpressionTextureCoordinate, -900, 100, coordinate_index=2)
sheet = node(fall, unreal.MaterialExpressionComponentMask, -750, 100, r=True, g=False, b=False, a=False)
MEL.connect_material_expressions(sheet_uv, '', sheet, '')
seconds = node(fall, unreal.MaterialExpressionTime, -900, 200)
torn = custom(fall, FALL, ['Across', 'Sheet', 'Time'], [('Mask', FLOAT1)], -500, 100)
for source, pin in ((across, 'Across'), (sheet, 'Sheet'), (seconds, 'Time')):
    assert MEL.connect_material_expressions(source, '', torn, pin), pin
MEL.connect_material_property(torn, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(torn, 'Mask', unreal.MaterialProperty.MP_OPACITY_MASK)
MEL.connect_material_property(node(fall, unreal.MaterialExpressionConstant, -300, 300, r=0.35), '', unreal.MaterialProperty.MP_ROUGHNESS)
MEL.recompile_material(fall)
assert unreal.EditorAssetLibrary.save_asset(FOLDER + '/M_CaveFall', only_if_is_dirty=False), 'save failed'
unreal.log('CAVE materials saved')
