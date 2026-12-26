"""T318: what of the ground springs into view. The camera stands still and the planet is told that the eye comes nearer (SetDetailEye): every change in
the film is then a jump between two finenesses, none is movement. Three flights: at a man's height, from a low plane, coming down from the sky.
Run: sh Scripts/agent/seams_film.sh, then python Scripts/agent/seams_read.py"""
import json, math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

# name, height of the camera (m), how far back the eye starts (m, along the ground and up), speed (m/s), frames
# A runner's eye starts 120 m back: from farther the coarse ground it asks for rises over the camera.
RUNS = [('sol', 1.7, 120.0, 0.0, 8.0, 480), ('avion', 250.0, 4000.0, 0.0, 250.0, 480), ('descente', 3000.0, 0.0, 30000.0, 1600.0, 560)]
STILL = 45   # frames filmed before the eye moves: what the picture does by itself


def scenario():
    yield 18.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    ML, V3 = unreal.MathLibrary, unreal.Vector
    for command in ('planet.Weather 0', 'DisableAllScreenMessages', 'planet.Fauna 0', 'planet.Detail 1', 'planet.Sun 0', 'r.MotionBlurQuality 0',
                    'ShowFlag.Cloud 0', 'ShowFlag.Translucency 0', 'ShowFlag.Fog 0', 'ShowFlag.Decals 0'):
        run(command)
    if os.environ.get('PLANTS', '0') == '0':
        run('ShowFlag.InstancedStaticMeshes 0')
    comp.teleport_to_direction(planet.find_biome(os.environ.get('PLACE', 'Grassland')).normal()); yield 25.0
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-35.0, yaw=40.0), False)
    eye = unreal.PlanetInput.spawn_test_wall(w, pawn.get_actor_location(), unreal.Rotator(), V3(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    C.hide_body(pawn)
    here = pawn.get_actor_location()
    # Towards the highest land around: the view that shows most ground.
    def rise(yaw):
        way = V3(math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0.0)
        return sum(planet.ground_at(here + way * (d * 100.0)) for d in (300, 700, 1500, 3000))
    yaw = max(range(0, 360, 15), key=rise)
    way = V3(math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0.0)
    only = [r for r in os.environ.get('RUNS', '').split(',') if r]
    C.results['runs'] = out = []
    number = 0
    for name, high, back, up, speed, frames in RUNS:
        if only and name not in only:
            continue
        ground = here + V3(0, 0, planet.ground_at(here) - planet.altitude_at(here))
        at = ground + V3(0, 0, high * 100.0)
        # In local coordinates the ground falls away under a straight line: the eye keeps the camera's height above the sea.
        start = at - way * (back * 100.0) + V3(0, 0, up * 100.0)
        if back:
            start = start + V3(0, 0, planet.altitude_at(at) - planet.altitude_at(start))
        look = ML.make_rot_from_x(way + V3(0, 0, -0.05 if high < 10 else -0.25 if high < 1000 else -0.6))
        eye.set_actor_location_and_rotation(at, look, False, True)
        pc.set_view_target_with_blend(eye, 0.0)
        planet.set_detail_eye(start, True); yield 14.0
        way_long = (at - start).length()
        before = planet.get_update_count()
        run('r.DumpingMovie %d' % frames)
        done, shown = 0.0, []
        for i in range(frames):
            if i >= STILL and done < way_long:
                done = min(way_long, done + speed * 100.0 / 30.0)
                p = ML.v_lerp(start, at, done / way_long)
                if back:
                    p = p + V3(0, 0, planet.altitude_at(at) - planet.altitude_at(p))
                planet.set_detail_eye(p, True)
            shown.append([round((way_long - done) / 100.0), planet.get_visible_tile_count()])
            yield 0.0
        out.append({'name': name, 'first': number, 'frames': frames, 'still': STILL, 'left_m': shown, 'updates': planet.get_update_count() - before})
        number += frames
        C.save(); yield 4.0
        C.keep_film('seams/' + name)
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
