"""The wake of the boat and of the submarine (D2, G2): straight on, in a turn, then as it dies after the hull has stopped; from the
seat of the player and from above. Run: sh Scripts/agent/wake_look.sh [KIND=BOAT] [FILM=12: that many more in the turn] -> Saved/wake_10000000.json, pictures in Saved/Screenshots."""
import math, os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V2, V3 = unreal.Vector2D, unreal.Vector


def scenario():
    yield 15.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run('planet.Weather 0')
    run('planet.SmoothView 0')
    home = planet.find_biome('water:warmsea').normal()
    e1 = home.cross(V3(0, 0, 1)).normal(); e2 = home.cross(e1)
    sea = home
    for ring in range(0, 60):
        found = False
        for a in range(max(1, ring * 4)):
            t = 2 * math.pi * a / max(1, ring * 4)
            at = (home + e1 * (ring * 0.006 * math.cos(t)) + e2 * (ring * 0.006 * math.sin(t))).normal()
            if all(planet.get_height_at((at + e1 * (r * math.cos(b)) + e2 * (r * math.sin(b))).normal()) < -2500.0 for r in (0.0, 0.004, 0.008) for b in (0, 1.5, 3.1, 4.6)):
                sea, found = at, True
                break
        if found:
            break
    comp.teleport_to_direction(sea)
    yield 14.0
    crafts = {v.get_editor_property('kind').name: v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft)}
    cam = crafts['PLANE']
    arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False),
                        ('enable_camera_rotation_lag', False), ('socket_offset', V3(0, 0, 0)), ('target_offset', V3(0, 0, 0))):
        arm.set_editor_property(prop, value)
    cam.set_actor_hidden_in_game(True)
    for kind in os.environ.get('KIND', 'BOAT').split(','):
        craft = crafts[kind]
        at = pawn.get_actor_location()
        side = pawn.get_actor_right_vector()
        craft.set_actor_location(at + V3(side.x, side.y, 0.0).normal() * 500.0, False, True)
        craft.park()
        yield 2.0
        comp.enter_vehicle(craft)
        yield 4.0
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-42.0, yaw=craft.get_actor_rotation().yaw + 50.0), False)
        rows = C.results.setdefault(kind, [])

        def shoot(label, back, aside, high, ahead):
            """From the seat of the player when `back` is None, else that far behind, aside and above, looking that far behind."""
            if back is None:
                pc.set_view_target_with_blend(craft, 0.0)
            else:
                f = craft.get_actor_forward_vector(); f = V3(f.x, f.y, 0).normal()
                r = V3(-f.y, f.x, 0)
                p = craft.get_actor_location()
                eye = p - f * back + r * aside + V3(0, 0, high)
                rot = unreal.MathLibrary.find_look_at_rotation(eye, p - f * ahead)
                cam.set_actor_location_and_rotation(eye, rot, False, True)
                arm.set_world_rotation(rot, False, True)
                pc.set_view_target_with_blend(cam, 0.0)
            yield 0.25
            rows.append([label, round(craft.get_velocity().length())])
            run('HighResShot 1')
            yield 0.1

        views = (('seat', None, 0, 0, 0), ('side', 1500.0, -700.0, 380.0, 500.0), ('above', 3500.0, 1500.0, 2600.0, 2200.0))
        unreal.PlanetInput.simulate(V2(1, 0), False, False, False, False, False)
        yield 3.0
        yield from shoot('slow', *views[1][1:])
        yield 11.0
        for name, *v in views:
            yield from shoot('fast ' + name, *v)
        unreal.PlanetInput.simulate(V2(1, 0.7), False, False, False, False, False)
        yield 5.0
        for name, *v in (views[0], views[2]):
            yield from shoot('turn ' + name, *v)
        for i in range(int(os.environ.get('FILM', '0'))):
            yield from shoot('turn %d' % i, *views[2][1:])
        unreal.PlanetInput.simulate(V2(0, 0), False, False, False, False, False)
        yield 6.0
        yield from shoot('stopping', *views[2][1:])
        pc.set_view_target_with_blend(craft, 0.0)
        # The same view without a wake, then with: what it costs (median frame, ms).
        frames = []
        C.hooks.append(frames.append)
        median = lambda: round(1000.0 * statistics.median(frames), 2)
        yield 12.0
        frames.clear(); yield 5.0
        rows.append(['ms without', median()])
        unreal.PlanetInput.simulate(V2(1, 0), False, False, False, False, False)
        yield 9.0
        frames.clear(); yield 5.0
        rows.append(['ms with', median()])
        C.hooks.remove(frames.append) if frames.append in C.hooks else C.hooks.clear()
        unreal.PlanetInput.simulate(V2(0, 0), False, False, False, False, False)
        yield 6.0
        comp.exit_vehicle()
        yield 4.0
    C.save()
    run('quit')


C.start(scenario)
