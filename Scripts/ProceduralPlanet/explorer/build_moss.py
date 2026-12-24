"""The moss of the forest rocks: olive, not the neon green of the library in full sun (T253)."""
import unreal

LOOK = '/Game/NordicForest/Materials/MI_Rock_Granite'
look = unreal.load_asset(LOOK)
assert unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(look, 'MossTint', unreal.LinearColor(0.66, 0.36, 2.2, 1.0))
unreal.MaterialEditingLibrary.update_material_instance(look)
assert unreal.EditorAssetLibrary.save_loaded_asset(look, False), 'moss not saved'
unreal.log('MOSS tint saved')
