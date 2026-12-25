"""C16 swim at level 1: pictures of the swimmer from the side at rest, then swimming forward, with the speed and the
movement mode. FILM=12 EVERY=0.09: a whole stroke. UNDER=1: seen from below the surface. Run: sh Scripts/agent/swim_look.sh; pictures in Saved/Screenshots, numbers in Saved/swim_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

SITE = os.environ.get('SITE', 'water:warmsea')


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 20.0
    comp.teleport_to_direction(planet.find_biome(SITE).normal())
    yield 15.0
    unreal.SystemLibrary.execute_console_command(w, 'planet.Weather 0')
    unreal.SystemLibrary.execute_console_command(w, 'planet.SmoothView 0')
    if os.environ.get('DAYLIGHT'):
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-55.0, yaw=40.0), False)
    planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE']
    cam = min(planes, key=lambda v: (v.get_actor_location() - pawn.get_actor_location()).length())
    arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False),
                        ('enable_camera_rotation_lag', False), ('socket_offset', unreal.Vector(0, 0, 0)), ('target_offset', unreal.Vector(0, 0, 0))):
        arm.set_editor_property(prop, value)
    cam.set_actor_hidden_in_game(True)
    move = pawn.get_component_by_class(unreal.CharacterMovementComponent)
    samples = []

    def shoot(label):
        p = pawn.get_actor_location()
        fwd = pawn.get_actor_forward_vector()
        right = pawn.get_actor_right_vector()
        eye = p + right * 380.0 + fwd * 60.0 + unreal.Vector(0.0, 0.0, 90.0)
        if os.environ.get('UNDER'):
            eye = p + right * 260.0 + fwd * 40.0 + unreal.Vector(0.0, 0.0, -90.0)
        rot = unreal.MathLibrary.find_look_at_rotation(eye, p)
        cam.set_actor_location_and_rotation(eye, rot, False, True)
        arm.set_world_rotation(rot, False, True)
        samples.append({'label': label, 'speed_cms': round(pawn.get_velocity().length(), 1),
                        'mode': str(move.movement_mode), 'underwater': comp.is_underwater()})
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')

    pc.set_view_target_with_blend(cam, 0.0)
    for i in range(3):
        shoot('rest')
        yield 0.35
    # Real input path: forward, then forward with the boost key.
    for label, boost in (('forward', False), ('fast', True)):
        unreal.PlanetInput.simulate(unreal.Vector2D(0.0, 1.0), False, False, boost, False, False)
        yield 4.0
        for i in range(int(os.environ.get('FILM', '4'))):
            unreal.PlanetInput.simulate(unreal.Vector2D(0.0, 1.0), False, False, boost, False, False)
            shoot(label)
            yield float(os.environ.get('EVERY', '0.3'))
    unreal.PlanetInput.clear_simulation()
    C.results['samples'] = samples
    C.save()
    yield 1.0
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
