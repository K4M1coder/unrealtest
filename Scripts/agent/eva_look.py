"""Space walk (C10): steps out weightless above the planet, tries the six ways of the thrusters, is looked at from four sides,
then falls back to the ground braking with the thrusters and walks. Run: DAYLIGHT=1 sh Scripts/agent/eva_look.sh;
pictures in Saved/Screenshots, figures in Saved/eva_<r>.json."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    sim = unreal.PlanetInput.simulate
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    yield 15.0
    run('planet.Weather 0')
    if os.environ.get('DAYLIGHT'):
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-35.0, yaw=pawn.get_actor_rotation().yaw + 150.0), False)
    height = lambda: (planet.altitude_at(pawn.get_actor_location()) - max(0.0, planet.ground_at(pawn.get_actor_location()))) / 100.0
    comp.lift_to(float(os.environ.get('EVA_KM', '6')) * 1.0e5)
    yield 4.0
    C.results['altitude_m'] = round(height())
    C.results['mode'] = str(pawn.get_editor_property('character_movement').get_editor_property('movement_mode'))
    # Each way for two seconds: the speed gained along it, m/s.
    C.results['thrust'] = thrust = {}
    pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=pawn.get_actor_rotation().yaw))
    yield 0.5
    look, right, up = pawn.get_actor_forward_vector(), pawn.get_actor_right_vector(), unreal.Vector(0.0, 0.0, 1.0)
    for name, move, jump, crouch, way in (('ahead', V(1, 0), False, False, look), ('back', V(-1, 0), False, False, look * -1.0),
                                          ('right', V(0, 1), False, False, right), ('left', V(0, -1), False, False, right * -1.0),
                                          ('up', V(0, 0), True, False, up), ('down', V(0, 0), False, True, up * -1.0)):
        before = pawn.get_velocity().dot(way)
        sim(move, jump, crouch, False, False, False)
        yield 2.0
        thrust[name] = round((pawn.get_velocity().dot(way) - before) / 100.0, 1)
        sim(V(0, 0), False, False, False, False, False)
        yield 0.3
    C.save()
    for turn, pitch in ((0.0, -12.0), (150.0, -8.0), (90.0, -35.0), (200.0, 20.0)):
        pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=pitch, yaw=pawn.get_actor_rotation().yaw + turn))
        yield 2.0
        run('HighResShot 1')
        yield 1.5
    # Seen from the front, on a free camera.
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
    view = [None]

    def follow(dt):
        yaw = math.radians(pawn.get_actor_rotation().yaw + view[0][0])
        at = pawn.get_actor_location()
        spot = at + unreal.Vector(math.cos(yaw) * view[0][1], math.sin(yaw) * view[0][1], view[0][2])
        rot = unreal.MathLibrary.make_rot_from_x((at - spot).normal())
        cam.set_actor_location_and_rotation(spot, rot, False, True)
        arm.set_world_rotation(rot, False, True)
    view[0] = (30.0, 260.0, 60.0)
    C.hooks.append(follow)
    pc.set_view_target_with_blend(cam, 0.0)
    for spot in ((30.0, 260.0, 60.0), (200.0, 260.0, 90.0), (60.0, 120.0, 70.0)):
        view[0] = spot
        yield 2.0
        run('HighResShot 1')
        yield 1.5
    C.hooks.remove(follow)
    pc.set_view_target_with_blend(pawn, 0.0)
    # Home from 1200 m: falls, brakes with the thrusters, stands on the ground.
    comp.lift_to(120000.0)
    fastest, t = 0.0, 0.0
    shot = False
    while t < 120.0:
        yield 0.1
        t += 0.1
        sim(V(0, 0), height() < 250.0, False, False, False, False)
        fastest = max(fastest, -pawn.get_velocity().z / 100.0)
        if not shot and height() < 500.0:
            shot = True
            run('HighResShot 1')
        if height() < 1.6 and abs(pawn.get_velocity().z) < 50.0:
            break
    sim(V(0, 0), False, False, False, False, False)
    C.results['fall'] = {'seconds': round(t, 1), 'fastest_m_s': round(fastest, 1), 'height_m': round(height(), 1)}
    yield 4.0
    run('HighResShot 1')
    yield 2.0
    start = pawn.get_actor_location()
    C.walking[0] = pawn
    yield 5.0
    C.walking[0] = None
    C.results['walked_m'] = round((pawn.get_actor_location() - start).length() / 100.0, 1)
    C.results['mode_after'] = str(pawn.get_editor_property('character_movement').get_editor_property('movement_mode'))
    C.save()
    run('quit')


C.start(scenario)
