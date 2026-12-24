"""M_PlanetWet: the film of water and snow laid over people, animals, vehicles and objects. Re-runnable,
with play stopped. UPlanetExposure drives it."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary

SNOW = open('h:/ue5.8/CodexMCPTest/Scripts/ProceduralPlanet/explorer/snow.hlsl', encoding='utf-8').read()

CODE = SNOW + """
// Below the line the body waded to, its own water and snow; above, what the sky left.
bool low = World.z < LineZ;
float water = max(Water, low ? LineWater : 0.0);
float wet = saturate((water - 0.2) / 0.6);
float depth;
float cover = SnowLaw.Mask(low ? LineSnow : Snow, Normal.z, 0.0, World - Origin, depth);
// Seen edge on, the film mirrored the white sky of a rainy day: a drawn outline round the jaw and the sleeves (T259).
float film = wet * 0.38 * smoothstep(0.05, 0.55, dot(normalize(Normal), Eye));
// Skin is warm and keeps no snow; the top of the head is under the hair and takes no film at all.
if (Skin > 0.5) { cover = 0.0; film *= 1.0 - smoothstep(0.35, 0.75, Normal.z); }
// Under the sea surface nothing shows: neither film nor snow.
Opacity = saturate(max(film, cover * 0.92)) * saturate((World.z - SeaZ) / 3.0);
Roughness = lerp(0.18, 0.65, saturate(cover * 2.0));
return lerp(float3(0.0, 0.0, 0.0), float3(0.78, 0.8, 0.85), saturate(cover / max(Opacity, 0.001)));
"""


def node(material, cls, x, y, **props):
    expression = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def main():
    path = FOLDER + '/M_PlanetWet'
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
        MEL.delete_all_material_expressions(material)
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            'M_PlanetWet', FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    # Hair is composed after the ordinary see-through surfaces and before those drawn after the depth of field (the
    # engine's default): there, the film of the head and the collar was laid over the hair (T259).
    material.set_editor_property('translucency_pass', unreal.MaterialTranslucencyPass.MTP_BEFORE_DOF)
    material.set_editor_property('translucency_lighting_mode',
                                 unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    material.set_editor_property('used_with_skeletal_mesh', True)
    material.set_editor_property('used_with_morph_targets', True)

    sources = {'World': node(material, unreal.MaterialExpressionWorldPosition, -700, -200),
               'Origin': node(material, unreal.MaterialExpressionObjectPositionWS, -700, -320),
               'Normal': node(material, unreal.MaterialExpressionVertexNormalWS, -700, -80),
               'Eye': node(material, unreal.MaterialExpressionCameraVectorWS, -700, -440)}
    for row, name in enumerate(('Water', 'Snow', 'LineZ', 'LineWater', 'LineSnow', 'SeaZ', 'Skin')):
        sources[name] = node(material, unreal.MaterialExpressionScalarParameter, -700, 60 + row * 100,
                             parameter_name=name, default_value=-1.0e9 if name == 'SeaZ' else 0.0)
    custom = node(material, unreal.MaterialExpressionCustom, -300, 0, code=CODE,
                  output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for name in sources:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    custom.set_editor_property('inputs', pins)
    extra = []
    for name in ('Opacity', 'Roughness'):
        output = unreal.CustomOutput()
        output.set_editor_property('output_name', name)
        output.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        extra.append(output)
    custom.set_editor_property('additional_outputs', extra)
    for name, source in sources.items():
        assert MEL.connect_material_expressions(source, '', custom, name), name
    MEL.connect_material_property(custom, '', unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(custom, 'Opacity', unreal.MaterialProperty.MP_OPACITY)
    MEL.connect_material_property(custom, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
    # The film stands clear of the body: flush with it, it wore the body's own shadow in stripes. Snow has a thickness.
    lift = node(material, unreal.MaterialExpressionCustom, -300, 500, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                code='return Normal * (0.15 + 1.5 * saturate(1.5 * max(Snow, LineSnow)) * saturate(Normal.z + 0.2));')
    pins = []
    for name in ('Normal', 'Snow', 'LineSnow'):
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    lift.set_editor_property('inputs', pins)
    for name in ('Normal', 'Snow', 'LineSnow'):
        assert MEL.connect_material_expressions(sources[name], '', lift, name), name
    MEL.connect_material_property(lift, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    MEL.recompile_material(material)
    assert unreal.EditorAssetLibrary.save_loaded_asset(material, False), 'not saved'
    print('M_PlanetWet built')


main()
