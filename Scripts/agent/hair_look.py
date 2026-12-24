"""Hair under the rain (T259): the head from behind, from the side and from three quarters, dry, then after a minute of rain.
ORDER=1 adds the rain views with the hair drawn after every see-through surface, to tell what covers it.
Run: sh Scripts/agent/hair_look.sh; pictures in Saved/Screenshots."""
import os, sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 20.0
    run('planet.Weather 0')
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=40.0), False)
    cam = [v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE'][0]
    arm = cam.get_component_by_class(unreal.SpringArmComponent)
    for key, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False),
                       ('enable_camera_rotation_lag', False), ('socket_offset', unreal.Vector()), ('target_offset', unreal.Vector())):
        arm.set_editor_property(key, value)
    arm.set_relative_location(unreal.Vector(), False, True)
    cam.set_actor_hidden_in_game(True)
    cam.set_actor_enable_collision(False)
    pc.set_view_target_with_blend(cam, 0.0)

    def views():
        head = pawn.mesh.get_socket_location('head')
        ahead, side = pawn.get_actor_forward_vector(), pawn.get_actor_right_vector()
        for way in (ahead * -1.0, side, ahead * 0.7 + side * 0.7):
            eye = head + way * 85.0 + unreal.Vector(0.0, 0.0, 12.0)
            rot = unreal.MathLibrary.make_rot_from_x((head - eye).normal())
            for step in range(12):
                cam.set_actor_location_and_rotation(eye, rot, False, True)
                arm.set_world_rotation(rot, False, True)
                yield 0.1
            run('HighResShot 1')
            yield 0.7

    yield 4.0
    yield from views()
    run('planet.Weather 1')
    yield 60.0
    yield from views()
    if os.environ.get('ORDER'):
        run('r.HairStrands.ComposeAfterTranslucency 2')
        yield 1.0
        yield from views()
    run('quit')


C.start(scenario)
