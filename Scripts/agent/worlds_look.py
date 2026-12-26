"""Each kind of world of the first system (G22): goes to the landing site of every body with a ground (planet.Land), takes a picture
at eye level and walks 5 s. Figures in Saved/worlds_<r>.json. ONLY=anique,sertique visits those
kinds alone. Run: sh Scripts/agent/worlds_look.sh"""
import os, sys, time
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    space = planet.get_editor_property('systems')
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    yield 15.0
    run('planet.Weather 0')
    C.results['worlds'] = rows = []
    seen = {}
    only = os.environ.get('ONLY') or None
    for i in range(space.get_body_count()):
        kind = space.get_body_kind(i)
        if kind in seen or (only and not any(o in kind for o in only.split(','))):
            continue
        seen[kind] = True
        t0 = time.perf_counter()
        run('planet.Land %d' % i)
        yield 1.0
        row = {'name': space.get_body_name(i), 'kind': kind, 'radius_km': round(space.get_body_radius(i) / 1e5, 1)}
        rows.append(row)
        if space.get_reference() != i:
            row['landed'] = False     # a star or a giant: no ground
            continue
        yield 14.0
        row['landed'] = True
        row['gravity'] = round(planet.get_gravity_share(), 3)
        at = pawn.get_actor_location()
        row['above_ground_m'] = round((planet.altitude_at(at) - planet.ground_at(at)) / 100.0, 2)
        if 'anique' in kind:
            # Looks out to sea, from the beach.
            spots = [(at + unreal.MathLibrary.get_forward_vector(unreal.Rotator(roll=0.0, pitch=0.0, yaw=y)) * far, y, far)
                     for far in (2000.0, 5000.0, 10000.0, 15000.0, 20000.0, 30000.0) for y in range(0, 360, 10)]
            out = lambda s, more: at + (s[0] - at) * ((s[2] + more) / s[2])
            wet = [s for s in spots if planet.ground_at(s[0]) < -50.0 and all(planet.ground_at(out(s, m)) < -100.0 for m in (10000.0, 20000.0, 40000.0))]
            row['sea_at_m'] = round(wet[0][2] / 100.0) if wet else None
            if wet:
                y, far = wet[0][1], wet[0][2]
                pawn.set_actor_location(at + unreal.MathLibrary.get_forward_vector(unreal.Rotator(roll=0.0, pitch=0.0, yaw=y)) * max(0.0, far - 4500.0) + unreal.Vector(0.0, 0.0, 300.0), False, True)
                pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=-6.0, yaw=y))
                yield 5.0
        run('HighResShot 1')
        yield 2.0
        start = pawn.get_actor_location()
        C.walking[0] = pawn
        yield 5.0
        C.walking[0] = None
        row['walked_m'] = round((pawn.get_actor_location() - start).length() / 100.0, 1)
        dts = sorted(dt * 1000.0 for t, dt in C.frames if t >= t0 + 8.0)
        row['median_ms'] = round(dts[len(dts) // 2], 1)
        C.save()
    C.save()
    run('quit')


C.start(scenario)
