"""Matériaux des effets (docs/specs/effets-vehicules.md) : M_Puff, les particules douces des véhicules,
et M_Entry, la gaine de la rentrée atmosphérique posée sur les maillages de ce qui tombe."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary

assert not unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).is_in_play_in_editor(), 'stop PIE first'


def material(name):
    path = FOLDER + '/' + name
    # Made again from nothing: clearing an existing graph leaves some of its old nodes behind.
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        assert unreal.EditorAssetLibrary.delete_asset(path), 'delete failed'
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    asset.set_editor_property('two_sided', True)
    return asset


def node(asset, cls, x, y, **props):
    expression = MEL.create_material_expression(asset, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def custom(asset, code, inputs, size, x, y):
    """HLSL node: inputs is [(name, expression, output name)]."""
    pins = []
    for name, _, _ in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    out = {1: unreal.CustomMaterialOutputType.CMOT_FLOAT1, 3: unreal.CustomMaterialOutputType.CMOT_FLOAT3}[size]
    expression = node(asset, unreal.MaterialExpressionCustom, x, y, inputs=pins, output_type=out, code=code)
    for name, source, output in inputs:
        assert MEL.connect_material_expressions(source, output, expression, name), name
    return expression


def save(asset):
    MEL.recompile_material(asset)
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), 'save failed'
    unreal.log('FX material saved: %s' % asset.get_name())


# ------------------------------------------------------------------ specks: colour, alpha and glow per instance
puff = material('M_Puff')
puff.set_editor_property('used_with_instanced_static_meshes', True)
puff.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
puff.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
data = [node(puff, unreal.MaterialExpressionPerInstanceCustomData, -900, i * 90, data_index=i,
             const_default_value=1.0 if i < 4 else 0.0) for i in range(5)]
uv = node(puff, unreal.MaterialExpressionTextureCoordinate, -900, 520)
rg = node(puff, unreal.MaterialExpressionAppendVector, -700, 0)
MEL.connect_material_expressions(data[0], '', rg, 'A')
MEL.connect_material_expressions(data[1], '', rg, 'B')
colour = node(puff, unreal.MaterialExpressionAppendVector, -550, 40)
MEL.connect_material_expressions(rg, '', colour, 'A')
MEL.connect_material_expressions(data[2], '', colour, 'B')
# A soft ragged disc: no hard edge, so that specks melt into a cloud instead of reading as beads.
soft = custom(puff, '''float2 p = UV * 2.0 - 1.0;
float r = length(p);
float ragged = 0.75 + 0.25 * sin(p.x * 7.0 + p.y * 3.0 + Alpha * 40.0) * sin(p.y * 9.0 - p.x * 4.0);
return saturate((1.0 - r) * 1.7) * ragged * Alpha;''',
              [('UV', uv, ''), ('Alpha', data[3], '')], 1, -450, 400)
fade = node(puff, unreal.MaterialExpressionDepthFade, -200, 400, fade_distance_default=25.0)
assert MEL.connect_material_expressions(soft, '', fade, 'Opacity')
glow = custom(puff, 'return Colour * Glow * 12.0;', [('Colour', colour, ''), ('Glow', data[4], '')], 3, -250, 200)
MEL.connect_material_property(colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(glow, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(fade, '', unreal.MaterialProperty.MP_OPACITY)
rough = node(puff, unreal.MaterialExpressionConstant, -200, 300, r=1.0)
MEL.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
save(puff)

# ------------------------------------------------------------------ entry: a sheath on the faces into the wind,
# and, on a second copy, the same shape drawn out behind the silhouette
entry = material('M_Entry')
entry.set_editor_property('used_with_skeletal_mesh', True)
entry.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
entry.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
wind = node(entry, unreal.MaterialExpressionVectorParameter, -1100, 0, parameter_name='Wind',
            default_value=unreal.LinearColor(0.0, 0.0, -1.0, 0.0))
heat = node(entry, unreal.MaterialExpressionScalarParameter, -1100, 150, parameter_name='Heat', default_value=1.0)
stretch = node(entry, unreal.MaterialExpressionScalarParameter, -1100, 250, parameter_name='Stretch', default_value=0.0)
normal = node(entry, unreal.MaterialExpressionVertexNormalWS, -1100, 350)
place = node(entry, unreal.MaterialExpressionWorldPosition, -1100, 450)
origin = node(entry, unreal.MaterialExpressionObjectPositionWS, -1100, 550)
time = node(entry, unreal.MaterialExpressionTime, -1100, 650)
pixel = node(entry, unreal.MaterialExpressionPixelNormalWS, -1100, 750)
camera = node(entry, unreal.MaterialExpressionCameraVectorWS, -1100, 850)
# Noise that runs downwind, in the frame of the object: streaks, not spots.
NOISE = '''float3 q = (P - O) * 0.045;
float3 along = W.xyz * dot(q, W.xyz);
float3 across = q - along;
float s = dot(along, W.xyz) * 0.35 + T * 14.0;
float n = sin(across.x * 5.1 + sin(across.z * 3.7 + s * 0.7)) * sin(across.y * 4.3 + sin(across.x * 2.9 + s))
        * sin(across.z * 4.7 + s * 1.3);
float Noise = saturate(0.5 + 0.8 * n);
'''
offset = custom(entry, NOISE + '''float3 N3 = normalize(N);
float behind = saturate(0.25 - dot(N3, W.xyz));
return N3 * 2.5 - W.xyz * Stretch * behind * (0.25 + 1.1 * Noise);''',
                [('P', place, ''), ('O', origin, ''), ('W', wind, ''), ('T', time, ''), ('N', normal, ''),
                 ('Stretch', stretch, '')], 3, -600, 350)
light = custom(entry, NOISE + '''float3 N3 = normalize(N);
float facing = dot(N3, W.xyz);
float rim = 1.0 - abs(dot(N3, V));
if (Stretch > 0.0)
{
	// The tail: only what was drawn out behind, orange turning red, torn by the noise.
	// and fading out towards its tip, so the body stays readable inside it.
	float fade = saturate(1.1 - dot(O - P, W.xyz) / (Stretch * 0.9 + 60.0));
	float tail = saturate(0.3 - facing) * Noise * Noise * fade * fade;
	return lerp(float3(1.0, 0.1, 0.01), float3(1.0, 0.38, 0.05), Noise) * tail * (0.2 + 0.8 * rim) * Heat * 1.4;
}
// The sheath: white hot where the air is met head on, fading round the sides.
float front = saturate(facing);
float3 colour = lerp(float3(1.0, 0.2, 0.02), float3(1.0, 0.75, 0.4), front * front);
return colour * (front * front * 2.2 + pow(rim, 3.0) * saturate(facing + 0.45) * 2.0) * (0.6 + 0.8 * Noise) * Heat * 1.3;''',
               [('P', place, ''), ('O', origin, ''), ('W', wind, ''), ('T', time, ''), ('N', pixel, ''), ('V', camera, ''),
                ('Stretch', stretch, ''), ('Heat', heat, '')], 3, -600, 0)
MEL.connect_material_property(light, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(offset, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
save(entry)
