"""G28, E2: what rain, leaves and storm cost in a forest, standing still: same place, states in turn, three rounds.
Run: sh Scripts/agent/rain_cost.sh   -> Saved/raincost_10000000.json; threads and card from Saved/Profiling/CSV (one file per state and round)."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

# name, weather, falling things drawn
STATES = (('clear', 0, 1), ('clear_bare', 0, 0), ('rain', 1, 1), ('rain_bare', 1, 0), ('storm', 4, 1), ('storm_bare', 4, 0))


def scenario():
    yield 3.0
    w = C.world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    comp.teleport_to_direction(planet.find_biome('Forest').normal())
    yield 30.0
    rows = C.results['rows'] = []
    for turn in range(3):
        last = None
        for name, weather, motes in STATES:
            run('planet.Weather %d' % weather)
            run('planet.Motes %d' % motes)
            yield 14.0 if weather != last else 2.0
            last = weather
            run('csvprofile start CSVFILENAME=raincost_%s_%d.csv' % (name, turn))
            times = []
            left = 5.0
            while left > 0.0:
                dt = unreal.GameplayStatics.get_world_delta_seconds(w)
                times.append(dt * 1000.0)
                left -= dt
                yield 0.0
            run('csvprofile stop')
            times.sort()
            rows.append({'state': name, 'turn': turn, 'ms': round(times[len(times) // 2], 2), 'p99': round(times[int(len(times) * 0.99)], 1), 'frames': len(times)})
            C.save()
            yield 1.0
    run('quit')


C.start(scenario)
