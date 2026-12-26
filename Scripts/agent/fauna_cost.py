"""What the wildlife costs (T274): the same still view, animals there and gone in turn. Run: sh Scripts/agent/fauna_cost.sh -> Saved/fauna_cost_*.json.
BIOMES=Savanna,Beach.
Ways: all; still (drawn, not computed); unseen (computed, not drawn); flat (no shadows); none."""
import os, sys, time
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 12.0
    w = C.world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    fauna = planet.get_editor_property('fauna')
    unreal.SystemLibrary.execute_console_command(w, 'planet.Sun 0')
    for name in os.environ.get('BIOMES', 'Savanna,Beach').split(','):
        comp.teleport_to_direction(planet.find_biome(name).normal()); yield 25.0
        bodies = [c for c in planet.get_components_by_class(unreal.InstancedStaticMeshComponent)
                  if c.get_editor_property('static_mesh') and c.get_editor_property('static_mesh').get_name().startswith('SM_Fauna_')]
        told = {'animals': fauna.get_animal_count(), 'bodies': len(bodies), 'frame_ms': {}}
        shaded = [c.get_editor_property('cast_shadow') for c in bodies]
        for lap in range(15):
            way = ('all', 'still', 'unseen', 'flat', 'none')[lap % 5]
            planet_ticks = way not in ('still', 'none')
            unreal.SystemLibrary.execute_console_command(w, 'planet.Fauna %d' % planet_ticks)
            for c, s in zip(bodies, shaded):
                c.set_hidden_in_game(way in ('unseen', 'none')); c.set_cast_shadow(s and way != 'flat')
            yield 1.5
            start = time.perf_counter()
            yield 4.0
            seen = sorted(d for t, d in C.frames if t > start)
            told['frame_ms'].setdefault(way, []).append([round(seen[len(seen) // 2] * 1000.0, 2), round(seen[int(len(seen) * 0.95)] * 1000.0, 2)])
        unreal.SystemLibrary.execute_console_command(w, 'planet.Fauna 1')
        for c, s in zip(bodies, shaded): c.set_hidden_in_game(False); c.set_cast_shadow(s)
        C.results[name] = told; C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
