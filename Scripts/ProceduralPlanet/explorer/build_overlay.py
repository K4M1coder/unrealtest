"""M_PlanetWet: the film of water and snow laid over people, animals, vehicles and objects. Re-runnable,
with play stopped. UPlanetExposure drives it."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary

SNOW = open(unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer/snow.hlsl', encoding='utf-8').read()

CODE = SNOW + """
// Everything is read on the body at rest, in the frame of its owner: the snow moves with an arm, a door or a hull that heels, it never slides
// over them (D207). Frame: the vertical of the owner in the axes of this part, and the height of its origin over the lowest point.
float3 scale = GetPrimitiveData(Parameters).NonUniformScale.xyz;
float3 at = Rest * scale;
float up = dot(normalize(RestNormal / max(scale, 0.001)), Frame.xyz);
// What spins (wheels, propellers) carries its snow on top while it stands and throws it off as it turns: kept on the wheel, half a white tyre
// went round and round (D207).
bool spins = Spins > 0.5;
if (spins) up = normalize(Normal).z;
float3 mark = spins ? float3(0.0, 0.0, 0.0) : at;
// Below the line the body waded to, its own water and snow; above, what the sky left.
float low = LineCm > 0.0 ? 1.0 - smoothstep(-1.5, 1.5, dot(mark, Frame.xyz) + Frame.w - LineCm) : 0.0;
float water = max(Water, low * LineWater);
float wet = saturate((water - 0.2) / 0.6);
float depth;
float pixel = GetScreenPosition(Parameters).w * 2.0 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w;
float cover = SnowLaw.MaskAt(lerp(Snow, LineSnow, low) * (spins ? 1.0 - saturate(Spun) : 1.0), up, at * Grain, pixel * Grain, depth);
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
               'Normal': node(material, unreal.MaterialExpressionVertexNormalWS, -700, -80),
               'Eye': node(material, unreal.MaterialExpressionCameraVectorWS, -700, -440)}
    # The body before its bones move it: only the vertices know it.
    raw = {}
    for row, (name, cls) in enumerate((('Rest', unreal.MaterialExpressionPreSkinnedPosition), ('RestNormal', unreal.MaterialExpressionPreSkinnedNormal))):
        raw[name] = node(material, cls, -1100, -320 + row * 120)
        sources[name] = node(material, unreal.MaterialExpressionVertexInterpolator, -900, -320 + row * 120)
        assert MEL.connect_material_expressions(raw[name], '', sources[name], ''), name
    raw['Camera'] = node(material, unreal.MaterialExpressionCameraPositionWS, -700, 700)
    frame = node(material, unreal.MaterialExpressionVectorParameter, -1100, 0, parameter_name='Frame',
                 default_value=unreal.LinearColor(0.0, 0.0, 1.0, 0.0), use_custom_primitive_data=True, primitive_data_index=12)
    sources['Frame'] = node(material, unreal.MaterialExpressionAppendVector, -900, 0)
    assert MEL.connect_material_expressions(frame, '', sources['Frame'], 'A') and MEL.connect_material_expressions(frame, 'A', sources['Frame'], 'B')
    sources['Spins'] = node(material, unreal.MaterialExpressionScalarParameter, -900, 320, parameter_name='Spins', default_value=0.0,
                            use_custom_primitive_data=True, primitive_data_index=4)
    for row, name in enumerate(('Water', 'Snow', 'LineCm', 'LineWater', 'LineSnow', 'SeaZ', 'Skin', 'Grain', 'Spun')):
        sources[name] = node(material, unreal.MaterialExpressionScalarParameter, -700, 60 + row * 100,
                             parameter_name=name, default_value=-1.0e9 if name == 'SeaZ' else 1.0 if name == 'Grain' else 0.0)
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
                code='float up = dot(normalize(RestNormal / max(GetPrimitiveData(Parameters).NonUniformScale.xyz, 0.001)), Frame.xyz);\n'
                     'float3 away = World - Camera;\n'
                     # Further off, a texel of shadow grows with the pixel: the lift grows too, or the stripes come back and crawl with the eye (D207).
                     'float pixel = length(away) * 2.0 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w;\n'
                     'return Normal * (0.15 + 1.5 * saturate(1.5 * max(Snow, LineSnow)) * saturate(up + 0.2)) + (Normal - normalize(away)) * min(1.5 * pixel, 12.0);')
    pins = []
    for name in ('Normal', 'Snow', 'LineSnow', 'RestNormal', 'Frame', 'World', 'Camera'):
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    lift.set_editor_property('inputs', pins)
    for name in ('Normal', 'Snow', 'LineSnow', 'RestNormal', 'Frame', 'World', 'Camera'):
        assert MEL.connect_material_expressions(raw[name] if name in raw else sources[name], '', lift, name), name
    MEL.connect_material_property(lift, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    MEL.recompile_material(material)
    assert unreal.EditorAssetLibrary.save_loaded_asset(material, False), 'not saved'
    print('M_PlanetWet built')


main()
