"""D15: every vehicle against the trees (docs/specs/contact-vegetation.md). Run: python Scripts/agent/survey.py wood
Results in Saved/wood_<r>.json, one picture after each contact. WOOD_ONLY=plane_skim,car keeps some runs."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

ONLY = [v for v in os.environ.get('WOOD_ONLY', '').split(',') if v]
# name, kind of craft ('' : Chaos car), speed m/s, which tree, height of the hull over its foot as a share of the tree, seconds
RUNS = [('plane_skim', 'PLANE', 35, 'big', 0.75, 1.5), ('plane_wood', 'PLANE', 55, 'mean', 0.45, 3.0), ('car_small', 'CAR', 17, 'small', 0.0, 0.8),
        ('car_big', 'CAR', 17, 'big', 0.0, 3.0), ('motorbike', 'MOTORBIKE', 16, 'mean', 0.0, 3.0), ('bicycle', 'BICYCLE', 8, 'mean', 0.0, 3.0),
        ('helicopter', 'HELICOPTER', 30, 'mean', 0.6, 3.0), ('hybrid', 'HYBRID', 30, 'mean', 0.5, 3.0), ('boat', 'BOAT', 14, 'mean', 0.0, 2.0),
        ('plane_dive', 'PLANE', 90, 'mean', 5.0, 3.0), ('chaos', '', 17, 'big', 0.0, 3.0)]


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 15.0
    crafts = {v.get_editor_property('kind').name: v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft)}
    cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
    comp.teleport_to_direction(planet.find_biome(os.environ.get('WOOD_BIOME', 'Forest')).normal())
    yield 15.0
    centre = planet.get_actor_location

    def trees(near, within):
        return sorted((((t.translation - near).length(), t.scale3d.x, 'tree', t.translation) for t in planet.get_trees_near(near, within)), key=lambda v: v[0])

    home = planet.find_biome(os.environ.get('WOOD_BIOME', 'Forest')).normal()
    wood = trees(pawn.get_actor_location(), 9000.0)
    eye_craft = crafts['SUBMARINE']

    def film(at, way):
        """From the side, through the camera of the submarine, which nobody uses here."""
        up = (at - centre()).normal()
        eye = at + up.cross(way) * 900.0 - way * 700.0 + up * 450.0
        look = unreal.MathLibrary.find_look_at_rotation(eye, at + up * 150.0)
        arm = eye_craft.get_components_by_class(unreal.SpringArmComponent)[0]
        for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('socket_offset', unreal.Vector(0, 0, 0)), ('target_offset', unreal.Vector(0, 0, 0))):
            arm.set_editor_property(prop, value)
        eye_craft.set_actor_hidden_in_game(True)
        eye_craft.set_actor_enable_collision(False)
        eye_craft.set_actor_location_and_rotation(eye, look, False, True)
        arm.set_world_rotation(look, False, True)
        pc.set_view_target_with_blend(eye_craft, 0.0)

    C.results['wood'] = {'count': len(wood), 'heights_m': sorted(round(v[1], 1) for v in wood)[::max(1, len(wood) // 12)]}
    C.results['runs'] = runs = []
    C.save()
    for name, kind, speed, which, share, seconds in RUNS:
        if ONLY and name not in ONLY:
            continue
        if not kind:
            planet.move_cars(home)   # they exist near the player only
            yield 4.0
            cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
        craft = crafts.get(kind) if kind else (cars[0] if cars else None)
        if not craft:
            runs.append({'name': name, 'missing': True})
            continue
        # Brought here first: the world turns under whoever gets into something far away, and places read before are stale.
        p = pawn.get_actor_location()
        craft.set_actor_location_and_rotation(p + (p - centre()).normal() * 6000.0, unreal.Rotator(0, 0, 0), False, True)
        entered = comp.enter_vehicle(craft)
        yield 1.0
        wrecked_before = craft.is_wrecked() if kind else False
        near = [v for v in trees(pawn.get_actor_location(), float(os.environ.get('WOOD_WITHIN', '7000'))) if v[0] > 1500.0]
        order = sorted(near, key=lambda v: v[1])
        tree = {'small': order[0], 'big': order[-1], 'mean': order[len(order) // 2]}[which]
        up = (tree[3] - centre()).normal()
        others = [v[3] for v in near]

        def free(yaw):
            way = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0, 0, yaw))
            side = up.cross(way)
            if share == 0.0:
                a, b = tree[3] - way * 1100.0 + up * 130.0, tree[3] - way * 200.0 + up * 130.0
                if unreal.SystemLibrary.sphere_trace_single(w, a, b, 90.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True):
                    return -1.0   # a stump or a rock in the way
            return min([400.0] + [abs((p - tree[3]).dot(side)) for p in others
                                  if (p - tree[3]).length() > 50.0 and -2200.0 < (p - tree[3]).dot(way) < 0.0])
        yaw = max(range(0, 360, 10), key=free)
        way = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0, 0, yaw))
        way = (way - up * way.dot(up)).normal()
        back = 550.0 if kind == 'BOAT' else 1100.0 if share == 0.0 else 2500.0
        spot = tree[3] - way * back
        if share == 0.0:
            spot = spot + up * (planet.ground_at(spot) - planet.altitude_at(spot) + 25.0)
        else:
            spot = spot + up * (tree[1] * 100.0 * share)
        rot = unreal.MathLibrary.make_rot_from_xz(way, up)
        if name == 'plane_dive':
            rot = unreal.MathLibrary.make_rot_from_x(way - up * 1.5)
        felled, wrecks = planet.get_felled_count(), planet.get_wreck_count()
        if kind:
            craft.launch(spot, rot, speed * 100.0, share > 0.0)
        else:
            craft.set_actor_location_and_rotation(spot, rot, False, True)
            craft.get_component_by_class(unreal.SkeletalMeshComponent).set_physics_linear_velocity(way * (speed * 100.0))
        unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), False, False, False, False, False)
        if os.environ.get('FILM'):
            # From the side, 30 images per second of game time.
            film(tree[3], way)
            unreal.SystemLibrary.execute_console_command(w, 't.OverrideFPS 30')
            unreal.SystemLibrary.execute_console_command(w, 'r.DumpingMovie %s' % os.environ['FILM'])
            seconds += 5.0
        log = []

        def record(dt):
            log.append([round(dt, 4), round(craft.get_velocity().length() / 100.0, 2), round(planet.get_strain(craft), 3), round(craft.get_actor_rotation().yaw, 1),
                        planet.get_felled_count() - felled, planet.get_wreck_count() - wrecks, planet.get_wood_ms()])
        C.hooks.append(record)
        yield seconds
        C.hooks.remove(record)
        unreal.PlanetInput.clear_simulation()
        run = {'name': name, 'entered': bool(entered) and not wrecked_before, 'height_m': round(tree[1], 1), 'clear_m': round(free(yaw) / 100.0, 1),
               'felled': planet.get_felled_count() - felled, 'wrecked': planet.get_wreck_count() - wrecks, 'state': str(comp.get_editor_property('action')),
               'speeds': [round(v[1], 1) for v in log[::6]], 'strain_max': max(v[2] for v in log), 'yaw_change': round(log[-1][3] - log[0][3], 1),
               'wood_ms': [round(sorted(v[6] for v in log)[int(len(log) * q)], 3) for q in (0.5, 0.95)],
               'worst_frame_ms': round(max(v[0] for v in log) * 1000.0)}
        runs.append(run)
        C.save()
        film(craft.get_actor_location(), way)
        yield 0.7
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
        yield 1.5
        if run['wrecked']:
            yield 4.0
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            yield 1.0
            run['body_above_ground_m'] = round((planet.altitude_at(pawn.get_actor_location()) - planet.ground_at(pawn.get_actor_location())) / 100.0, 2)
            run['state_after'] = str(comp.get_editor_property('action'))
            if kind:
                run['above_ground_m'] = round((planet.altitude_at(craft.get_actor_location()) - planet.ground_at(craft.get_actor_location())) / 100.0, 2)
            pc.set_view_target_with_blend(pawn, 0.0)
            if 'RAGDOLL' in run['state_after']:
                comp.toggle_ragdoll()
                yield 2.0
        else:
            pc.set_view_target_with_blend(craft, 0.0)
            comp.exit_vehicle()
            yield 1.5
        comp.teleport_to_direction(home)
        yield 8.0
        C.save()
    # How much ground the plane really takes, on open land.
    if not ONLY or 'takeoff' in ONLY:
        comp.teleport_to_direction(planet.find_biome('Desert').normal())
        yield 12.0
        plane = crafts['PLANE']
        p = pawn.get_actor_location()
        plane.set_actor_location_and_rotation(p + unreal.Vector(0, 0, 6000), unreal.Rotator(0, 0, 0), False, True)
        comp.enter_vehicle(plane)
        yield 1.0
        p = plane.get_actor_location()

        def room(yaw):
            plane.set_actor_rotation(unreal.Rotator(0, 0, yaw), True)
            s = planet.get_strip(plane)
            return 1.0e6 if s.x < 0 else s.x - s.y
        yaw = max(range(0, 360, 10), key=room)
        spot = p + unreal.Vector(0, 0, planet.ground_at(p) - planet.altitude_at(p) + 20.0)
        plane.launch(spot, unreal.Rotator(0, 0, yaw), 0.0, False)
        yield 1.5
        start = plane.get_actor_location()
        track = []

        def roll(dt):
            here = plane.get_actor_location()
            up = (planet.altitude_at(here) - planet.ground_at(here)) / 100.0
            along = (here - start).length() / 100.0
            unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), plane.get_velocity().length() > 1420.0 and plane.get_actor_rotation().pitch < 20.0, False, False, False, False)
            track.append((round(along, 1), round(up, 1), comp.get_strip_text()))
        C.hooks.append(roll)
        yield 9.0
        C.hooks.remove(roll)
        unreal.PlanetInput.clear_simulation()
        rest = track[0][1]
        C.results['takeoff'] = {'room_m': round(room(yaw), 1), 'off_ground_m': next((t[0] for t in track if t[1] > rest + 1.0), None),
                                'over_15m_m': next((t[0] for t in track if t[1] > rest + 15.0), None), 'texts': sorted({t[2] for t in track})[:6],
                                'wrecked': plane.is_wrecked()}
        C.save()
        comp.exit_vehicle()
        yield 2.0
    # What fell stays down once the cells have been made again.
    last = planet.get_last_felled_location()
    if planet.get_felled_count():
        where = unreal.MathLibrary.inverse_transform_location(planet.get_actor_transform(), last).normal()
        comp.teleport_to_direction(planet.find_biome('Desert').normal())
        yield 12.0
        comp.teleport_to_direction(where)
        yield 20.0
        last = planet.get_last_felled_location()
        C.results['again'] = {'nearest_m': round(trees(last, 30000.0)[0][0] / 100.0, 2), 'trees': len(trees(last, 9000.0))}
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
        yield 2.0
    C.results['complete'] = True
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
