"""Ponds, marshes and channels from the air (T246): the same views with the relief at its coarsest and at its finest, what each
costs, the first view without its water, and the ground under a grid of points of the picture.
Run: sh Scripts/agent/pond_look.sh -> Saved/pond_10000000.json, pictures in Saved/Screenshots.
PLACES, UP (height of the eye, m), YAWS, DETAILS."""
import os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 12.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    listed = lambda name, usual: os.environ.get(name, usual).split(',')
    work = []
    C.hooks.append(lambda dt: work.append((dt * 1000.0,) + (lambda f: (f.x, f.y, f.z))(planet.get_frame_work())))
    C.results['views'] = []
    for place in listed('PLACES', 'Marsh'):
        comp.teleport_to_direction(planet.find_biome(place).normal()); yield 8.0
        C.results['usual_detail_8s_after'] = round(planet.get_detail_factor(), 2)
        p = pawn.get_actor_location()
        eye = unreal.PlanetInput.spawn_test_wall(w, p, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
        eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
        C.hide_body(pawn, True)
        for yaw in listed('YAWS', '0,90,180,270'):
            eye.set_actor_location_and_rotation(p + unreal.Vector(0, 0, float(os.environ.get('UP', '1000')) * 100.0), unreal.Rotator(roll=0.0, pitch=-33.0, yaw=float(yaw)), False, True)
            pc.set_view_target_with_blend(eye, 0.0)
            for detail in listed('DETAILS', '0.4,1'):
                run('planet.Detail ' + detail); yield 9.0
                first = len(work); yield 3.0
                row = {'place': place, 'yaw': yaw, 'detail': round(planet.get_detail_factor(), 2), 'tiles': planet.get_visible_tile_count(),
                       'frame_game_render_gpu_ms': [round(statistics.median(column), 2) for column in zip(*work[first:])], 'points': []}
                run('HighResShot 1'); yield 1.5
                size = pc.get_viewport_size()
                for j in range(8, 20, 2):
                    for i in range(0, 20, 2):
                        hit = pc.deproject_screen_position_to_world((i + 0.5) / 20.0 * size[0], (j + 0.5) / 20.0 * size[1])
                        at, way = hit[-2], hit[-1]
                        for _ in range(12):
                            at = at + way * max(0.0, planet.altitude_at(at))
                        row['points'].append([i, j, round(planet.ground_at(at)), round(planet.water_level_at(at)), planet.get_tile_level_at(planet.direction_at(at))])
                C.results['views'].append(row); C.save()
            if yaw == listed('YAWS', '0')[0]:
                run('r.Water.SingleLayer 0'); yield 1.0
                run('HighResShot 1'); yield 1.5
                run('r.Water.SingleLayer 1'); yield 0.5
        pc.set_view_target_with_blend(pawn, 0.0); C.hide_body(pawn, False)
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
