"""How long the game stands still when the player is sent somewhere new: eight places, then the first again.
Run: sh Scripts/agent/teleport_cost.sh   -> Saved/teleport_10000000.json, and the BuildNow lines of the log."""
import sys
import time
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 20.0
    w = C.world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    C.results['places'] = {}
    for name in ('Forest', 'Desert', 'Snow', 'Rock', 'Marsh', 'Savanna', 'Beach', 'Grassland', 'Forest again'):
        place = planet.find_biome(name.split()[0]).normal()
        since = time.perf_counter()
        comp.teleport_to_direction(place)
        call = time.perf_counter() - since
        yield 5.0
        ordered = sorted(dt for t, dt in C.frames if t >= since)
        after = [dt for t, dt in C.frames if t >= since]
        C.results['places'][name] = {'call_ms': round(call * 1000), 'worst_frame_ms': round(max(after) * 1000),
                                     'over_50': sum(dt > 0.05 for dt in after),
                                     'frames': len(ordered), 'median_ms': round(ordered[len(ordered) // 2] * 1000, 1)}
        C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
