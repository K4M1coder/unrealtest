"""T240: a car against a stump, a lying trunk, then the same big tree until it falls (docs/specs/contact-vegetation.md).
Run: sh Scripts/agent/deadwood_look.sh -> Saved/deadwood_10000000.json, a picture before and after each in Saved/Screenshots."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 12.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    centre = planet.get_actor_location
    car = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'CAR')
    home = planet.find_biome('Forest').normal()
    comp.teleport_to_direction(home); yield 15.0
    p = pawn.get_actor_location()
    car.set_actor_location_and_rotation(p + (p - centre()).normal() * 3000.0, unreal.Rotator(), False, True)
    C.results['entered'] = bool(comp.enter_vehicle(car)); yield 2.0
    eye = unreal.PlanetInput.spawn_test_wall(w, p, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)

    def dead(key):
        """Dead wood of this name around, nearest first."""
        found, here = [], car.get_actor_location()
        for c in planet.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent):
            mesh = c.static_mesh.get_name() if c.static_mesh else ''
            if key not in mesh:
                continue
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True)
                if t.scale3d.z > 0.01:
                    found.append(((t.translation - here).length(), t.translation, mesh))
        return sorted(found, key=lambda v: v[0])

    def way_to(at):
        """The clearest way in, and how far it is clear, cm."""
        up = (at - centre()).normal()
        def clear(yaw):
            way = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0, 0, yaw))
            a, b = at - way * 1300.0 + up * 150.0, at - way * 330.0 + up * 150.0
            hit = unreal.SystemLibrary.sphere_trace_single(w, a, b, 100.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
            trees = [((t.translation - at).dot(way), abs((t.translation - at).dot(up.cross(way)))) for t in planet.get_trees_near(at, 1500.0)]
            slope = abs(planet.ground_at(a) - planet.ground_at(at))
            return (0 if hit or any(-1400.0 < x < 900.0 and abs(x) > 100.0 and y < 200.0 for x, y in trees) else 1000.0) - slope
        yaw = max(range(0, 360, 10), key=clear)
        return unreal.MathLibrary.get_forward_vector(unreal.Rotator(0, 0, yaw)), up, clear(yaw)

    def picture(at, way, up):
        spot = at + up.cross(way) * 420.0 + way * 380.0 + up * 260.0
        eye.set_actor_location_and_rotation(spot, unreal.MathLibrary.find_look_at_rotation(spot, at + up * 60.0), False, True)
        pc.set_view_target_with_blend(eye, 0.0)

    def drive(at, way, up, speed):
        spot = at - way * 1100.0
        spot = spot + up * (planet.ground_at(spot) - planet.altitude_at(spot) + 25.0)
        car.launch(spot, unreal.MathLibrary.make_rot_from_xz(way, up), speed * 100.0, False)

    shot = lambda: unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    C.results['runs'] = runs = []
    for key in [k for k in os.environ.get('DEAD', 'DebrisStump,DebrisFallenTree,DebrisTrunk').split(',') if k]:
        best = None
        for d, at, mesh in dead(key)[:12]:
            way, up, clear = way_to(at)
            if best is None or clear > best[0]:
                best = (clear, at, way, up, mesh)
        if not best:
            runs.append({'aim': key, 'found': False}); C.save(); continue
        clear, at, way, up, mesh = best
        broken, wrecks = planet.get_broken_count(), planet.get_wreck_count()
        picture(at, way, up); yield 2.0
        shot(); yield 1.0
        drive(at, way, up, 17.0)
        speeds = []
        for i in range(9):
            yield 0.08
            speeds.append(round(car.get_velocity().length() / 100.0, 1))
        shot(); yield 0.1
        q = car.get_actor_location()
        car.launch(q + up * (planet.ground_at(q) - planet.altitude_at(q) + 25.0), car.get_actor_rotation(), 0.0, False)   # before the trees behind
        yield 2.0
        shot(); yield 1.0
        runs.append({'aim': mesh, 'clear': round(clear), 'broken': planet.get_broken_count() - broken, 'wrecked': planet.get_wreck_count() - wrecks, 'speeds': speeds,
                     'still_there': any((q - at).length() < 30.0 for _, q, _ in dead(key))})
        C.save()
        pc.set_view_target_with_blend(car, 0.0)
        yield 1.0
        if car.is_wrecked():
            break
    # The same tree, again and again, under the speed that wrecks the car.
    here = car.get_actor_location()
    if not car.is_wrecked():
        big = sorted((t for t in planet.get_trees_near(here, 6000.0) if 14.0 < t.scale3d.x < 24.0), key=lambda t: -way_to(t.translation)[2])[:1]
        for t in big:
            # The world turns under the driver: the tree is followed in the space of the planet.
            kept = unreal.MathLibrary.inverse_transform_location(planet.get_actor_transform(), t.translation)
            tree = lambda: unreal.MathLibrary.transform_location(planet.get_actor_transform(), kept)
            way, up, clear = way_to(tree())
            felled, blows, track = planet.get_felled_count(), 0, []
            while blows < 12 and planet.get_felled_count() == felled and not car.is_wrecked():
                way, up, clear = way_to(tree())
                picture(tree(), way, up)
                drive(tree(), way, up, 10.0); blows += 1
                for _ in range(10):
                    yield 0.2
                    track.append((blows, round(car.get_velocity().length() / 100.0, 1), round((car.get_actor_location() - tree()).length() / 100.0, 1)))
            yield 3.0
            shot(); yield 1.0
            runs.append({'aim': 'tree', 'height_m': round(t.scale3d.x, 1), 'clear': round(clear), 'blows': blows, 'track': track, 'felled': planet.get_felled_count() - felled, 'wrecked': car.is_wrecked()})
            C.save()
    C.results['complete'] = True
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
