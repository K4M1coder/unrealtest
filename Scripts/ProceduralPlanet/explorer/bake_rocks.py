"""Run as an Unreal Python commandlet. The C++ baker never overwrites existing assets."""
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world, 'planet.BakeRocks')
for name in ('GC_PlanetRock', 'GC_PlanetCliff'):
    path = '/Game/ProceduralPlanet/Explorer/' + name
    asset = unreal.load_asset(path)
    if not asset or not unreal.EditorAssetLibrary.does_asset_exist(path):
        raise RuntimeError('Missing collection ' + path)
    unreal.log('Baked ' + path)

# Dedicated instances keep the source packs untouched. Both sides of the break need the Chaos permutation.
usage = next(getattr(unreal.MaterialUsage, n) for n in dir(unreal.MaterialUsage)
             if 'GEOMETRYCOLLECTIONS' in n.replace('_', '').upper())
library = unreal.EditorAssetLibrary
editing = unreal.MaterialEditingLibrary
folder = '/Game/ProceduralPlanet/Explorer/'
for kind, source in (
        ('Rock', '/Game/MWBroadleafForest/Materials/Rocks/MTL_BF_RockLarge_A'),
        ('Cliff', '/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Slab_01/MI_Cliff_Slab_01_Desert')):
    collection = unreal.load_asset(folder + 'GC_Planet' + kind)
    original = unreal.load_asset(source)
    dest = folder + 'MI_Planet' + kind + 'Chaos'
    instance = unreal.load_asset(dest) if library.does_asset_exist(dest) else library.duplicate_asset(source, dest)
    if not isinstance(instance, unreal.MaterialInstanceConstant):
        raise RuntimeError('No material instance at ' + dest)
    editing.set_material_usage_override(instance, usage, True, True)
    editing.update_material_instance(instance)
    if not library.save_loaded_asset(instance, False):
        raise RuntimeError('Could not save ' + dest)
    slots = list(collection.get_editor_property('materials'))
    if original not in slots and instance not in slots:
        raise RuntimeError('Unexpected material slots: ' + str(slots))
    collection.set_editor_property('materials', [instance if m == original else m for m in slots])
    if not library.save_loaded_asset(collection, False):
        raise RuntimeError('Could not save ' + kind)
