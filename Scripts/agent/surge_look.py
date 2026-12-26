"""The edge of the sea (R153, R155): the sheet of water that climbs the sand and slides back, the rise of a storm, then a tsunami called with
planet.Tsunami: the sea draws back, comes as a wall, floods the low land and leaves. The body stands on the beach the whole time.
Run: sh Scripts/agent/surge_look.sh -> pictures in Saved/Screenshots, Saved/surge_10000000.json. PARTS (swash,storm,tsunami), HEIGHT (m), PLACE, UNTIL (s), SHOTS (s,s),
FLEET=1 (the cars and an empty boat stand on the beach, the camera stays on them)."""
import math, os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 15.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    parts = os.environ.get('PARTS', 'swash,tsunami').split(',')
    run('planet.Weather 0')
    comp.teleport_to_direction(planet.find_biome(os.environ.get('PLACE', 'water:shore')).normal()); yield 15.0
    way = lambda deg: unreal.Vector(math.cos(math.radians(deg)), math.sin(math.radians(deg)), 0)
    here = pawn.get_actor_location()
    # The edge of the water with the lowest land behind it.
    best = None
    for metres in range(2, 500, 6):
        for deg in range(0, 360, 10):
            at = here + way(deg) * (metres * 100.0)
            if planet.ground_at(at) < -20.0 and all(planet.ground_at(at + way(deg) * more) < -60.0 for more in (3000.0, 8000.0, 20000.0)):
                back = [planet.ground_at(at - way(deg) * more) for more in (2000.0, 5000.0, 9000.0)]
                # Land all the way if there is some, else what is there.
                rank = 10000.0 * sum(b <= 10.0 for b in back) + max(back)
                if best is None or rank < best[0]:
                    best = (rank, deg, metres)
    C.results['shore'] = best
    back, deg, metres = best
    edge = here + way(deg) * (metres * 100.0)
    pawn.set_actor_location(edge - way(deg) * 1500.0 + unreal.Vector(0, 0, 300.0 + planet.ground_at(edge - way(deg) * 1500.0) - planet.altitude_at(edge - way(deg) * 1500.0)), False, True)
    yield 6.0
    body = pawn.get_actor_location()
    edge_dir = planet.direction_at(body + way(deg) * 1500.0)
    eye = unreal.PlanetInput.spawn_test_wall(w, body, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    run('DisableAllScreenMessages')

    def look(out_m, aside_m, up_m, pitch, turn=0.0):
        # Metres out to sea from the edge, along it, above the sea at rest.
        edge = planet.surface_point(edge_dir, 0)
        side = way(deg + 90.0)
        at = edge + way(deg) * (out_m * 100.0) + side * (aside_m * 100.0)
        level = max(planet.ground_at(at), 0.0) - planet.altitude_at(at)
        eye.set_actor_location_and_rotation(at + unreal.Vector(0, 0, level + up_m * 100.0), unreal.Rotator(roll=0.0, pitch=pitch, yaw=deg + turn), False, True)
        if pc.get_view_target() != eye:
            pc.set_view_target_with_blend(eye, 0.0)

    if 'swash' in parts:
        C.hide_body(pawn, True)
        for name, pose in (('low', (-6.0, 0.0, 1.7, -14.0, 55.0)), ('high', (-14.0, 0.0, 9.0, -32.0, 20.0))):
            look(*pose); yield 3.0
            for i in range(8):
                run('HighResShot 1'); yield 0.9
        C.hide_body(pawn, False)
    if 'storm' in parts:
        run('planet.Weather 4'); yield 200.0
        look(-20.0, 0.0, 6.0, -10.0, 25.0); yield 2.0
        C.results['storm_rise'] = round(planet.surge_at(planet.surface_point(edge_dir, 0)))
        for i in range(4):
            run('HighResShot 1'); yield 1.5
        run('planet.Weather 0')
    if 'tsunami' in parts:
        fleet, floats = [], []
        if os.environ.get('FLEET'):
            planet.move_cars(planet.direction_at(body)); yield 6.0
            fleet = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
            boat = next(v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'BOAT')
            boat.set_actor_location(body - way(deg) * 700.0 + unreal.Vector(0, 0, 200.0), False, True); boat.park()
            fleet.append(boat); yield 2.0

        def follow():
            # Behind the first car, the sea beyond.
            first_car = fleet[0].get_actor_location()
            at = first_car - way(deg) * 1300.0 + way(deg + 90.0) * 500.0
            floor = max(planet.ground_at(at), planet.surge_at(at)) - planet.altitude_at(at)
            at = unreal.Vector(at.x, at.y, max(at.z + floor + 350.0, first_car.z + 250.0))
            eye.set_actor_location_and_rotation(at, unreal.MathLibrary.find_look_at_rotation(at, first_car + unreal.Vector(0, 0, 60.0)), False, True)
            if pc.get_view_target() != eye:
                pc.set_view_target_with_blend(eye, 0.0)

        look(-55.0, 25.0, 14.0, -12.0, -12.0); yield 4.0
        first = len(C.frames)
        run('planet.Tsunami %s' % os.environ.get('HEIGHT', '6'))
        began = unreal.GameplayStatics.get_time_seconds(w)
        # In turn from above and from the eyes of someone on the beach.
        POSES, pose = [(-55.0, 25.0, 14.0, -12.0, -12.0), (-20.0, 4.0, 1.7, -2.0, 15.0)], 0
        shots = [3.0, 6.0, 55.0, 60.0, 74.0, 76.0, 78.0, 79.0, 80.0, 81.0, 82.0, 83.0, 85.0, 87.0, 95.0, 100.0, 150.0, 155.0, 180.0, 185.0, 212.0, 216.0, 330.0, 470.0]
        if os.environ.get('SHOTS'):   # few pictures: each one slows the images after it
            shots, pose = [float(v) for v in os.environ['SHOTS'].split(',')], 1
        track, mark = [], 0.0
        while True:
            since = unreal.GameplayStatics.get_time_seconds(w) - began
            if fleet:
                follow()
            else:
                look(*POSES[pose])
            if since >= mark:
                floats.append([round(since, 1)] + [[round(planet.altitude_at(v.get_actor_location())), round(planet.ground_at(v.get_actor_location())), round(planet.sea_height_at(v.get_actor_location())),
                    round((planet.surface_point(edge_dir, 0) - v.get_actor_location()).dot(way(deg)) / 100.0, 1)] for v in fleet])
                p = pawn.get_actor_location()
                e = planet.surface_point(edge_dir, 0)
                track.append([round(since, 1), round(planet.surge_at(e)), round(planet.surge_at(p)), round(planet.ground_at(p)), round(planet.altitude_at(p)), round(planet.current_at(p).length()), str(comp.get_editor_property('action')) if hasattr(comp, 'action') else ''])
                mark += 1.0 if 78.0 < since < 100.0 else 5.0
            if shots and since > shots[0]:
                run('HighResShot 1'); shots.pop(0); pose = (pose + 1) % len(POSES)
            if since > float(os.environ.get('UNTIL', '480')):
                break
            yield 0.0
        C.results['tsunami'] = track
        C.results['fleet'] = floats   # altitude, ground, water (cm), metres inland of the edge
        C.results['tsunami_ms'] = round(1000 * statistics.median(f[1] for f in C.frames[first:]), 2)
        # Median and slowest image of each stretch of ten seconds.
        start = C.frames[first][0]
        slices = {}
        for at, dt in C.frames[first:]:
            slices.setdefault(int((at - start) // 10) * 10, []).append(1000 * dt)
        C.results['by_ten_s'] = {k: [round(statistics.median(v), 1), round(max(v))] for k, v in slices.items()}
        C.results['worst_ms'] = round(1000 * max(f[1] for f in C.frames[first:]), 1)
        C.save()
        # From the body's own eyes, a second one.
        pc.set_view_target_with_blend(pawn, 0.0)
        run('HighResShot 1'); yield 1.0
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
