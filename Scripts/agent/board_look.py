"""D9, T060: on foot to the door, in, and out again, filmed. Starts on the far side of the machine: it has to be walked round.
ONLY=CAR,BICYCLE keeps some; EVERY=0.2 s between pictures. The figures: the time taken each way and where one ends up.
Run: sh Scripts/agent/board_look.sh; pictures in Saved/Screenshots, figures in Saved/board_<r>.json."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

KINDS = ['CAR', 'BICYCLE', 'MOTORBIKE', 'HELICOPTER', 'PLANE', 'HYBRID', 'ROADSTER', 'OFFROAD']
EVERY = float(os.environ.get('EVERY') or 0.2)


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
    rows = C.results.setdefault('boardings', [])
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
        # On the other side of it, its height above the ground kept.
        half = 92.0
        beside = craft.get_actor_location() + craft.get_actor_right_vector() * (min(extent.x, extent.y, 260.0) + 120.0)
        up = beside - planet.get_actor_location()
        beside = planet.get_actor_location() + up.normal() * (planet.radius + planet.ground_at(beside) + half + 5.0)
        pawn.set_actor_location(beside, False, True)
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-42.0, yaw=craft.get_actor_rotation().yaw + 200.0), False)
        far = {'PLANE': 560, 'HELICOPTER': 520, 'HYBRID': 520, 'BICYCLE': 330, 'MOTORBIKE': 330}.get(kind, 430)
        seat[0] = (far * 0.45, -far * 0.9, far * 0.28, 70.0)
        yield 1.5
        row = {'kind': kind}
        rows.append(row)
        mesh = pawn.get_component_by_class(unreal.SkeletalMeshComponent)

        def film(name, limit):
            """Until it is over."""
            spent, since = 0.0, EVERY
            while spent < limit and (comp.is_boarding() or spent < 0.2):
                dt = 0.05
                if since >= EVERY and not os.environ.get('NO_SHOTS'):
                    run('HighResShot 1')
                    since = 0.0
                yield dt
                spent += dt
                since += dt
            row[name] = round(spent, 2)
        comp.board(craft)
        yield from film('in_s', 12.0)
        row['aboard'] = pc.get_controlled_pawn() == craft
        yield 0.6
        run('HighResShot 1')
        yield 1.0
        comp.exit_vehicle()
        yield from film('out_s', 5.0)
        yield 0.6
        run('HighResShot 1')
        yield 0.5
        at = craft.get_actor_transform().inverse_transform_location(pawn.get_actor_location())
        row['stands_at'] = [round(at.x), round(at.y), round(at.z)]
        row['on_foot'] = pc.get_controlled_pawn() == pawn
        seat[0] = None
        C.hooks.remove(hold)
        pc.set_view_target_with_blend(pawn, 0.0)
        C.save()
    run('quit')


C.start(scenario)
