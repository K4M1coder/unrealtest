"""M_PlanetClouds: the engine's cloud material, with its pattern tied to the planet, and over the low clouds the middle and high ones
as volumes (T287, cloud_volume.hlsl): the layer holds the three storeys, LowStretch says how much of it is the low clouds'. The world is brought back around the player every
few kilometres (AProceduralPlanet::OriginShift): the engine's own material reads world positions, and every cloud leapt by as much.
Run with -run=pythonscript -AllowCommandletRendering (editor closed)."""
from pathlib import Path
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer/'
assets = unreal.EditorAssetLibrary
library = unreal.MaterialEditingLibrary
for name in ('MI_PlanetClouds', 'M_PlanetClouds'):
    if assets.does_asset_exist(FOLDER + name):
        assets.delete_asset(FOLDER + name)
# Without a window the registry does not know the engine's folders: the asset is loaded, then copied as an object.
source = unreal.load_asset('/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud')
assert source
master = unreal.AssetToolsHelpers.get_asset_tools().duplicate_asset('M_PlanetClouds', FOLDER.rstrip('/'), source)
assert master
nodes = list(library.get_material_expressions(master))
print('CLOUDS nodes', len(nodes))


def reader(kind):
    """The node of this kind fed by a world position, and that position."""
    for node in nodes:
        if isinstance(node, kind):
            for source in library.get_inputs_for_material_expression(master, node):
                if source and source.get_class().get_name() == 'MaterialExpressionWorldPosition':
                    return node, source
    raise RuntimeError('no reader %s' % kind)


def less(position, other, y):
    """position - other."""
    home = library.create_material_expression(master, unreal.MaterialExpressionSubtract, -3300, y)
    assert library.connect_material_expressions(position, '', home, 'A')
    assert library.connect_material_expressions(other, '', home, 'B')
    return home


# The pattern: in the frame of the clouds (PlanetClouds in PlanetSky.h), a row and an offset for each axis.
divide, position = reader(unreal.MaterialExpressionDivide)
rows = []
for i, axis in enumerate('XYZ'):
    row = library.create_material_expression(master, unreal.MaterialExpressionVectorParameter, -4400, -1400 + 250 * i)
    row.set_editor_property('parameter_name', 'PlanetClouds' + axis)
    row.set_editor_property('default_value', unreal.LinearColor(*[1.0 if j == i else 0.0 for j in range(3)], 0.0))
    along = library.create_material_expression(master, unreal.MaterialExpressionDotProduct, -4100, -1400 + 250 * i)
    assert library.connect_material_expressions(position, '', along, 'A')
    assert library.connect_material_expressions(row, '', along, 'B')
    total = library.create_material_expression(master, unreal.MaterialExpressionAdd, -3900, -1400 + 250 * i)
    assert library.connect_material_expressions(along, '', total, 'A')
    assert library.connect_material_expressions(row, 'A', total, 'B')
    rows.append(total)
for i in (1, 2):
    pair = library.create_material_expression(master, unreal.MaterialExpressionAppendVector, -3700, -1400 + 250 * i)
    assert library.connect_material_expressions(rows[0], '', pair, 'A')
    assert library.connect_material_expressions(rows[i], '', pair, 'B')
    rows[0] = pair
assert library.connect_material_expressions(rows[0], '', divide, 'A')
# The clear ball of 500 m: about the eye, not about the origin of the world.
length, position = reader(unreal.MaterialExpressionLength)
eye = library.create_material_expression(master, unreal.MaterialExpressionCameraPositionWS, -3600, -700)
assert library.connect_material_expressions(less(position, eye, -700), '', length, '')


# ---- The storeys above (T287).
def make(kind, x, y, **values):
    made = library.create_material_expression(master, kind, x, y)
    for key, value in values.items():
        made.set_editor_property(key, value)
    return made


def join(source, output, target, pin):
    assert library.connect_material_expressions(source, output, target, pin), (source.get_name(), target.get_name(), pin)


def feeds(node):
    """(name of the pin, node behind it) for each input."""
    return list(zip([str(n) for n in library.get_material_expression_input_names(node)], library.get_inputs_for_material_expression(master, node)))


def is_a(node, name):
    return bool(node) and node.get_class().get_name() == 'MaterialExpression' + name


scalar = lambda name, value, y: make(unreal.MaterialExpressionScalarParameter, -5200, y, parameter_name=name, default_value=value)
vector = lambda name, value, y: make(unreal.MaterialExpressionVectorParameter, -5200, y, parameter_name=name, default_value=unreal.LinearColor(*value, 0.0))

# The engine's own clouds keep the bottom of the layer: they read their height in it, stretched.
height = make(unreal.MaterialExpressionCloudSampleAttribute, -5200, -2600)
HEIGHT = 'NormAltitudeInLayer'
low = make(unreal.MaterialExpressionMultiply, -4900, -2600)
join(height, HEIGHT, low, 'A')
join(scalar('LowStretch', 1.0, -2450), '', low, 'B')
moved = 0
for node in nodes:
    for pin, source in feeds(node):
        if is_a(source, 'CloudSampleAttribute'):
            print('CLOUDS height read by', node.get_name(), pin, library.get_input_node_output_name_for_material_expression(node, source))
            join(low, '', node, pin)
            moved += 1
assert moved >= 5, moved

place = make(unreal.MaterialExpressionSubtract, -4900, -2200)
join(make(unreal.MaterialExpressionWorldPosition, -5200, -2250), '', place, 'A')
join(make(unreal.MaterialExpressionDoubleVectorParameter, -5200, -2130, parameter_name='Centre'), '', place, 'B')
here = Path(__file__)
CODE = here.with_name('sheet_noise.hlsl').read_text(encoding='utf-8') + here.with_name('cloud_volume.hlsl').read_text(encoding='utf-8') + '''
FUpper U;
U.Map = Map; U.MapSampler = MapSampler; U.Globe = Globe; U.GlobeSampler = GlobeSampler;
U.P = float3(dot(FromCentre, AxisX), dot(FromCentre, AxisY), dot(FromCentre, AxisZ));
U.Anchor = Anchor; U.East = East; U.North = North; U.GlobeAnchor = GlobeAnchor; U.GlobeEast = GlobeEast; U.GlobeNorth = GlobeNorth;
U.HalfAngle = HalfAngle; U.Age = Time - BakeTime; U.GlobeAge = Time - GlobeTime; U.GlobeSpan = GlobeSpan;
'''
SHARED = {
    'Map': make(unreal.MaterialExpressionTextureObjectParameter, -5200, -1900, parameter_name='Map', texture=unreal.load_asset(FOLDER + 'RT_PlanetCloudMap'),
                sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    'Globe': make(unreal.MaterialExpressionTextureObjectParameter, -5200, -2000, parameter_name='Globe', texture=unreal.load_asset(FOLDER + 'RT_PlanetCloudGlobe'),
                  sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    'FromCentre': place, 'Time': make(unreal.MaterialExpressionTime, -5200, -1750), 'H': height,
    'AxisX': vector('AxisX', (1, 0, 0), -1600), 'AxisY': vector('AxisY', (0, 1, 0), -1400), 'AxisZ': vector('AxisZ', (0, 0, 1), -1200),
    'GlobeAnchor': vector('GlobeAnchor', (0, 0, 1), -1000), 'GlobeEast': vector('GlobeEast', (1, 0, 0), 800), 'GlobeNorth': vector('GlobeNorth', (0, 1, 0), 1000),
    'Anchor': vector('Anchor', (0, 0, 1), -800), 'East': vector('East', (1, 0, 0), -600),
    'North': vector('North', (0, 1, 0), -400), 'HalfAngle': scalar('HalfAngle', 0.2, -200), 'BakeTime': scalar('BakeTime', 0.0, -100),
    'GlobeTime': scalar('GlobeTime', 0.0, 0), 'GlobeSpan': scalar('GlobeSpan', 1.774, 100), 'Eye': vector('Eye', (0, 0, 1.0e7), 1200), 'RadiusMiddle': scalar('RadiusMiddle', 1.015e7, 200),
    'RadiusHigh': scalar('RadiusHigh', 1.018e7, 300), 'Middle': vector('Middle', (0.65, 0.15, 200.0), 400), 'High': vector('High', (0.9, 0.09, 120.0), 600),
}


def shader(code, sources, x, y, kind):
    pins = []
    for name in sources:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    made = make(unreal.MaterialExpressionCustom, x, y, inputs=pins, code=code, output_type=kind)
    for name, source in sources.items():
        join(source, HEIGHT if source == height else '', made, name)
    return made


# Middle and High: bottom and thickness as shares of the layer, thickness in metres.
extinction = shader(CODE + '''
int k = H > High.x - 0.5 * (High.x - Middle.x - Middle.y) ? 1 : 0;
float3 band = k ? High : Middle;
float h = (H - band.x) / band.y;
if (h <= 0.0 || h >= 1.0) return 0.0;
float body = U.Body(k, k ? RadiusHigh : RadiusMiddle);
if (body <= 0.002) return 0.0;
FSheetNoise Noise;
// Turned out of the axes of the tile, so that its repeats do not line up.
float3 q = Noise.Carried(U.P, k, U.Age);
const float3 D = normalize(float3(0.62, 0.35, 0.70));
if (k) q -= D * dot(q, D) * 0.93;   // cirrus: the same fibres as the sheet, combed along D
q = float3(dot(q, float3(0.48, 0.60, 0.64)), dot(q, float3(-0.80, 0.60, 0.0)), dot(q, float3(-0.384, -0.512, 0.768)));
// What a pixel covers here: from high up the grain finer than that is averaged, or it would crawl.
uint3 texels; uint mips;
Grain.GetDimensions(0, texels.x, texels.y, texels.z, mips);
float wide = length(U.P - Eye) * 0.0011;
#define GRAIN(cell) Texture3DSampleLevel(Grain, GrainSampler, q / (cell), log2(max(wide * texels.x / (cell), 1.0))).r
if (k)
{
    float fibre = saturate(0.5 * GRAIN(5.3e4) + 0.3 * GRAIN(1.7e4) + 0.2 * GRAIN(6.1e3));
    return body * 9.0 * fibre * fibre * fibre / band.z * smoothstep(0.0, 0.35, h) * smoothstep(1.0, 0.5, h);
}
float n = 0.44 * GRAIN(6.7e4) + 0.28 * GRAIN(2.3e4) + 0.18 * GRAIN(8.3e3) + 0.10 * GRAIN(2.9e3);
n = saturate(0.5 + (n - 0.5) * 1.6);
// Altocumulus: a flat foot, a head as high as the cell is thick, gnawed at the edges.
float thick = saturate(body / 1.7);
float head = lerp(0.35, 1.0, thick);
float shape = smoothstep(0.0, 0.14, h) * (1.0 - smoothstep(0.5 * head, head, h + (n - 0.5) * 0.5));
return saturate(1.7 * (2.2 * thick * shape - 1.25 * (1.0 - n))) * 6.0 / band.z;
''', dict(SHARED, Grain=next(v for v in nodes if is_a(v, 'TextureObjectParameter') and str(v.get_editor_property('parameter_name')) == 'Noise_Texture3D')),
    -4300, -2300, unreal.CustomMaterialOutputType.CMOT_FLOAT1)

# What says whether there is anything here at all: over 500, something of ours.
gate = next(v for v in nodes if is_a(v, 'VolumetricAdvancedMaterialOutput'))
own = next(source for pin, source in feeds(gate) if pin == 'ConservativeDensity')
flagged = shader(CODE + '''
int k = H > High.x - 0.5 * (High.x - Middle.x - Middle.y) ? 1 : 0;
float3 band = k ? High : Middle;
float4 low = Own;
low.x = HLow < 1.0 ? max(low.x, 0.0) : 0.0;
if (H > band.x && H < band.x + band.y && U.Body(k, k ? RadiusHigh : RadiusMiddle) > 0.002) low.x += 1000.0;
return low;
''', dict(SHARED, HLow=low, Own=own), -4300, -1700, unreal.CustomMaterialOutputType.CMOT_FLOAT4)
join(flagged, '', gate, 'ConservativeDensity')
for node in nodes:
    for pin, source in feeds(node):
        if not is_a(source, 'VolumetricAdvancedMaterialInput'):
            continue
        output = library.get_input_node_output_name_for_material_expression(node, source)
        print('CLOUDS density read by', node.get_name(), pin, output)
        four = 'Float4' in str(output)
        clean = shader('Own.x -= Own.x > 500.0 ? 1000.0 : 0.0; return Own;', {}, -3900, -1700, unreal.CustomMaterialOutputType.CMOT_FLOAT4 if four else unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        pin_in = unreal.CustomInput()
        pin_in.set_editor_property('input_name', 'Own')
        clean.set_editor_property('inputs', [pin_in])
        clean.set_editor_property('code', 'float%d v = Own; v.x -= v.x > 500.0 ? 1000.0 : 0.0; return v;' % (4 if four else 3))
        join(source, str(output), clean, 'Own')
        join(clean, '', node, pin)

last = library.get_material_property_input_node(master, unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
low_out = next(source for pin, source in feeds(last) if pin == 'Default')
both = make(unreal.MaterialExpressionAdd, -4000, -2300)
join(low_out, '', both, 'A')
join(extinction, '', both, 'B')
for pin in ('Default', 'Deferred'):
    join(both, '', last, pin)
library.recompile_material(master)
assert assets.save_loaded_asset(master, False)
look = assets.duplicate_asset('/Game/ProceduralPlanet/Prototype/MI_Clouds_Planet_Test', FOLDER + 'MI_PlanetClouds')
library.set_material_instance_parent(look, master)
library.update_material_instance(look)
print('CLOUDS saved', assets.save_loaded_asset(look, False))
