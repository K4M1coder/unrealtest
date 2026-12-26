"""Test bench of the vehicles (D14, docs/specs/conduite-vehicules.md): drives each one on flat ground, at sea or in the air, measures
what it does, checks every figure against its range and that its parts move, photographs it with its controls turned.
Run: sh Scripts/agent/drive_bench.sh [ONLY=BOAT,PLANE]; figures in Saved/drive_<r>.json, lines "BENCH" in the log."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V2, V3 = unreal.Vector2D, unreal.Vector
LAND = ['BICYCLE', 'MOTORBIKE', 'CAR', 'OFFROAD', 'ROADSTER']
SEA = ['BOAT', 'SUBMARINE']
AIR = ['HYBRID', 'HELICOPTER', 'PLANE']
CONTROLS = ('steer', 'pitch', 'roll', 'yaw', 'throttle', 'lift', 'flaps', 'gear', 'tilt', 'stand', 'door')
# kind: figure -> (least, most). km/h, s, m, degrees.
EXPECTED = {
    'BICYCLE': {'top': (20, 26), 'to_top_s': (2, 8), 'stop_m': (1, 12), 'radius_m': (1, 14), 'back': (3, 6), 'lean': (6, 45), 'fork': (5, 45), 'stand_out': (0.9, 1), 'stand_in': (0, 0.1), 'freewheel': (0, 1)},
    'MOTORBIKE': {'top': (85, 98), 'to_top_s': (3, 12), 'stop_m': (15, 60), 'radius_m': (10, 120), 'back': (2, 5), 'lean': (15, 50), 'fork': (1, 45), 'wheelie': (5, 25), 'stand_out': (0.9, 1), 'stand_in': (0, 0.1)},
    'CAR': {'top': (70, 84), 'to_top_s': (4, 16), 'stop_m': (12, 60), 'radius_m': (8, 90), 'back': (12, 30), 'lean': (0.3, 16), 'slide': (1.5, 40), 'helm': (10, 160), 'door': (40, 70)},
    'ROADSTER': {'top': (85, 350), 'to_top_s': (3, 20), 'stop_m': (10, 150), 'radius_m': (6, 250), 'back': (8, 95), 'lean': (0.1, 12)},
    'OFFROAD': {'top': (60, 160), 'to_top_s': (2, 20), 'stop_m': (8, 90), 'radius_m': (4, 150), 'back': (8, 95), 'lean': (0.3, 20)},
    'BOAT': {'top': (42, 62), 'to_top_s': (5, 25), 'stop_m': (25, 200), 'radius_m': (10, 70), 'back': (8, 24), 'lean': (3, 25), 'skid': (2, 25), 'bow_up': (4, 16), 'motor': (20, 40)},
    'SUBMARINE': {'top': (27, 36), 'to_top_s': (2, 15), 'stop_m': (5, 80), 'radius_m': (8, 60), 'back': (8, 20), 'dive_m': (6, 60), 'held_m': (0, 1.5), 'nose_down': (5, 35), 'planes': (15, 35), 'rudder': (15, 35)},
    'HELICOPTER': {'top': (130, 200), 'to_top_s': (8, 45), 'climb': (30, 55), 'spin': (45, 90), 'nose_down': (8, 20), 'bank': (15, 40), 'hover_drift': (0, 8), 'disc': (3, 12)},
    'PLANE': {'takeoff': (2.5, 15), 'top': (150, 2500), 'loop': (1, 1), 'low_m': (100, 5000), 'roll': (1, 1), 'bank': (45, 80), 'aileron': (10, 30), 'elevator': (10, 30), 'flaps_slow': (0.9, 1), 'flaps_fast': (0, 0.3)},
    'HYBRID': {'hold_m': (0, 0.3), 'hover_drift': (0, 0.5), 'vtol': (72, 84), 'side': (48, 60), 'side_ahead': (0, 3), 'back': (40, 52), 'spin': (60, 80), 'six': (1, 1), 'after': (0.8, 1),
               'tilt_hover': (0.9, 1), 'tilt_fast': (0, 0.1), 'gear_fast': (0, 0.1), 'gear_parked': (0.9, 1), 'top': (110, 800), 'nose': (20, 60), 'nose_kept': (0, 2),
               'rolled': (90, 180), 'righted': (0, 3), 'landed_m': (-0.5, 2.5)},
}


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    yield 15.0
    run('planet.Weather 0')
    run('planet.Sun 0')
    # The figures are those of the machines: no tree on their way (damage_look.py is for those).
    planet.set_editor_property('vehicle_damage', False)
    only = [k for k in os.environ.get('ONLY', '').split(',') if k]
    rows = C.results.setdefault('bench', [])
    hands = {'x': 0.0, 'y': 0.0, 'jump': False}

    def press(x=0.0, y=0.0, jump=False, crouch=False, boost=False, mode=False):
        unreal.PlanetInput.simulate(V2(x, y), jump, crouch, boost, False, mode)
        hands.update(x=x, y=y, jump=jump)

    def shot():
        if not os.environ.get('NO_SHOTS'):
            run('HighResShot 1')

    def flat():
        """The flattest place with room to drive, dry."""
        best = None
        for name in ('Desert', 'Savanna', 'Plains', 'Beach'):
            home = planet.find_biome(name)
            if home.length() < 0.5:
                continue
            home = home.normal()
            e1 = home.cross(V3(0, 0, 1) if abs(home.z) < 0.9 else V3(1, 0, 0)).normal()
            e2 = home.cross(e1)
            for i in range(-12, 13):
                for k in range(-12, 13):
                    at = home + e1 * (i * 0.0025) + e2 * (k * 0.0025)
                    high, wet = [], False
                    for r in (0.0, 0.0008, 0.002):
                        for a in range(6 if r else 1):
                            d = (at + e1 * (r * math.cos(a * 1.047)) + e2 * (r * math.sin(a * 1.047))).normal()
                            h = planet.get_height_at(d)
                            high.append(h)
                            wet = wet or h < planet.get_water_level_at(d) + 100.0
                    if wet:
                        continue
                    span = max(high) - min(high)
                    if best is None or span < best[0]:
                        best = (span, at.normal(), name)
            if best and best[0] < 300.0:
                break
        return best

    def deep():
        """Open sea: 25 m of water for 800 m around, as near to the warm sea as can be."""
        home = planet.find_biome('water:warmsea').normal()
        e1 = home.cross(V3(0, 0, 1) if abs(home.z) < 0.9 else V3(1, 0, 0)).normal()
        e2 = home.cross(e1)
        for ring in range(0, 60):
            for a in range(max(1, ring * 4)):
                turn = 2 * math.pi * a / max(1, ring * 4)
                at = (home + e1 * (ring * 0.006 * math.cos(turn)) + e2 * (ring * 0.006 * math.sin(turn))).normal()
                around = [at] + [(at + e1 * (r * math.cos(b)) + e2 * (r * math.sin(b))).normal() for r in (0.003, 0.008) for b in (0, 1.05, 2.1, 3.14, 4.2, 5.2)]
                if all(planet.get_height_at(d) < -2500.0 for d in around):
                    return at
        return home

    field = flat()
    C.results['field'] = {'span_m': round(field[0] / 100.0, 1), 'biome': field[2]} if field else None
    sea = deep()
    KINDS = LAND + SEA + AIR
    here = [None]
    for kind in KINDS:
        if only and kind not in only:
            continue
        chaos = kind in ('ROADSTER', 'OFFROAD')
        if chaos:
            press()
            planet.move_cars(field[1])
            comp.teleport_to_direction(field[1])
            here[0] = None
            yield 15.0
            cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
            craft = next((v for v in cars if ('offroad' in v.get_class().get_name().lower()) == (kind == 'OFFROAD')), None)
            wheels = craft.get_components_by_class(unreal.ChaosWheeledVehicleMovementComponent)[0] if craft else None
            if craft:
                # These two do jump: 400 m without a river or a bank ahead, the turn to the right included.
                at = craft.get_actor_location()
                for other in cars:
                    if other != craft:
                        # Out of the way of the one that waits beside it.
                        away = at - other.get_actor_location()
                        at = at + V3(away.x, away.y, 0.0).normal() * 2500.0
                at.z += planet.ground_at(at) - planet.altitude_at(at) + 60.0
                def rough(yaw):
                    worst = 0.0
                    for aside in (0.0, 12.0, 25.0):
                        way = V3(math.cos(math.radians(yaw + aside)), math.sin(math.radians(yaw + aside)), 0.0)
                        line = [planet.ground_at(at + way * (500.0 * k)) for k in range(80)]
                        wet = any(planet.water_level_at(at + way * (500.0 * k)) > line[k] for k in range(80))
                        worst = max(worst, max(abs(b - a) for a, b in zip(line, line[1:])) + (1.0e5 if wet else 0.0))
                    return worst
                yaw = min(range(0, 360, 10), key=rough)
                row_path = round(rough(yaw))
                craft.set_actor_location_and_rotation(at + V3(0, 0, 60.0), unreal.Rotator(roll=0, pitch=0, yaw=yaw), False, True)
                unreal.log('BENCH   %s heading %d, steepest step %d cm over 5 m' % (kind, yaw, row_path))
                yield 3.0
        else:
            want = 'sea' if kind in SEA else 'field'
            if here[0] != want:
                comp.teleport_to_direction(sea if want == 'sea' else field[1])
                here[0] = want
                yield 15.0
            craft = next((v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == kind), None)
        row = {'kind': kind, 'found': craft is not None}
        rows.append(row)
        if not craft:
            continue
        if not chaos:
            pawn_at = pawn.get_actor_location()
            side = pawn.get_actor_right_vector()
            place = pawn_at + V3(side.x, side.y, 0.0).normal() * 500.0
            craft.set_actor_location(V3(place.x, place.y, place.z + (30.0 if kind not in SEA else 0.0)), False, True)
            craft.park()
            # The figures are those of the machine, not of the rock it would meet: it follows the ground by itself.
            craft.get_components_by_class(unreal.StaticMeshComponent)[0].set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE)
            yield 2.0
            row['gear_parked'] = craft.get_controls()[7]
            row['stand_out'] = craft.get_controls()[9]
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-42.0, yaw=craft.get_actor_rotation().yaw + 50.0), False)
        log = []

        def motion():
            if not chaos:
                return list(craft.get_motion())
            up = planet.up_at(craft.get_actor_location())
            v, f = craft.get_velocity(), craft.get_actor_forward_vector()
            f = (f - up * f.dot(up)).normal()
            rot = craft.get_actor_rotation()
            return [v.dot(f), v.dot(up.cross(f)), v.dot(up), 0.0, rot.pitch, rot.roll]

        last = {'yaw': None}
        phase = ['boarding']
        kicks = []
        worst = row['worst_pitch'] = [0.0]

        def watch(dt):
            m = motion()
            yaw = craft.get_actor_rotation().yaw
            if last['yaw'] is not None and dt > 0:
                turn = (yaw - last['yaw'] + 540.0) % 360.0 - 180.0
                m[3] = turn / dt
            last['yaw'] = yaw
            controls = list(craft.get_controls()) if not chaos else [0.0] * 11
            parts = list(craft.get_part_turns()) if not chaos else []
            if abs(m[4]) > abs(worst[0]):
                at = craft.get_actor_location()
                f = craft.get_actor_forward_vector()
                worst[:] = [round(m[4], 1), [round(v) for v in m], round(planet.altitude_at(at) - planet.ground_at(at)), [round(planet.ground_at(at + f * d) - planet.ground_at(at)) for d in (-400, -200, -75, 75, 200, 400)], round(dt, 3)]
            # Nothing on flat ground throws a machine sideways or up: a kick of the physics is a defect of its own.
            if chaos and log:
                jolt = math.dist(m[:3], log[-1][1][:3])
                # Landing from a jump is a jolt too, but it only takes speed away: a kick gives some.
                gain = math.hypot(*m[:3]) - math.hypot(*log[-1][1][:3])
                if jolt > 600.0 and gain > 200.0 and len(kicks) < 6:
                    at, f = craft.get_actor_location(), craft.get_actor_forward_vector()
                    near = []
                    for way in (f * 500.0, V3(0, 0, -600.0), craft.get_actor_right_vector() * 400.0, craft.get_actor_right_vector() * -400.0):
                        hit = unreal.SystemLibrary.sphere_trace_single(w, at, at + way, 60.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [craft], unreal.DrawDebugTrace.NONE, True)
                        if hit:
                            h = hit.to_tuple()
                            near.append([str(h[9].get_name()) if h[9] else '', str(h[10].get_name()) if h[10] else '', round(h[3])])
                    unreal.log('BENCH   near %s; ground ahead %s; before %s' % (near, [round(planet.ground_at(at + f * d) - planet.ground_at(at)) for d in (-1500, -1000, -500, 0, 300, 600)], [[round(v) for v in r[1][:3]] + [round(planet.altitude_at(r[4]) - planet.ground_at(r[4]))] for r in log[-60::6]]))
                    shot()
                    kicks.append({'t': round((C.frames[-1][0] if C.frames else 0.0) - log[0][0], 2), 'n': len(log), 'jolt': round(jolt), 'from': [round(v) for v in log[-1][1]], 'to': [round(v) for v in m],
                                  'hands': dict(hands), 'over': round(planet.altitude_at(craft.get_actor_location()) - planet.ground_at(craft.get_actor_location())), 'dt': round(dt, 3), 'phase': phase[0]})
            # The slope of the ground under the machine, so that the angles below are its own.
            slope = [0.0, 0.0]
            over = planet.altitude_at(craft.get_actor_location()) - planet.ground_at(craft.get_actor_location())
            if kind in LAND:
                at, f, r_ = craft.get_actor_location(), craft.get_actor_forward_vector(), craft.get_actor_right_vector()
                rise = lambda way: math.degrees(math.atan2(planet.ground_at(at + way * 80.0) - planet.ground_at(at - way * 80.0), 160.0))
                slope = [rise(f), -rise(r_)]
            log.append((C.frames[-1][0] if C.frames else 0.0, m, controls, parts, craft.get_actor_location(), slope, over))
        if chaos:
            # The Chaos cars read Enhanced Input, which the simulated intent does not feed: straight to their pedals.
            def pedals(dt):
                # A clear track: the boulders are for another test.
                if len(log) % 20 == 0:
                    for stones in planet.get_components_by_class(unreal.InstancedStaticMeshComponent):
                        stones.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
                ahead = log[-1][1][0] if log else 0.0
                back = hands['x'] < 0.0 and ahead > 60.0
                wheels.set_throttle_input(abs(hands['x']) if not back and hands['x'] > 0 else 0.0)
                wheels.set_brake_input(1.0 if hands['x'] < 0.0 else 0.0)
                wheels.set_steering_input(hands['y'])
                wheels.set_handbrake_input(hands['jump'])
            C.hooks.append(pedals)
        C.hooks.append(watch)

        def since(mark):
            return log[mark:]

        def top(part, column, sign=1.0):
            return max((sign * r[1][column] for r in part), default=0.0)
        kmh = 0.036
        row['boarded'] = comp.enter_vehicle(craft)
        yield 2.5
        row['door'] = max((r[3][5] if kind == 'CAR' and len(r[3]) > 5 else 0.0) for r in log)
        row['stand_in'] = log[-1][2][9]

        def drive(seconds, **keys):
            """The log of what followed."""
            press(**keys)
            phase[0] = str(sorted(keys.items()))
            mark = len(log)
            return mark, seconds

        if kind in AIR:
            if kind == 'PLANE':
                mark, s = drive(0, x=1.0)
                at = log[-1][4]
                off = None
                for _ in range(120):
                    yield 0.25
                    if log[-1][1][0] > 2600.0:
                        press(x=1.0, jump=True)
                    if planet.altitude_at(log[-1][4]) - max(planet.ground_at(log[-1][4]), planet.water_level_at(log[-1][4])) > 1500.0:
                        break
                row['run_m'] = round(max([(r[4] - at).length() / 100.0 for r in since(mark) if planet.altitude_at(r[4]) - planet.ground_at(r[4]) < 150.0], default=0.0))
                row['takeoff'] = round(len(since(mark)) and (log[-1][0] - log[mark][0]), 1)
                row['flaps_slow'] = round(max(r[2][6] for r in log[:mark + 20]), 2)
                shot()
                press(x=1.0, jump=True)
                yield 1.5
                press(x=1.0)
                yield 12.0
                row['top'] = round(top(since(mark), 0) * kmh)
                row['flaps_fast'] = round(log[-1][2][6], 2)
                # Aerobatics start with height under the wings.
                for _ in range(60):
                    at = log[-1][4]
                    if planet.altitude_at(at) - planet.ground_at(at) > 60000.0:
                        break
                    press(x=1.0, jump=log[-1][1][4] < 35.0)
                    yield 0.25
                press(x=1.0)
                yield 3.0
                # A loop: the stick held until the nose has been straight up then straight down.
                mark, _ = drive(0, x=1.0, jump=True)
                for _ in range(40):
                    yield 0.25
                    p = [r[1][4] for r in since(mark)]
                    up_at = next((i for i, a in enumerate(p) if a > 75), None)
                    if up_at is not None and any(a < -60 for a in p[up_at:]) and p[-1] > -5:
                        break
                row['low_m'] = round(min(planet.altitude_at(r[4]) - planet.ground_at(r[4]) for r in since(mark)) / 100.0)
                row['loop'] = int(up_at is not None and any(a < -60 for a in p[up_at:]))
                row['elevator'] = round(max(r[3][7] for r in since(mark)))
                press(x=1.0)
                yield 4.0
                mark, _ = drive(0, x=1.0, y=1.0)
                yield 2.0
                row['bank'] = round(top(since(mark), 5))
                row['aileron'] = round(max(r[3][4] for r in since(mark)))
                shot()
                yield 1.0
                press(x=1.0)
                yield 2.5
                mark, _ = drive(0, x=1.0, y=1.0)
                yield 0.1
                press(x=1.0)
                yield 0.1
                press(x=1.0, y=1.0)
                yield 0.1
                press(x=1.0)
                yield 1.5
                row['roll'] = int(any(abs(r[1][5]) > 150 for r in since(mark)))
                yield 2.0
            elif kind == 'HELICOPTER':
                yield 3.0
                mark, _ = drive(0, jump=True)
                yield 6.0
                row['climb'] = round(top(since(mark), 2) * kmh)
                mark, _ = drive(0, y=1.0)
                yield 3.0
                row['spin'] = round(top(since(mark), 3))
                press()
                yield 2.0
                mark, _ = drive(0, x=1.0)
                yield 3.0
                shot()
                yield 27.0
                row['top'] = round(top(since(mark), 0) * kmh)
                row['nose_down'] = round(top(since(mark), 4, -1.0))
                fast = row['top'] / kmh * 0.95
                row['to_top_s'] = round(next((r[0] for r in since(mark) if r[1][0] > fast), 0) - log[mark][0], 1)
                mark, _ = drive(0, x=1.0, y=1.0)
                yield 3.5
                row['bank'] = round(top(since(mark), 5))
                row['disc'] = round(math.degrees(math.hypot(log[-1][2][1], log[-1][2][2]) * math.radians(7.0)), 1)
                press()
                yield 16.0
                row['hover_drift'] = round(math.hypot(log[-1][1][0], log[-1][1][1]) * kmh, 1)
            else:
                # VTOL: up, hold, slide, back, turn on the spot. Six axes: each alone. Then upright again and down.
                turn = unreal.PlanetInput.simulate_turn
                height = lambda: planet.altitude_at(craft.get_actor_location()) / 100.0
                press(jump=True)
                yield 4.0
                press()
                yield 3.0
                held = height()
                yield 6.0
                row['hold_m'] = round(abs(height() - held), 2)
                row['hover_drift'] = round(math.hypot(log[-1][1][0], log[-1][1][1]) * kmh, 2)
                row['tilt_hover'] = round(log[-1][2][8], 2)
                shot()
                mark, _ = drive(0, x=1.0)
                yield 5.0
                row['vtol'] = round(top(since(mark), 0) * kmh)
                mark, _ = drive(0, y=1.0)
                yield 5.0
                row['side'] = round(log[-1][1][1] * kmh)
                row['side_ahead'] = round(abs(log[-1][1][0]) * kmh, 1)
                mark, _ = drive(0, x=-1.0)
                yield 5.0
                row['back'] = round(top(since(mark), 0, -1.0) * kmh)
                press()
                yield 5.0
                mark, _ = drive(0)
                turn(1.0, 0.0, 0.0)
                yield 2.0
                held = sorted(r[1][3] for r in since(mark)[-30:])
                row['spin'] = round(held[len(held) // 2])
                turn(0.0, 0.0, 0.0)
                press(jump=True)
                yield 5.0
                press(mode=True)
                yield 0.2
                press()
                yield 1.0
                row['six'] = int(craft.is_six_axis())
                mark, _ = drive(0, x=1.0)
                yield 6.0
                row['top'] = round(top(since(mark), 0) * kmh)
                row['tilt_fast'] = round(log[-1][2][8], 2)
                row['gear_fast'] = round(log[-1][2][7], 2)
                shot()
                press(x=1.0, boost=True)
                yield 2.0
                row['after'] = round(craft.get_burn()[-1], 2)
                shot()
                press()
                yield 4.0
                # Nose up 30 degrees or so, let go: it stays there. Rolled over: the same.
                turn(0.0, 1.0, 0.0)
                yield 0.7
                turn(0.0, 0.0, 0.0)
                yield 1.0
                nose = log[-1][1][4]
                yield 3.0
                row['nose'] = round(nose)
                row['nose_kept'] = round(abs(log[-1][1][4] - nose), 1)
                turn(0.0, 0.0, 1.0)
                yield 1.5
                turn(0.0, 0.0, 0.0)
                yield 1.0
                row['rolled'] = round(abs(log[-1][1][5]))
                shot()
                press(mode=True)
                yield 0.2
                press()
                yield 5.0
                row['righted'] = round(max(abs(log[-1][1][4]), abs(log[-1][1][5])), 1)
                press(crouch=True)
                yield 25.0
                press()
                yield 1.0
                row['landed_m'] = round(height() - planet.ground_at(craft.get_actor_location()) / 100.0, 1)
        else:
            if kind == 'SUBMARINE':
                pass
            mark, _ = drive(0, x=1.0)
            yield 12.0 if kind == 'BICYCLE' else 20.0 if not chaos else 8.0
            run_ = since(mark)
            row['top'] = round(top(run_, 0) * kmh, 1)
            fast = row['top'] / kmh * 0.95
            row['to_top_s'] = round(next((r[0] for r in run_ if r[1][0] > fast), 0) - log[mark][0], 1)
            row['bow_up'] = round(max(r[1][4] - r[5][0] for r in run_), 1)
            # Turning.
            mark, _ = drive(0, x=0.6 if kind in LAND else 1.0, y=1.0)
            yield 2.0
            shot()
            yield 2.0 if chaos else 3.5
            turn_ = [r for r in since(mark) if abs(r[1][3]) > 4.0][-30:]
            if turn_:
                row['radius_m'] = round(sorted(math.hypot(r[1][0], r[1][1]) / math.radians(abs(r[1][3])) / 100.0 for r in turn_)[len(turn_) // 2], 1)
                row['skid'] = round(sum(math.degrees(math.atan2(-r[1][1], max(r[1][0], 1.0))) for r in turn_) / len(turn_), 1)
            whole = since(mark)
            row['lean'] = round(max([abs(r[1][5] - (0.0 if kind in ('BICYCLE', 'MOTORBIKE') else r[5][1])) for r in whole if r[6] < 40.0 or kind not in LAND], default=0.0), 1)
            if whole[-1][3]:
                parts = [max(r[3][i] for r in whole) for i in range(len(whole[-1][3]))]
                row['parts'] = [round(p) for p in parts]
                if kind in ('BICYCLE', 'MOTORBIKE', 'BOAT'):
                    row['motor' if kind == 'BOAT' else 'fork'] = round(parts[0])
                if kind == 'CAR':
                    row['helm'] = round(parts[4])
                if kind == 'SUBMARINE':
                    row['rudder'] = round(parts[2])
            press(x=1.0)
            yield 4.0
            if kind == 'BICYCLE':
                press()
                yield 0.3
                a = craft.get_part_turns()[2]
                yield 0.4
                row['freewheel'] = round(abs(craft.get_part_turns()[2] - a), 2)
                press(x=1.0)
                yield 2.0
            if kind == 'CAR':
                mark, _ = drive(0, x=1.0, y=1.0, jump=True)
                yield 1.6
                row['slide'] = round(max(math.degrees(math.atan2(-r[1][1], max(r[1][0], 100.0))) for r in since(mark)), 1)
                shot()
                press(x=1.0)
                yield 5.0
            for _ in range(80):
                if log[-1][1][0] > 0.6 * row['top'] / kmh:
                    break
                yield 0.1
            # Stopping: the brakes on land, the way it runs on at sea.
            mark, _ = drive(0, x=-1.0 if kind in LAND else 0.0)
            start = log[-1][4]
            for _ in range(100):
                yield 0.1
                if log[-1][1][0] < (60.0 if kind in LAND else 150.0):
                    break
            row['stop_m'] = round((log[-1][4] - start).length() / 100.0, 1)
            mark, _ = drive(0, x=-1.0)
            yield 6.0
            row['back'] = round(top(since(mark), 0, -1.0) * kmh, 1)
            press()
            yield 3.0
            if kind == 'MOTORBIKE':
                mark, _ = drive(0, x=1.0, boost=True)
                yield 2.5
                row['wheelie'] = round(max(r[1][4] - r[5][0] for r in since(mark)), 1)
                press()
                yield 3.0
            if kind == 'SUBMARINE':
                z = planet.altitude_at(log[-1][4])
                mark, _ = drive(0, x=1.0, crouch=True)
                yield 8.0
                row['nose_down'] = round(top(since(mark), 4, -1.0), 1)
                row['planes'] = round(max(r[3][1] for r in since(mark)))
                shot()
                press()
                yield 4.0
                deep = planet.altitude_at(log[-1][4])
                row['dive_m'] = round((z - deep) / 100.0, 1)
                yield 5.0
                row['held_m'] = round(abs(planet.altitude_at(log[-1][4]) - deep) / 100.0, 2)
                press(jump=True)
                yield 12.0
        press()
        yield 0.5
        phase[0] = 'leaving'
        comp.exit_vehicle()
        yield 2.0
        row['on_foot'] = pc.get_controlled_pawn() == pawn
        C.hooks.remove(watch)
        if chaos:
            C.hooks.remove(pedals)
        if kind in AIR:
            here[0] = None
        bad = {}
        for kick in kicks:
            unreal.log('BENCH   %s kick %s' % (kind, kick))
        if kicks:
            bad['kicks'] = {'got': len(kicks), 'wanted': [0, 0]}
        for name, (least, most) in EXPECTED[kind].items():
            value = row.get(name)
            if value is None or not least <= value <= most:
                bad[name] = {'got': value, 'wanted': [least, most]}
        row['bad'] = bad
        unreal.log('BENCH %s %s %s' % ('PASS' if not bad and row['boarded'] and row['on_foot'] else 'FAIL', kind, {k: v for k, v in row.items() if k not in ('bad', 'parts', 'found')}))
        for name, what in bad.items():
            unreal.log('BENCH   %s %s: %s, wanted %s' % (kind, name, what['got'], what['wanted']))
        C.save()
    unreal.PlanetInput.clear_simulation()
    C.save()
    run('quit')


C.start(scenario)
