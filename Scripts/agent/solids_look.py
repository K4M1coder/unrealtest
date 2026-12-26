"""T292: the water around what stands in it. Rocks of the shore that break the surface, then the hull of the boat, each seen from close by
and from the side, three pictures a second apart. Run: sh Scripts/agent/solids_look.sh; pictures in Saved/Screenshots, figures in Saved/solids_<r>.json."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.Weather 0')
    run('planet.SmoothView 0')
    kind_of = lambda v: v.get_editor_property('kind').name if isinstance(v, unreal.PlanetCraft) else ''
    cam = next(v for v in planet.get_vehicle_pawns() if v and kind_of(v) == 'PLANE')
    arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    for p, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                     ('socket_offset', V(0, 0, 0)), ('target_offset', V(0, 0, 0))):
        arm.set_editor_property(p, value)
    cam.set_actor_enable_collision(False)
    cam.set_actor_hidden_in_game(True)

    def look(at, eye):
        rot = unreal.MathLibrary.find_look_at_rotation(eye, at)
        cam.set_actor_location_and_rotation(eye, rot, False, True)
        arm.set_world_rotation(rot, False, True)

    rows = C.results['solids'] = []

    def film(name, find, ways):
        for i, (ahead, up) in enumerate(ways):
            for k in range(3):
                at = find()
                look(at, at + ahead + V(0, 0, up))
                pc.set_view_target_with_blend(cam, 0.0)
                yield 0.7
                run('HighResShot 1')
                yield 0.3
        rows.append(name)

    for site in (os.environ.get('SITES') or 'water:shore').split(','):
        comp.teleport_to_direction(planet.find_biome(site).normal())
        yield 14.0
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-45.0, yaw=40.0), False)
        here = pawn.get_actor_location()
        found = []
        for mesh in planet.get_components_by_class(unreal.InstancedStaticMeshComponent):
            asset = mesh.get_editor_property('static_mesh')
            if not asset or not any(k in asset.get_name() for k in ('Rock', 'Stone', 'Boulder', 'Log', 'Trunk')):
                continue
            size = asset.get_bounds().sphere_radius
            for i in range(min(mesh.get_instance_count(), 400)):
                t = mesh.get_instance_transform(i, True)
                p = t.translation
                far = (p - here).length()
                if far > 20000 or planet.water_level_at(p) < planet.ground_at(p) + 15:
                    continue
                top = planet.altitude_at(p) + size * t.scale3d.z * 0.5 - planet.water_level_at(p)
                if 10 < top and size * t.scale3d.x > 40:
                    found.append((far, asset.get_name(), planet.direction_at(p), round(size * t.scale3d.x)))
        found.sort(key=lambda f: f[0])
        rows.append({'site': site, 'rocks_in_water': len(found), 'first': [(round(f[0] / 100), f[1], f[3]) for f in found[:4]]})
        C.save()
        for far, name, d, size in found[:2]:
            find = lambda: planet.surface_point(d, 0)
            reach = max(260.0, size * 2.2)
            yield from film(name, find, [(V(reach, reach * 0.3, 0), reach * 0.55)])
        if os.environ.get('COST') and found:
            # A view full of shallow water: compare with the materials built with NO_SOLIDS=1.
            d, size = found[0][2], found[0][3]
            at = planet.surface_point(d, 0)
            look(at, at + V(size * 3.0, size * 1.2, size * 1.6))
            yield 6.0
            for _ in range(3):
                began = unreal.GameplayStatics.get_real_time_seconds(w)
                for _ in range(300): yield 0.0
                rows.append({'ms': round((unreal.GameplayStatics.get_real_time_seconds(w) - began) / 0.3, 2)})
            continue
        drift = pawn.get_component_by_class(unreal.PlanetDrift)
        if drift and found:
            # The spray is thrown when the water climbs: watched for a while, a picture at each burst.
            d, size = found[0][2], found[0][3]
            at = planet.surface_point(d, 0)
            look(at, at + V(size * 3.0, size, size * 1.1))
            before, taken = drift.get_breakers().y, 0
            for i in range(400):
                yield 0.05
                now = drift.get_breakers()
                if now.y > before and taken < 6:
                    yield 0.2
                    run('HighResShot 1')
                    yield 0.3
                    taken += 1
                    now = drift.get_breakers()
                before = now.y
            rows.append({'watched': now.x, 'frames_with_spray': now.y, 'bursts_seen': taken})
    boat = None if os.environ.get('NO_BOAT') else next((v for v in planet.get_vehicle_pawns() if v and kind_of(v) == 'BOAT'), None)
    if boat:
        comp.teleport_to_direction(planet.direction_at(boat.get_actor_location()))
        yield 8.0
        side = boat.get_actor_right_vector()
        yield from film('BOAT', boat.get_actor_location, [(side * 480.0 + boat.get_actor_forward_vector() * 260.0, 230.0), (side * 330.0, 60.0)])
    C.save()
    run('quit')


C.start(scenario)
