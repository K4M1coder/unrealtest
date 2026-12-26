"""Water and snow on people, machines and animals (G18): each machine dry, after a minute of rain, then under settled snow; the
walker coming out of a lake, with the line of the water. Run: DAYLIGHT=1 sh Scripts/agent/wet_look.sh; pictures in Saved/Screenshots,
figures in Saved/wet_<r>.json."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    yield 15.0
    run('planet.Weather 0')
    if os.environ.get('DAYLIGHT'):
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=40.0), False)
    # The boat holds the camera: it lies far away on its water.
    camera = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'BOAT'][0]
    arm = camera.get_components_by_class(unreal.SpringArmComponent)[0]
    for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False),
                        ('enable_camera_rotation_lag', False), ('socket_offset', unreal.Vector(0, 0, 0)), ('target_offset', unreal.Vector(0, 0, 0))):
        arm.set_editor_property(prop, value)
    camera.set_actor_hidden_in_game(True)
    camera.set_actor_enable_collision(False)
    C.results['shots'] = []

    def shoot(label, target, away, high):
        middle, extent = target.get_actor_bounds(True)
        reach = max(extent.x, extent.y, extent.z, 100.0) * away
        for step in range(6):
            middle, _ = target.get_actor_bounds(True)
            eye = middle + unreal.Vector(reach * 0.75, reach * 0.66, reach * high)
            look = unreal.MathLibrary.make_rot_from_x((middle - eye).normal())
            camera.set_actor_location_and_rotation(eye, look, False, True)
            arm.set_world_rotation(look, False, True)
            pc.set_view_target_with_blend(camera, 0.0)
            if step == 5:
                run('HighResShot 1')
            yield 0.25
        C.results['shots'].append(label)
        C.save()
        yield 1.0

    fleet = [v for v in planet.get_vehicle_pawns() if v and v != camera]
    name = lambda v: v.get_editor_property('kind').name if isinstance(v, unreal.PlanetCraft) else v.get_class().get_name()
    only = os.environ.get('ONLY', '')
    fleet = [v for v in fleet if not only or any(o in name(v) for o in only.split(','))]
    for state, orders, wait in (('rain', ('planet.Weather 1',), 70.0), ('snow', ('planet.Weather 2', 'planet.SnowCover 0.8'), 6.0)):
        for order in orders:
            run(order)
        yield wait
        yield from shoot(state + ' walker', pawn, 1.9, 0.3)
        for v in fleet:
            yield from shoot(state + ' ' + name(v), v, 1.9, 0.55)
    run('planet.SnowCover -1')
    run('planet.Weather 0')
    # Out of the water: the line stays on the clothes.
    pc.set_view_target_with_blend(pawn, 0.0)
    shore = planet.find_biome('water:lake').normal()
    ground = planet.direction_at(pawn.get_actor_location())
    if shore.length() > 0.5:
        comp.teleport_to_direction(shore)
        yield 12.0
        yield from shoot('in the lake', pawn, 2.2, 0.4)
        pc.set_view_target_with_blend(pawn, 0.0)
        comp.teleport_to_direction(ground)
        yield 8.0
        yield from shoot('out of the lake', pawn, 1.9, 0.3)
    run('quit')


C.start(scenario)
