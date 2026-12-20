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
