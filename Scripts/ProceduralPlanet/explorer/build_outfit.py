"""Matières des tenues (C13, T070) : M_PlanetGarment (vêtements du personnage reteints) et M_PlanetCloth (accessoires et
tissus simulés, couleur par sommet). Lancer sans éditeur ouvert :
UnrealEditor-Cmd UnrealMCPTest.uproject -run=pythonscript -script=<ce fichier> -AgentMode
Effacer d'abord les deux fichiers .uasset : le code les garde charges, et Unreal s'arrete si on vide un materiau garde charge."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary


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

DEFAULTS = '/Game/MetaHumans/Common/Textures/'

# ---------------------------------------------------------------- vêtements reteints
# The bright colour of the cloth takes one dye, its greys the other; folds, seams and weave stay those of the texture.
DYE = r'''
float top = max(Cloth.r, max(Cloth.g, Cloth.b)), low = min(Cloth.r, min(Cloth.g, Cloth.b));
float vivid = smoothstep(0.25, 0.6, (top - low) / max(top, 0.02));
return lerp(Plain, Vivid, vivid) * saturate(top * Gain);
'''
garment = new_material('M_PlanetGarment')
for flag in ('used_with_skeletal_mesh', 'used_with_morph_targets', 'used_with_clothing'):
    garment.set_editor_property(flag, True)
textures = {}
for i, (name, default, kind) in enumerate((('BaseColor', 'T_Default_BaseColor_White', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR),
                                           ('Normal', 'T_Default_NormalMap', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL),
                                           ('Specular', 'T_Default_Masks_SpecRoughMetal', unreal.MaterialSamplerType.SAMPLERTYPE_MASKS))):
    texture = unreal.load_asset(DEFAULTS + default)
    assert texture, default
    textures[name] = node(garment, unreal.MaterialExpressionTextureSampleParameter2D, -1000, i * 300, parameter_name=name, texture=texture, sampler_type=kind)
dye = custom(garment, DYE, ['Cloth', 'Vivid', 'Plain', 'Gain'], [], -500, 0)
MEL.connect_material_expressions(textures['BaseColor'], 'RGB', dye, 'Cloth')
for i, name in enumerate(('Vivid', 'Plain')):
    MEL.connect_material_expressions(node(garment, unreal.MaterialExpressionVectorParameter, -800, -300 + 120 * i, parameter_name=name, default_value=unreal.LinearColor(0.5, 0.5, 0.5, 1)), '', dye, name)
MEL.connect_material_expressions(node(garment, unreal.MaterialExpressionScalarParameter, -800, -50, parameter_name='Gain', default_value=1.0), '', dye, 'Gain')
MEL.connect_material_property(dye, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(textures['Normal'], 'RGB', unreal.MaterialProperty.MP_NORMAL)
MEL.connect_material_property(textures['Specular'], 'R', unreal.MaterialProperty.MP_SPECULAR)
MEL.connect_material_property(textures['Specular'], 'G', unreal.MaterialProperty.MP_ROUGHNESS)
# Puff, cm: cloth held off the body by the air inside (space suit).
puff = node(garment, unreal.MaterialExpressionMultiply, -300, 900)
MEL.connect_material_expressions(node(garment, unreal.MaterialExpressionVertexNormalWS, -600, 900), '', puff, 'A')
MEL.connect_material_expressions(node(garment, unreal.MaterialExpressionScalarParameter, -600, 1050, parameter_name='Puff', default_value=0.0), '', puff, 'B')
MEL.connect_material_property(puff, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
MEL.recompile_material(garment)
assert unreal.EditorAssetLibrary.save_asset(FOLDER + '/M_PlanetGarment', only_if_is_dirty=False), 'save failed'

# ---------------------------------------------------------------- accessoires
# UV0 in cm on the cloth.
# Water and snow (UPlanetExposure, primitive data 9 and 10; 12 to 15: the vertical of the wearer in the axes of the part). The speckle follows the cloth.
SNOW = open(unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer/snow.hlsl', encoding='utf-8').read()
WEAVE = SNOW + r'''
float2 p = UV * 7.0;
float thread = 0.5 + 0.5 * sin(p.x * 6.283) * sin(p.y * 6.283);
float2 q = UV * 0.35;
float worn = 0.5 + 0.25 * sin(q.x * 3.1 + 1.7 * sin(q.y * 2.3)) + 0.25 * sin(q.y * 2.7 + 1.3 * sin(q.x * 1.9));
float close = saturate(1.0 - fwidth(p.x) * 1.5);
Roughness = 0.82 + 0.12 * worn;
float3 colour = Dye * lerp(1.0, 0.72 + 0.4 * thread, close) * (0.82 + 0.3 * worn);
float wet = saturate((Water - 0.2) / 0.6), depth;
float pixel = GetScreenPosition(Parameters).w * 2.0 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w;
float cover = Snow > 0.01 ? SnowLaw.MaskAt(Snow, dot(normalize(Normal), normalize(Up)), float3(UV, 7.0), pixel, depth) : 0.0;
Roughness = lerp(lerp(Roughness, 0.4, wet), 0.65, cover);
return lerp(colour * (1.0 - 0.4 * wet), float3(0.78, 0.8, 0.85), cover * 0.92);
'''
cloth = new_material('M_PlanetCloth')
cloth.set_editor_property('two_sided', True)
weave = custom(cloth, WEAVE, ['UV', 'Dye', 'Water', 'Snow', 'Normal', 'Up'], [('Roughness', FLOAT1)], -500, 0)
MEL.connect_material_expressions(node(cloth, unreal.MaterialExpressionTextureCoordinate, -900, 0), '', weave, 'UV')
MEL.connect_material_expressions(node(cloth, unreal.MaterialExpressionVertexColor, -900, 150), '', weave, 'Dye')
for i, name in enumerate(('Water', 'Snow')):
    MEL.connect_material_expressions(node(cloth, unreal.MaterialExpressionScalarParameter, -900, 300 + 100 * i, parameter_name=name, default_value=0.0,
                                          use_custom_primitive_data=True, primitive_data_index=9 + i), '', weave, name)
MEL.connect_material_expressions(node(cloth, unreal.MaterialExpressionVertexNormalWS, -900, 520), '', weave, 'Normal')
upward = node(cloth, unreal.MaterialExpressionTransform, -700, 620, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
              transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
MEL.connect_material_expressions(node(cloth, unreal.MaterialExpressionVectorParameter, -900, 620, parameter_name='Frame', default_value=unreal.LinearColor(0, 0, 1, 0),
                                      use_custom_primitive_data=True, primitive_data_index=12), '', upward, '')
MEL.connect_material_expressions(upward, '', weave, 'Up')
MEL.connect_material_property(weave, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(weave, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
MEL.connect_material_property(node(cloth, unreal.MaterialExpressionConstant, -300, 300, r=0.25), '', unreal.MaterialProperty.MP_SPECULAR)
MEL.recompile_material(cloth)
assert unreal.EditorAssetLibrary.save_asset(FOLDER + '/M_PlanetCloth', only_if_is_dirty=False), 'save failed'
unreal.log('OUTFIT materials saved')
