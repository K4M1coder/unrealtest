"""MI_Visor: the gold mirror of the space helmet (C10). Re-runnable."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
path = FOLDER + '/MI_Visor'
visor = unreal.load_asset(path) if EAL.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    'MI_Visor', FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
MEL.set_material_instance_parent(visor, unreal.load_asset(FOLDER + '/M_Paint'))
MEL.set_material_instance_vector_parameter_value(visor, 'Color', unreal.LinearColor(0.55, 0.33, 0.08, 1.0))
MEL.set_material_instance_scalar_parameter_value(visor, 'Metallic', 1.0)
MEL.set_material_instance_scalar_parameter_value(visor, 'Roughness', 0.08)
assert EAL.save_loaded_asset(visor, False), 'MI_Visor not saved'
