"""B5 (T025): vegetation moved by the wind. The character stands still in a meadow and in a forest; two pictures
0.4 s apart. The difference between them, outside the character, measures how much the plants moved
(Scripts/agent/wind_diff.py). Run: sh Scripts/agent/wind_look.sh; pictures in Saved/Screenshots."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 25.0
    shots = []
    for site in ('start', 'Forest'):
        if site != 'start':
            d = planet.find_biome(site)
            if d.length() < 0.5:
                continue
            comp.teleport_to_direction(d.normal())
            yield 25.0
        for k in range(2):
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            shots.append('%s %d' % (site, k))
            yield 0.4
        yield 2.0
    C.results['shots'] = shots
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
