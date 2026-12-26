"""The matter of the machines (T267): each parked craft from a few metres, then its flank and its seat from close by. Pictures in
Saved/Screenshots, list and frame times in Saved/paint_<r>.json. Run: sh Scripts/agent/paint_look.sh"""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 18.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.Weather 0')
    cam = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE'][0]
    arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    arm.set_editor_property('target_arm_length', 0.0)
    for flag in ('do_collision_test', 'enable_camera_lag', 'enable_camera_rotation_lag'):
        arm.set_editor_property(flag, False)
    for offset in ('socket_offset', 'target_offset'):
        arm.set_editor_property(offset, unreal.Vector(0.0, 0.0, 0.0))
    arm.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, True)
    cam.set_actor_hidden_in_game(True)
    cam.set_actor_enable_collision(False)
    pc.set_view_target_with_blend(cam, 0.0)
    C.results['views'] = views = []
    for craft in [v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v != cam]:   # the hidden plane carries the eye
        kind = craft.get_editor_property('kind').name
        middle, half = craft.get_actor_bounds(True)
        size = max(half.x, half.y, half.z)
        ahead, right, up = craft.get_actor_forward_vector(), craft.get_actor_right_vector(), craft.get_actor_up_vector()
        seat = craft.get_actor_location() + up * 110.0
        for name, eye, at in (('whole', middle + ahead * size * 1.3 + right * size * 1.3 + up * size * 0.6, middle),
                              ('flank', middle + right * (min(half.y, half.x) * 0.5 + 130.0) + up * 60.0, middle),
                              ('seat', seat + right * 70.0 + up * 70.0 - ahead * 30.0, seat + ahead * 30.0 - up * 30.0)):
            rot = unreal.MathLibrary.find_look_at_rotation(eye, at)
            cam.set_actor_location_and_rotation(eye, rot, False, True)
            arm.set_world_rotation(rot, False, True)
            yield 1.5
            start = len(C.frames)
            yield 1.0
            times = sorted(f[1] for f in C.frames[start:])
            views.append({'kind': kind, 'view': name, 'ms': round(times[len(times) // 2] * 1000.0, 1)})
            run('HighResShot 1')
            yield 1.0
    C.save()
    run('quit')


C.start(scenario)
