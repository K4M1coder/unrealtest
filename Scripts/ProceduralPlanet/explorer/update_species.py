"""Put the species table of build_map.py in the existing map, and touch nothing else in it.
Run with -run=pythonscript (editor closed)."""
import unreal

source = open(unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer/build_map.py', encoding='utf-8').read()
exec(source[:source.index('def game_mode')])   # the tables only: the rest rebuilds the map
levels.load_level(MAP)
planet = next(a for a in actors.get_all_level_actors() if isinstance(a, unreal.ProceduralPlanet))
before = len(planet.get_editor_property('species'))
planet.set_editor_property('species', vegetation())
levels.save_current_level()
print('SPECIES', before, '->', len(planet.get_editor_property('species')))
