"""G5: a car driven through a meadow and a forest flattens the plants and fells the trees it hits. Run:
sh Scripts/agent/damage_look.sh; pictures in Saved/Screenshots, counts in Saved/damage_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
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
        run_tree = best = None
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
        aim = os.environ.get('AIM') or ('tree' if os.environ.get('AIM_TREE') else '')
        if aim:
            # Use world pivots for rocks, as in InstancesNear. The HISM tree can still be rebuilding.
            fixture = os.environ.get('IMPACT_FIXTURE') == '1' and aim in ('rock', 'cliff')
            keys = {'rock': ('Rock',), 'cliff': ('SM_BF_RockLarge_A',) if fixture else ('S_Cliff_Slab_01_Desert',)}.get(
                aim, ('Tree', 'Pine', 'Spruce', 'Birch', 'Beech', 'Oak', 'Fir'))
            candidates = []
            for c in planet.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent):
                mesh = c.static_mesh.get_name() if c.static_mesh else ''
                if not any(k in mesh for k in keys):
                    continue
                radius = c.static_mesh.get_bounds().sphere_radius
                indices = (range(c.get_instance_count()) if aim in ('rock', 'cliff')
                           else c.get_instances_overlapping_sphere(start, 4000.0, True))
                for i in indices:
                    t = c.get_instance_transform(i, True)
                    across = 2.0 * radius * max(t.scale3d.x, t.scale3d.y, t.scale3d.z)
                    d = (t.translation - start).length()
                    if aim in ('rock', 'cliff'):
                        candidates.append((round(d / 100, 2), mesh, round(across / 100, 2)))
                        if d > 8000:
                            continue
                    if aim == 'rock' and not fixture and not (80.0 < across < 400.0):
                        continue
                    if aim == 'cliff' and not fixture and not (400.0 < across < 1200.0):
                        continue
                    q = t.translation
                    if fixture and mesh != 'SM_BF_RockLarge_A':
                        continue
                    if d > 1200.0 and (best is None or d < best[0]):
                        best = (d, q, mesh, round(across / 100.0, 1), c, i, t)
            C.results['nearest'] = sorted(candidates)[:15]
            C.save()
            if best:
                if fixture:
                    # Isolated game only. Reuse an existing rock cell, no map or source asset is saved.
                    target, idx, pose = best[4:]
                    if aim == 'cliff':
                        target.set_static_mesh(unreal.load_asset('/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Slab_01/S_Cliff_Slab_01_Desert'))
                    diameter = 600.0 if aim == 'cliff' else 350.0
                    scale = diameter / (2 * target.static_mesh.get_bounds().sphere_radius)
                    spot = start + car.get_actor_forward_vector() * 4000
                    pose.translation = spot + up * (planet.ground_at(spot) - planet.altitude_at(spot))
                    pose.scale3d = unreal.Vector(scale, scale, scale)
                    if not target.update_instance_transform(idx, pose, True, True, True):
                        raise RuntimeError('Could not place impact fixture')
                    best = ((pose.translation - start).length(), pose.translation, target.static_mesh.get_name(), diameter / 100)
                to = best[1] - start
                to = (to - up * to.dot(up)).normal()
                car.set_actor_rotation(unreal.MathLibrary.make_rot_from_xz(to, up), True)
                run_tree = {'mesh': best[2], 'distance_m': round(best[0] / 100.0, 1), 'across_m': best[3]}
                run_tree['staged'] = fixture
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
               'crushed': planet.get_crushed_count() - crushed0, 'felled': planet.get_felled_count() - felled0,
               'wrecked': planet.get_wreck_count(), 'broken': planet.get_broken_count()}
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
        if aim in ('rock', 'cliff') and planet.get_broken_count() > 0 and cam:
            # The pieces, from 8 m back and 4 m up.
            spot = planet.get_last_break_location()
            pieces = []
            for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
                root = a.get_editor_property('root_component')
                if root and isinstance(root, unreal.SphereComponent) and root.get_name() == 'Body':
                    q = a.get_actor_location()
                    pieces.append({'from_break_m': round((q - spot).length() / 100.0, 1),
                                   'above_ground_m': round((planet.altitude_at(q) - planet.ground_at(q)) / 100.0, 1),
                                   'simulating': root.is_simulating_physics()})
            run['pieces'] = pieces
            run['collections'] = []
            for actor in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.GeometryCollectionActor):
                gc = actor.get_component_by_class(unreal.GeometryCollectionComponent)
                poses = gc.get_current_transforms()
                frame = gc.get_world_transform()
                points = [unreal.MathLibrary.transform_location(frame, pose.translation) for pose in poses]
                rest = [unreal.MathLibrary.transform_location(frame, pose.translation)
                        for pose in gc.get_initial_local_rest_transforms()]
                if len(rest) != len(points):
                    raise ValueError('Rest and simulated transform counts differ')
                # Pair distances are invariant under translation and rigid rotation.
                changes = [abs((points[i] - points[j]).length() - (rest[i] - rest[j]).length())
                           for i in range(len(points)) for j in range(i)]
                run['collections'].append(dict(asset=gc.get_editor_property('rest_collection').get_name(),
                                               pair_changes_over_25cm=sum(d > 25 for d in changes),
                                               max_pair_change_cm=round(max(changes, default=0), 2),
                                               transforms=len(poses), simulating=gc.is_simulating_physics(),
                                               scale=[frame.scale3d.x, frame.scale3d.y, frame.scale3d.z],
                                               heights_m=[round((planet.altitude_at(p) - planet.ground_at(p)) / 100, 2)
                                                          for p in points],
                                               offsets_m=[[round(x / 100, 2) for x in (d.x, d.y, d.z)]
                                                          for d in (p - frame.translation for p in points)],
                                               world_spread_cm=round(max(((p - q).length()
                                                                          for p in points for q in points), default=0), 2)))
            C.results['runs'] = runs + [run]
            C.save()
            up2 = (spot - planet.get_actor_location()).normal()
            side = (car.get_actor_location() - spot)
            side = (side - up2 * side.dot(up2)).normal()
            eye2 = spot - side * 800.0 + up2 * 400.0
            rot2 = unreal.MathLibrary.find_look_at_rotation(eye2, spot)
            cam.set_actor_hidden_in_game(True)
            cam.set_actor_location_and_rotation(eye2, rot2, False, True)
            cam.get_components_by_class(unreal.SpringArmComponent)[0].set_world_rotation(rot2, False, True)
            pc.set_view_target_with_blend(cam, 0.0)
            yield 1.5
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            yield 1.5
            pc.set_view_target_with_blend(car, 0.0)
        run['speed_kmh_and_tree_m'] = trace
        comp.exit_vehicle()
        yield 2.0
        runs.append(run)
        C.results['runs'] = runs
        C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
