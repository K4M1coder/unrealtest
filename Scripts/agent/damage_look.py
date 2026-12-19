"""G5: a car driven through a meadow and a forest flattens the plants and fells the trees it hits. Run:
sh Scripts/agent/damage_look.sh; pictures in Saved/Screenshots, counts in Saved/damage_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

# 'spawn': the landing site, where the cars are parked (they only exist near it).
BIOMES = os.environ.get('BIOMES', 'spawn').split(',')


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 20.0
    runs = []
    for name in BIOMES:
        if name != 'spawn':
            comp.teleport_to_direction(planet.find_biome(name).normal())
            yield 15.0
        if os.environ.get('DAYLIGHT'):
            for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
                sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-55.0, yaw=40.0), False)
        p = pawn.get_actor_location()
        cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
        if not cars:
            runs.append({'biome': name, 'car': False,
                         'vehicles': [v.get_class().get_name() for v in planet.get_vehicle_pawns() if v]})
            C.results['runs'] = runs
            C.save()
            continue
        car = min(cars, key=lambda v: (v.get_actor_location() - p).length())
        entered = comp.enter_vehicle(car)
        yield 2.0
        planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE']
        cam = min(planes, key=lambda v: (v.get_actor_location() - p).length()) if planes else None
        start = car.get_actor_location()
        up = (start - planet.get_actor_location()).normal()
        if os.environ.get('AIM_TREE'):
            # Face the nearest tree 12 to 40 m away, so the run ends against it.
            best = None
            for c in planet.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent):
                mesh = c.static_mesh.get_name() if c.static_mesh else ''
                if not any(k in mesh for k in ('Tree', 'Pine', 'Spruce', 'Birch', 'Beech', 'Oak', 'Fir')):
                    continue
                for i in c.get_instances_overlapping_sphere(start, 4000.0, True):
                    q = c.get_instance_transform(i, True).translation
                    d = (q - start).length()
                    if d > 1200.0 and (best is None or d < best[0]):
                        best = (d, q, mesh)
            if best:
                to = best[1] - start
                to = (to - up * to.dot(up)).normal()
                car.set_actor_rotation(unreal.MathLibrary.make_rot_from_xz(to, up), True)
                run_tree = {'mesh': best[2], 'distance_m': round(best[0] / 100.0, 1)}
                yield 1.0
        fwd = car.get_actor_forward_vector()
        fwd = (fwd - up * fwd.dot(up)).normal()
        # The same view before and after: above the first 25 m of the track, looking down along it.
        eye = start + fwd * 900.0 + up * 800.0
        rot = unreal.MathLibrary.find_look_at_rotation(eye, start + fwd * 2400.0)

        def picture():
            if not cam:
                return
            arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
            for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False),
                                ('enable_camera_rotation_lag', False), ('socket_offset', unreal.Vector(0, 0, 0)), ('target_offset', unreal.Vector(0, 0, 0))):
                arm.set_editor_property(prop, value)
            cam.set_actor_hidden_in_game(True)
            cam.set_actor_location_and_rotation(eye, rot, False, True)
            arm.set_world_rotation(rot, False, True)
            pc.set_view_target_with_blend(cam, 0.0)

        picture()
        yield 2.0
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
        yield 1.5
        pc.set_view_target_with_blend(car, 0.0)
        crushed0, felled0 = planet.get_crushed_count(), planet.get_felled_count()
        top = 0.0
        path = []
        trace = []
        drive = car.get_component_by_class(unreal.ChaosWheeledVehicleMovementComponent)
        for i in range(int(float(os.environ.get('DRIVE_S', '10')) * 4)):
            drive.set_handbrake_input(False)
            drive.set_throttle_input(1.0)
            drive.set_steering_input(float(os.environ.get('STEER', '0')))
            top = max(top, car.get_velocity().length())
            path.append(car.get_actor_location())
            if locals().get('best'):
                trace.append((round(car.get_velocity().length() * 0.036, 1), round((best[1] - car.get_actor_location()).length() / 100.0, 1)))
            yield 0.25
        drive.set_throttle_input(0.0)
        drive.set_brake_input(1.0)
        yield 2.5
        run = {'biome': name, 'car': True, 'entered': entered, 'aimed_tree': locals().get('run_tree'), 'top_speed_kmh': round(top * 0.036, 1),
               'distance_m': round((car.get_actor_location() - start).length() / 100.0, 1),
               'crushed': planet.get_crushed_count() - crushed0, 'felled': planet.get_felled_count() - felled0}
        picture()
        yield 2.0
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
        yield 1.5
        pc.set_view_target_with_blend(car, 0.0)
        # What lies on the track: instances near its first 20 m, standing or crushed, per mesh.
        # What lies on the track: instances within 1.2 m of points the car passed, standing or crushed.
        probes = []
        for k in (4, 8, 12):
            if k >= len(path):
                continue
            standing = crushed = 0
            for c in planet.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent):
                for i in c.get_instances_overlapping_sphere(path[k], 120.0, True):
                    s = c.get_instance_transform(i, True).scale3d
                    if s.z < 0.5 * max(s.x, s.y):
                        crushed += 1
                    else:
                        standing += 1
            probes.append({'at_m': round((path[k] - start).length() / 100.0, 1), 'standing': standing, 'crushed': crushed})
        run['track'] = probes
        run['speed_kmh_and_tree_m'] = trace
        comp.exit_vehicle()
        yield 2.0
        runs.append(run)
        C.results['runs'] = runs
        C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
