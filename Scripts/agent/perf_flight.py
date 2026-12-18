"""D6: a long flight at cruise speed over a planet of PERF_RADIUS cm, flown by a small autopilot that keeps the plane
500 m above the ground ahead. Records every second: altitude, height over the ground, speed, tilt of the plane against the
local vertical, arc flown. Run: sh Scripts/agent/perf_flight.sh [radius_cm] [seconds]"""
import math, os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

SECONDS = float(os.environ.get('PERF_SECONDS', '330'))


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    planet.set_editor_property('radius', C.RADIUS)
    yield 12.0
    plane = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE')
    comp.respawn()
    yield 6.0
    comp.enter_vehicle(plane)
    yield 2.0
    sim = unreal.PlanetInput.simulate
    sim(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 6.0
    sim(unreal.Vector2D(1, 0), True, False, True, False, False)
    yield 6.0
    sim(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 3.0

    R = C.RADIUS
    start_dir = planet.direction_at(plane.get_actor_location())
    samples = []
    state = {'t': 0.0, 'next': 0.0}

    def autopilot(dt):
        state['t'] += dt
        loc = plane.get_actor_location()
        ahead = loc + plane.get_actor_forward_vector() * 400000.0
        alt = planet.altitude_at(loc)
        target = max(planet.ground_at(ahead), planet.ground_at(loc), 0.0) + 50000.0
        target = max(target, 100000.0)
        pull = alt < target
        push = alt > target + 40000.0
        sim(unreal.Vector2D(1, 0), pull, push, True, False, False)
        if state['t'] >= state['next']:
            state['next'] += 1.0
            up = (loc - planet.get_actor_location()).normal()
            cosine = max(-1.0, min(1.0, plane.get_actor_up_vector().dot(up)))
            d = planet.direction_at(loc)
            arc = math.acos(max(-1.0, min(1.0, d.dot(start_dir)))) * R
            samples.append({'t': round(state['t']), 'alt_m': round(alt / 100.0), 'agl_m': round((alt - planet.ground_at(loc)) / 100.0),
                            'speed_ms': round(plane.get_velocity().length() / 100.0), 'tilt_deg': round(math.degrees(math.acos(cosine)), 1),
                            'arc_km': round(arc / 100000.0, 1), 'airborne': plane.is_airborne()})
    C.hooks.append(autopilot)
    yield SECONDS
    C.hooks.remove(autopilot)
    sim(unreal.Vector2D(1, 0), False, False, True, False, False)
    agl = [s['agl_m'] for s in samples]
    C.results['flight'] = {
        'seconds': len(samples), 'arc_km': samples[-1]['arc_km'] if samples else 0,
        'min_agl_m': min(agl) if agl else None, 'min_alt_m': min(s['alt_m'] for s in samples) if samples else None,
        'max_alt_m': max(s['alt_m'] for s in samples) if samples else None,
        'mean_speed_ms': sum(s['speed_ms'] for s in samples) / max(1, len(samples)),
        'max_tilt_deg': max(s['tilt_deg'] for s in samples) if samples else None,
        'airborne_all': all(s['airborne'] for s in samples), 'recentres': planet.get_recenter_count(),
        'longest_recenter_ms': planet.get_longest_recenter_ms(),
        'max_frame_ms': 1000 * max(f[1] for f in C.frames[-int(SECONDS * 30):]) if C.frames else None, 'samples': samples[::10]}
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
