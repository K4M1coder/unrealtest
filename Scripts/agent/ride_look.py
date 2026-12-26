"""D9: the driver of every machine. Stands beside it, gets in (a picture half way), sits (from the front and from the side),
looks from the seat, gets out (a picture half way). The sun is put over the place: pictures only. ONLY=PLANE,BOAT keeps some.
Run: sh Scripts/agent/ride_look.sh; pictures in Saved/Screenshots, figures in Saved/ride_<r>.json."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

KINDS = ['BOAT', 'PLANE', 'HYBRID', 'BICYCLE', 'MOTORBIKE', 'CAR', 'HELICOPTER', 'SUBMARINE', 'ROADSTER', 'OFFROAD']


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
    kind_of = lambda v: v.get_editor_property('kind').name if isinstance(v, unreal.PlanetCraft) else ''
    cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
    rows = C.results.setdefault('rides', [])
    only = [k for k in os.environ.get('ONLY', '').split(',') if k]
    for kind in KINDS:
        if only and kind not in only:
            continue
        if kind in ('ROADSTER', 'OFFROAD'):
            cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
            craft = next((v for v in cars if ('offroad' in v.get_class().get_name().lower()) == (kind == 'OFFROAD')), None)
        else:
            craft = next((v for v in planet.get_vehicle_pawns() if kind_of(v) == kind), None)
        if not craft:
            rows.append({'kind': kind, 'found': False})
            continue
        craft.set_actor_hidden_in_game(False)
        craft.set_actor_enable_collision(True)
        cam = next(v for v in planet.get_vehicle_pawns() if kind_of(v) == ('HELICOPTER' if kind == 'PLANE' else 'PLANE'))
        arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
        kept = {p: arm.get_editor_property(p) for p in ('target_arm_length', 'do_collision_test', 'enable_camera_lag', 'socket_offset')}
        for p, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False), ('socket_offset', unreal.Vector(0, 0, 0))):
            arm.set_editor_property(p, value)
        cam.set_actor_enable_collision(False)
        cam.set_actor_hidden_in_game(True)
        seat = [None]

        def look(ahead, aside, up, aim_up=0.0):
            at = craft.get_actor_location() + unreal.Vector(0, 0, aim_up)
            f, r = craft.get_actor_forward_vector(), craft.get_actor_right_vector()
            eye = at + f * ahead + r * aside + unreal.Vector(0, 0, up)
            rot = unreal.MathLibrary.make_rot_from_x((at - eye).normal())
            cam.set_actor_location_and_rotation(eye, rot, False, True)
            for c in cam.get_components_by_class(unreal.SpringArmComponent):
                c.set_world_rotation(rot, False, True)
                c.set_relative_location(unreal.Vector(0, 0, 0), False, True)

        def hold(dt):
            if seat[0]:
                look(*seat[0])
                pc.set_view_target_with_blend(cam, 0.0)
        C.hooks.append(hold)
        comp.teleport_to_direction(planet.direction_at(craft.get_actor_location()))
        yield 6.0
        origin, extent = craft.get_actor_bounds(True)
        beside = craft.get_actor_location() - craft.get_actor_right_vector() * (min(extent.x, extent.y) + 90.0)
        beside.z = max(beside.z, pawn.get_actor_location().z if kind not in ('BOAT', 'SUBMARINE') else beside.z) + 60.0
        pawn.set_actor_location(beside, False, True)
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-42.0, yaw=craft.get_actor_rotation().yaw + 200.0), False)
        far = {'BOAT': 420, 'PLANE': 430, 'HELICOPTER': 430, 'SUBMARINE': 430, 'HYBRID': 420}.get(kind, 300)
        seat[0] = (far * 0.75, -far * 0.75, far * 0.32, 90.0)
        yield 1.5
        boarded = comp.enter_vehicle(craft)
        yield 0.3
        run('HighResShot 1')
        yield 2.0
        run('HighResShot 1')
        yield 1.0
        # The controls turned to the right, engine idling: the hands and the moving parts follow.
        unreal.PlanetInput.simulate(unreal.Vector2D(0.0, 1.0), False, False, False, False, False)
        seat[0] = (25.0, -far * 0.8, 60.0, 100.0)
        yield 1.0
        run('HighResShot 1')
        yield 0.5
        seat[0] = (-far * 0.8, -far * 0.7, far * 0.35, 90.0)
        yield 0.5
        run('HighResShot 1')
        yield 1.0
        unreal.PlanetInput.clear_simulation()
        seat[0] = None
        pc.set_view_target_with_blend(craft, 0.0)
        if isinstance(craft, unreal.PlanetCraft):
            craft.set_inside(True)
        yield 1.5
        run('HighResShot 1')
        yield 1.0
        rows.append({'kind': kind, 'boarded': boarded, 'visible': not pawn.get_editor_property('hidden')})
        if isinstance(craft, unreal.PlanetCraft):
            craft.set_inside(False)
        seat[0] = (far * 0.75, -far * 0.75, far * 0.32, 90.0)
        yield 0.5
        comp.exit_vehicle()
        yield 0.3
        run('HighResShot 1')
        yield 1.5
        seat[0] = None
        C.hooks.remove(hold)
        pc.set_view_target_with_blend(pawn, 0.0)
        rows[-1]['on_foot'] = pc.get_controlled_pawn() == pawn
        C.save()
    run('quit')


C.start(scenario)
