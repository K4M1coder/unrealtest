"""Matériau des particules d'ambiance (pollen, feuilles, flocons) : deux faces, couleur en paramètre."""
import unreal

FOLDER, NAME = '/Game/ProceduralPlanet/Explorer', 'M_Mote'
MEL = unreal.MaterialEditingLibrary

assert not unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).is_in_play_in_editor(), 'stop PIE first'
path = FOLDER + '/' + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    material = unreal.load_asset(path)
    MEL.delete_all_material_expressions(material)
else:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property('two_sided', True)
material.set_editor_property('used_with_instanced_static_meshes', True)

colour = MEL.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -400, 0)
colour.set_editor_property('parameter_name', 'Colour')
colour.set_editor_property('default_value', unreal.LinearColor(0.8, 0.8, 0.8, 1.0))
glow = MEL.create_material_expression(material, unreal.MaterialExpressionMultiply, -200, 150)
glow.set_editor_property('const_b', 0.25)  # backlit specks stay readable against dark ground
MEL.connect_material_expressions(colour, '', glow, 'A')
MEL.connect_material_property(colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(glow, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
# Round specks: the square plane is cut to a disc.
material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
uv = MEL.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -600, 300)
disc = MEL.create_material_expression(material, unreal.MaterialExpressionCustom, -400, 300)
pin = unreal.CustomInput()
pin.set_editor_property('input_name', 'UV')
disc.set_editor_property('inputs', [pin])
disc.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT1)
disc.set_editor_property('code', 'return step(length(UV - 0.5), 0.5);')
MEL.connect_material_expressions(uv, '', disc, 'UV')
MEL.connect_material_property(disc, '', unreal.MaterialProperty.MP_OPACITY_MASK)
MEL.recompile_material(material)
assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False), 'save failed'
unreal.log('MOTE material saved')
