"""G27: how groups live. In each biome the largest groups near the player, told to feed, rest, walk on and run, seen from a little above;
figures of what the groups do by themselves and of what they cost. BIOMES=Savanna,Snow; SPECIES=Bison keeps some; VIEWS=2 groups a biome.
Run: sh Scripts/agent/herd_look.sh; pictures in Saved/Screenshots, figures in Saved/herd_<r>.json."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V3 = unreal.Vector
BIOMES = os.environ.get('BIOMES') or 'Savanna,Grassland,Snow,Beach'
DOINGS = [('feed', 0, 6.0, 1), ('rest', 1, 14.0, 1), ('travel', 2, 14.0, 2), ('flee', 4, 2.0, 3)]


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    fauna = planet.get_editor_property('fauna')
    shot = lambda: unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    yield 20.0
    rows = C.results['rows'] = []
    only = [s for s in (os.environ.get('SPECIES') or '').split(',') if s]

    def groups():
        out = []
        for g in fauna.get_groups().split(';'):
            if g:
                name, many, doing, far = g.split(':')
                out.append((name, int(many), doing, float(far)))
        return out

    for biome in BIOMES.split(','):
        d = planet.find_biome(biome)
        if d.length() < 0.5:
            rows.append({'biome': biome, 'found': False})
            continue
        comp.teleport_to_direction(d.normal())
        yield 14.0
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-45.0, yaw=40.0), False)
        costs = []
        for _ in range(30):
            c = fauna.get_cost()
            costs.append((round(c.x, 2), round(c.y, 2)))
            yield 0.1
        costs.sort(key=lambda c: c[1])
        all_ = groups()
        rows.append({'biome': biome, 'groups': ['%s x%d %s %dm' % g for g in all_], 'alive': sum(g[1] for g in all_), 'drawn': fauna.get_animal_count(),
                     'step_ms': costs[15][0], 'update_ms': costs[15][1], 'worst_ms': costs[-1][1]})
        C.save()
        planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE']
        if not planes:
            continue
        p = pawn.get_actor_location()
        cam = min(planes, key=lambda v: (v.get_actor_location() - p).length())
        arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
        for key, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                           ('socket_offset', V3(0, 0, 0)), ('target_offset', V3(0, 0, 0))):
            arm.set_editor_property(key, value)
        arm.set_relative_location(V3(0, 0, 0), False, True)
        cam.set_actor_hidden_in_game(True)
        seen = []
        for g in sorted(all_, key=lambda g: -g[1] / (1.0 + g[3] / 300.0)):
            if g[0] not in [s[0] for s in seen] and fauna.nearest_animal(p, g[0]).length() > 1.0 and (not only or g[0] in only):
                seen.append(g)
        for name, many, _, _ in seen[:int(os.environ.get('VIEWS') or '2')]:
            a = fauna.nearest_animal(p, name)
            if a.length() < 1.0:
                continue
            if a.length() > 1.0 and (a - p).length() > 7000.0 and planet.ground_at(a) > 0.0:
                pc.set_view_target_with_blend(pawn, 0.0)
                comp.teleport_to_direction(planet.direction_at(a + V3(4500.0, 0.0, 0.0)))
                yield 10.0
                p = pawn.get_actor_location()
                a = fauna.nearest_animal(p, name)
            size = fauna.size_of(name)

            def look(at, back):
                up = planet.up_at(at) if hasattr(planet, 'up_at') else V3(0, 0, 1)
                eye = at + V3(-0.8, 0.6, 0.0) * back + up * (0.5 * back)
                under = planet.ground_at(eye) - planet.altitude_at(eye)
                if under > -150.0:
                    eye = eye + up * (under + 200.0)
                if planet.ground_at(at) < -30.0 and planet.altitude_at(at) < 0.0:
                    eye = at + V3(-0.8, 0.6, 0.0) * back
                    eye = eye - up * max(0.0, planet.altitude_at(eye) + 70.0)
                rot = unreal.MathLibrary.make_rot_from_x((at - eye).normal())
                cam.set_actor_location_and_rotation(eye, rot, False, True)
                arm.set_world_rotation(rot, False, True)
            pc.set_view_target_with_blend(cam, 0.0)
            row = {'species': name, 'many': many, 'shots': []}
            rows.append(row)
            for doing, number, wait, shots in DOINGS:
                fauna.bid(name, number, 30.0)
                end = wait
                while end > 0.0:
                    a = fauna.nearest_animal(a, name)
                    crowd = fauna.crowd_around(a, name)
                    look(a, min(max(1.5 * crowd.w, 4.0 * size), 6000.0, (14.0 if planet.altitude_at(a) - planet.ground_at(a) < 300.0 else 60.0) * size))
                    end -= 0.5
                    yield 0.5
                for _ in range(shots):
                    # A flock leaves the picture in half a second: the eye goes along at each frame.
                    for step in range(24):
                        a = fauna.nearest_animal(a, name)
                        crowd = fauna.crowd_around(a, name)
                        look(a, min(max(1.5 * crowd.w, 4.0 * size), 6000.0, (14.0 if planet.altitude_at(a) - planet.ground_at(a) < 300.0 else 60.0) * size))
                        if step == 12:
                            shot()
                            row['shots'].append(doing + ' ' + ','.join(g[2] for g in groups() if g[0] == name))
                        yield 0.0
                    yield 0.6
                C.save()
        pc.set_view_target_with_blend(pawn, 0.0)
        yield 1.0
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
