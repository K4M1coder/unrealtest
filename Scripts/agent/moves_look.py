"""Every move on foot, filmed from the side on the planet of 100 km (C2 to C7): gaits, jump, slide, slide hop, low wall, ledge,
climb, wall bounce. A picture each 0.12 s of the steps worth it, and speed, height, action,
heading of the capsule and of the hips at each.
Run: sh Scripts/agent/moves_look.sh   -> Saved/moves_10000000.json, pictures in Saved/Screenshots."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V3, V2 = unreal.Vector, unreal.Vector2D
ONLY = os.environ.get('ONLY', 'gaits,slide,vault,mantle,climb,bounce').split(',')


def moved(pawn, at):
    d = at - pawn.get_actor_location()
    return (d.x ** 2 + d.y ** 2) ** 0.5


def scenario():
    yield 15.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    move = pawn.get_component_by_class(unreal.CharacterMovementComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run('planet.Weather 0')
    comp.teleport_to_direction(planet.find_biome(os.environ.get('BIOME', 'Desert')).normal())
    yield 15.0
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=200.0), False)
    subsystem = next(s for s in unreal.ObjectIterator(unreal.EnhancedInputLocalPlayerSubsystem) if not s.get_name().startswith('Default__'))
    keys = {n: unreal.load_asset('/Game/Input/IA_%s' % n) for n in ('Move', 'Sprint', 'Crouch', 'Jump')}
    held = {}
    cam = next(v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft))
    arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                        ('socket_offset', V3(0, 0, 0)), ('target_offset', V3(0, 0, 0))):
        arm.set_editor_property(prop, value)
    cam.set_actor_hidden_in_game(True)
    pc.set_view_target_with_blend(cam, 0.0)
    side = [V3(1, 0, 0)]
    push = [None]

    def each(dt):
        for name, value in held.items():
            subsystem.inject_input_vector_for_action(keys[name], V3(*value), [], [])
        if push[0]:
            pawn.add_movement_input(push[0], 1.0)
        p = pawn.get_actor_location()
        eye = p + side[0] * 420.0 + V3(0, 0, 70.0)
        rot = unreal.MathLibrary.find_look_at_rotation(eye, p)
        cam.set_actor_location_and_rotation(eye, rot, False, True)
        arm.set_world_rotation(rot, False, True)

    C.hooks.append(each)
    rows = C.results['rows'] = []
    base = [0.0]

    def hips():
        a, b = (pawn.mesh.get_socket_location('thigh_' + s) for s in 'lr')
        return unreal.MathLibrary.normalize_axis(math.degrees(math.atan2(b.y - a.y, b.x - a.x)) - 90.0)

    def note(label):
        vel = pawn.get_velocity()
        rows.append([label, round((vel.x ** 2 + vel.y ** 2) ** 0.5), round(vel.z), round(planet.altitude_at(pawn.get_actor_location()) - base[0]),
                     comp.get_editor_property('action').name, str(move.movement_mode).split('.')[-1].split(':')[0],
                     round(pawn.get_actor_rotation().yaw), round(hips()), int(move.get_editor_property('use_controller_desired_rotation'))])

    def film(label, seconds, every=0.12):
        spent = 0.0
        while spent < seconds:
            note(label); run('HighResShot 1')
            yield every
            spent += every

    def ready():
        held.clear(); push[0] = None
        unreal.PlanetInput.clear_simulation()
        yield 1.5
        for _ in range(4):   # dropped on a slope by the teleport: up again
            if comp.get_editor_property('action').name != 'RAGDOLL':
                break
            comp.toggle_ragdoll(); yield 3.0
        yaw = pawn.get_actor_rotation().yaw
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw))
        side[0] = pawn.get_actor_right_vector()
        base[0] = planet.altitude_at(pawn.get_actor_location())
        yield 0.5

    def wall(gap, size):
        """Its near face `gap` cm ahead; size in metres: width, thickness, height."""
        ahead = pawn.get_actor_forward_vector()
        yaw = pawn.get_actor_rotation().yaw
        at = pawn.get_actor_location() + ahead * (gap + size[1] * 50.0) + V3(0, 0, size[2] * 50.0 - 90.0)
        made = unreal.PlanetInput.spawn_test_wall(w, at, unreal.Rotator(roll=0, pitch=0, yaw=yaw - 90), V3(*size))
        planet.add_rider(made)
        return made, ahead

    yield from ready()
    if 'gaits' in ONLY:
        held['Move'] = (0.0, 1.0, 0.0); yield 1.0
        yield from film('run', 0.7)
        held['Sprint'] = (1.0, 0.0, 0.0); yield 1.2
        yield from film('sprint', 0.7)
        held['Jump'] = (1.0, 0.0, 0.0); yield 0.1; del held['Jump']
        yield from film('sprint_jump', 0.96)
        held.pop('Sprint'); yield 1.0
        held['Crouch'] = (1.0, 0.0, 0.0); yield 0.1; del held['Crouch']
        yield 1.0
        yield from film('crouch', 0.7)
        held['Crouch'] = (1.0, 0.0, 0.0); yield 0.1; del held['Crouch']
        yield from ready()
    if 'slide' in ONLY:
        held['Move'] = (0.0, 1.0, 0.0); held['Sprint'] = (1.0, 0.0, 0.0); yield 2.0
        unreal.PlanetInput.simulate(V2(1, 0), False, True, True, False, False)
        yield from film('slide', 0.84)
        unreal.PlanetInput.simulate(V2(1, 0), True, False, True, False, False)
        yield from film('slide_hop', 0.84)
        yield from ready()
    for label, size, gap, wait in (('vault', (3, 0.3, 1.0), 260.0, 0.42), ('mantle', (3, 2.0, 2.0), 260.0, 0.42), ('sprint_wall', (3, 0.3, 1.0), 1100.0, 1.55),
                                   ('sprint_block', (3, 6.0, 1.1), 1100.0, 1.55)):
        if label not in ONLY:
            continue
        made, _ = wall(gap, size); yield 0.5
        held['Move'] = (0.0, 1.0, 0.0)
        if gap > 500.0:
            held['Sprint'] = (1.0, 0.0, 0.0)
        yield wait
        held['Jump'] = (1.0, 0.0, 0.0)
        unreal.PlanetInput.simulate(V2(1, 0), True, False, False, False, False)
        yield 0.05; del held['Jump']
        yield from film(label, 1.44)
        yield from ready()
        made.destroy_actor(); yield 1.0
        yield from ready()
    if 'rock' in ONLY:
        # Real stones of the world: the nearest ones of a size to be mounted.
        here = pawn.get_actor_location()
        found = []
        for part in planet.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent):
            mesh = part.get_editor_property('static_mesh')
            if not mesh or not any(k in mesh.get_name() for k in ('Rock', 'Boulder', 'Stone', 'Cliff')):
                continue
            box = mesh.get_bounding_box()
            for i in range(part.get_instance_count()):
                t = part.get_instance_transform(i, True)
                tall = (box.max.z - box.min.z) * t.scale3d.z
                if 70.0 < tall < 330.0:
                    found.append(((t.translation - here).length(), tall, mesh.get_name(), t.translation))
        found.sort(key=lambda f: f[0])
        C.results['rocks'] = [[round(f[0] / 100), round(f[1]), f[2]] for f in found[:12]]
        for n, (_, tall, name, at) in enumerate(found[:int(os.environ.get('ROCKS', '4'))]):
            way = (at - pawn.get_actor_location()); way.z = 0.0; way = way.normal()
            foot = at - way * 520.0
            pawn.set_actor_location(V3(foot.x, foot.y, foot.z + 260.0), False, True)
            yield 2.0
            yield from ready()
            way = at - pawn.get_actor_location(); way.z = 0.0
            yaw = unreal.MathLibrary.conv_vector_to_rotator(way).yaw
            pc.set_control_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw))
            pawn.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw), False)
            side[0] = unreal.MathLibrary.get_right_vector(unreal.Rotator(roll=0, pitch=0, yaw=yaw))
            base[0] = planet.altitude_at(pawn.get_actor_location())
            yield 0.6
            held['Move'] = (0.0, 1.0, 0.0)
            # Run until something is met, then press jump, as a player would.
            for _ in range(150):
                yield 0.0
                if pawn.get_velocity().length() > 250.0 and moved(pawn, at) < 330.0:
                    break
            held['Jump'] = (1.0, 0.0, 0.0)
            unreal.PlanetInput.simulate(V2(1, 0), True, False, False, False, False)
            yield 0.05; del held['Jump']
            yield from film('rock%d_%s_%d' % (n, name, tall), 2.16, 0.18)
            yield from ready()
    if 'climb' in ONLY:
        made, ahead = wall(60.0, (4, 1.5, 7)); yield 0.5
        pawn.jump()
        unreal.PlanetInput.simulate(V2(1, 0), True, False, False, False, False)
        push[0] = ahead; yield 0.5; push[0] = None
        yield from film('climb', 6.0, float(os.environ.get('EVERY', '0.4')))
        yield from ready()
        made.destroy_actor(); yield 1.5
        yield from ready()
    if 'cliff' in ONLY:
        # The same climb on an uneven slab of the world's own cliffs, 7 m high.
        made, ahead = wall(300.0, (1, 1, 7)); yield 0.2
        part = made.get_component_by_class(unreal.StaticMeshComponent)
        slab = unreal.load_asset(os.environ.get('SLAB', '/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Slab_02/S_Cliff_Slab_02'))
        box = slab.get_bounding_box()
        size = 700.0 / (box.max.z - box.min.z)
        part.set_static_mesh(slab)
        made.set_actor_scale3d(V3(size, size, size))
        middle, half = made.get_actor_bounds(False)
        foot = pawn.get_actor_location() + ahead * (80.0 + abs(half.x * ahead.x) + abs(half.y * ahead.y)) + V3(0, 0, half.z - 120.0)
        made.add_actor_world_offset(foot - middle, False, True)
        C.results['slab_m'] = [round(half.x / 50, 1), round(half.y / 50, 1), round(half.z / 50, 1)]
        yield 0.5
        pawn.jump()
        unreal.PlanetInput.simulate(V2(1, 0), True, False, False, False, False)
        push[0] = ahead
        for _ in range(240):
            yield 0.0
            if comp.get_editor_property('action').name == 'CLIMB':
                break
        push[0] = None
        yield from film('cliff', 6.0, float(os.environ.get('EVERY', '0.4')))
        yield from ready()
        made.destroy_actor(); yield 1.5
        yield from ready()
    if 'bounce' in ONLY:
        made, ahead = wall(200.0, (4, 1.0, 7)); yield 0.5
        start = pawn.get_actor_location()
        move.set_movement_mode(unreal.MovementMode.MOVE_FALLING)
        move.set_editor_property('velocity', ahead * 650.0 + V3(0, 0, 300.0))
        for _ in range(60):
            yield 0.0
            if (pawn.get_actor_location() - start).dot(ahead) > 120.0:
                break
        unreal.PlanetInput.simulate(V2(1, 0), True, False, False, False, False)
        yield from film('bounce', 2.1)
        yield from ready()
        made.destroy_actor()
    C.save()
    yield 1.0
    run('quit')


C.start(scenario)
