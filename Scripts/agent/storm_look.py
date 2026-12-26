"""G28: a storm. Forest in calm air, then in the storm, a strike 60 m off, a tree struck, the plain under the storm, the sea, a snowstorm.
Run: sh Scripts/agent/storm_look.sh; pictures in Saved/Screenshots, figures in Saved/storm_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V2 = unreal.Vector2D


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    yield 15.0
    rows = C.results['rows'] = []

    def note(name):
        s = pawn.get_component_by_class(unreal.PlanetStorm)
        c = s.get_counts() if s else unreal.IntVector(0, 0, 0)
        times = []
        for _ in range(40):
            times.append(unreal.GameplayStatics.get_world_delta_seconds(w) * 1000.0)
            yield 0.02
        times.sort()
        rows.append({'when': name, 'flashes': c.x, 'strikes': c.y, 'trees': c.z, 'over_m': round((planet.altitude_at(pawn.get_actor_location()) - planet.ground_at(pawn.get_actor_location())) / 100.0, 1),
                     'rain': round(pawn.get_component_by_class(unreal.PlanetFalling).get_shown().x, 2), 'ms': round(times[20], 1), 'ms95': round(times[38], 1)})
        C.save()

    def film(name, count=3, gap=0.7):
        for _ in range(count):
            run('HighResShot 1')
            yield gap
        yield from note(name)

    def strike(name, metres, count=3):
        s = pawn.get_component_by_class(unreal.PlanetStorm)
        if s:
            s.strike(metres)
        yield 0.04
        yield from film(name, count, 0.25)

    for name, weather, place in (('forest calm', 0, 'Forest'), ('forest storm', 4, 'Forest'), ('plain storm', 4, 'Grassland'), ('sea storm', 4, 'Beach'), ('snowstorm', 5, 'Snow')):
        if os.environ.get('PLACES') and place not in os.environ['PLACES'].split(','):
            continue
        run('planet.Weather %d' % weather)
        comp.teleport_to_direction(planet.find_biome(place).normal())
        yield 18.0
        yield from film(name, 4)
        if weather == 4:
            yield from strike(name + ' far', 900.0)
            yield 3.0
            yield from strike(name + ' near', 60.0)
            yield 4.0
            yield from film(name + ' after', 1)
            # Left alone: how often does it flash by itself?
            yield 20.0
            yield from note(name + ' alone')
    run('quit')


C.start(scenario)
