"""What the wildlife costs (T274): the same still view, animals there and gone in turn. Run: sh Scripts/agent/fauna_cost.sh -> Saved/fauna_cost_*.json.
BIOMES=Savanna,Beach."""
import os, sys, time
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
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
        told = {'animals': fauna.get_animal_count(), 'bodies': len(bodies), 'with': [], 'without': []}
        for lap in range(8):
            on = lap % 2 == 0
            fauna.set_component_tick_enabled(on)
            for c in bodies: c.set_hidden_in_game(not on)
            yield 1.5
            start = time.perf_counter()
            yield 4.0
            seen = sorted(d for t, d in C.frames if t > start)
            told['with' if on else 'without'].append([round(seen[len(seen) // 2] * 1000.0, 2), round(seen[int(len(seen) * 0.95)] * 1000.0, 2)])
        fauna.set_component_tick_enabled(True)
        for c in bodies: c.set_hidden_in_game(False)
        C.results[name] = told; C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
