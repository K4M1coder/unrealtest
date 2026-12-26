"""How the frame time settles after an arrival (E2): one place, nothing touched, median of every 10 s, and the passes of the graphics card
at the start and at the end. Run: sh Scripts/agent/perf_settle.sh [biome] [options] -> Saved/settle_<biome>_<r>.json"""
import os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

BIOME = os.environ.get('BIOME', 'Forest')
LENGTH = float(os.environ.get('SECONDS_', '240'))


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 15.0
    comp.teleport_to_direction(planet.find_biome(BIOME).normal())
    run('planet.Sun 0')
    run('planet.Weather 0')
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-55.0, yaw=40.0), False)
    rows = C.results['rows'] = []
    for i in range(int(LENGTH / 10.0)):
        first = len(C.frames)
        yield 10.0
        dts = sorted(f[1] for f in C.frames[first:])
        rows.append([10 * (i + 1), round(1000 * statistics.median(dts), 2), round(1000 * dts[int(len(dts) * .99)], 1), planet.get_instance_count()])
        C.save()
        if i in (1, int(LENGTH / 10.0) - 2):
            unreal.log('SETTLE profile at %d s' % (10 * (i + 1)))
            run('ProfileGPU')
            yield 3.0
    run('quit')


C.start(scenario)
