"""T189: aerobatics of the plane in the standalone game over a planet of PERF_RADIUS cm. Takes off on autopilot, then
flies a loop (stick held), a full roll (D tapped twice), a burst (boost pressed) and a banked turn (D held); measures how
far the nose and the wings turned and the speed won, takes pictures of the clouds. Run: sh Scripts/agent/perf_aero.sh"""
import math, os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 12.0
    plane = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE')
    comp.respawn()
    yield 6.0
    comp.enter_vehicle(plane)
    yield 2.0
    sim = unreal.PlanetInput.simulate
    sim(V(1, 0), False, False, True, False, False)
    yield 6.0
    pilot = C.autopilot_on(plane, planet)
    yield 25.0
    C.autopilot_off(pilot)
    up = lambda: (plane.get_actor_location() - planet.get_actor_location()).normal()
    agl = lambda: (planet.altitude_at(plane.get_actor_location()) - planet.ground_at(plane.get_actor_location())) / 100.0
    C.results['takeoff'] = {'agl_m': round(agl()), 'speed_ms': round(plane.get_velocity().length() / 100.0), 'airborne': plane.is_airborne()}
    unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    yield 2.0

    track = {'pitch': 0.0, 'roll': 0.0, 'yaw': 0.0, 'fwd': None, 'right': None}

    def follow(dt):
        f, r = plane.get_actor_forward_vector(), plane.get_actor_right_vector()
        if track['fwd'] is not None:
            # Nose about the wings, wings about the nose, nose about the local vertical.
            def turned(a, b, axis):
                a2, b2 = (a - axis * a.dot(axis)).normal(), (b - axis * b.dot(axis)).normal()
                return math.degrees(math.atan2(a2.cross(b2).dot(axis), max(-1.0, min(1.0, a2.dot(b2)))))
            track['pitch'] += turned(track['fwd'], f, r)
            track['roll'] += turned(track['right'], r, f)
            track['yaw'] += turned(track['fwd'], f, up())
        track['fwd'], track['right'] = f, r
    C.hooks.append(follow)

    def reset():
        track['pitch'] = track['roll'] = track['yaw'] = 0.0

    # Loop: stick held.
    first = len(C.frames)
    reset()
    sim(V(1, 0), True, False, True, False, False)
    yield 4.6
    C.results['loop'] = {'nose_turned_deg': round(abs(track['pitch'])), 'agl_m': round(agl())}
    sim(V(1, 0), False, False, True, False, False)
    pilot = C.autopilot_on(plane, planet)
    yield 10.0
    C.autopilot_off(pilot)

    # Full roll: D tapped twice.
    reset()
    for steer in (1, 0, 1, 0):
        sim(V(1, steer), False, False, True, False, False)
        yield 0.08
    yield 1.4
    C.results['roll'] = {'wings_turned_deg': round(abs(track['roll'])), 'agl_m': round(agl())}

    # Burst: boost released, then pressed.
    sim(V(0, 0), False, False, False, False, False)
    yield 1.5
    before = plane.get_velocity().length()
    sim(V(0, 0), False, False, True, False, False)
    yield 0.4
    after = plane.get_velocity().length()
    C.results['burst'] = {'before_ms': round(before / 100.0), 'after_ms': round(after / 100.0), 'cooldown_s': round(plane.get_burst_cooldown(), 1)}

    # Banked turn: D held.
    reset()
    sim(V(1, 1), False, False, True, False, False)
    yield 3.0
    C.results['turn'] = {'heading_turned_deg': round(abs(track['yaw'])), 'agl_m': round(agl())}
    sim(V(1, 0), False, False, True, False, False)
    pilot = C.autopilot_on(plane, planet)
    yield 8.0
    flown = [f[1] for f in C.frames[first:]]
    C.results['maneuvers'] = {'frames': len(flown), 'max_ms': round(1000 * max(flown), 1),
                              'p99_ms': round(1000 * sorted(flown)[int(0.99 * len(flown))], 1)}
    # Nose up to look at the cloud layer.
    C.autopilot_off(pilot)
    sim(V(1, 0), True, False, True, False, False)
    yield 0.35
    sim(V(1, 0), False, False, True, False, False)
    unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    yield 2.0
    pilot = C.autopilot_on(plane, planet)
    yield 30.0
    C.autopilot_off(pilot)
    C.hooks.remove(follow)
    C.results['max_frame_ms_last_90s'] = round(1000 * max(f[1] for f in C.frames[-int(90 * 40):]), 1) if C.frames else None
    C.results['complete'] = True
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
