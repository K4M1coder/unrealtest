"""D7 (T022): ground, orbit, ground without loading. The hybrid takes off (F), climbs (jump held) to ORBIT_KM above the
ground, then comes down (crouch held) to the ground. Records the altitudes, times, frame times and pictures.
Run: sh Scripts/agent/perf_orbit.sh; result Saved/orbit_<radius>.json, pictures in Saved/Screenshots."""
import os, sys, time
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

V = unreal.Vector2D
ORBIT_KM = 20.0


def stats(since, until=None):
    dts = sorted(dt * 1000.0 for t, dt in C.frames if t >= since and (until is None or t <= until))
    if not dts:
        return {}
    return {'frames': len(dts), 'median_ms': round(dts[len(dts) // 2], 1),
            'p99_ms': round(dts[min(len(dts) - 1, int(len(dts) * 0.99))], 1), 'max_ms': round(dts[-1], 1)}


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 12.0
    craft = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'HYBRID')
    comp.respawn()
    yield 6.0
    comp.enter_vehicle(craft)
    yield 2.0
    sim = unreal.PlanetInput.simulate
    agl = lambda: (planet.altitude_at(craft.get_actor_location()) - planet.ground_at(craft.get_actor_location())) / 100.0
    log = []
    C.hooks.append(lambda dt: log.append((time.perf_counter(), round(agl()))))
    C.results['start_agl_m'] = round(agl())

    # Take off: F switches the hybrid to flight.
    sim(V(0, 0), False, False, False, False, True)
    yield 0.2
    began = time.perf_counter()
    sim(V(0.3, 0), True, False, False, False, False)
    shots, peak, deadline = [], 0.0, began + 240.0
    marks = [2.0, 5.0, ORBIT_KM]
    while agl() < ORBIT_KM * 1000.0 and time.perf_counter() < deadline:
        peak = max(peak, agl())
        if marks and agl() >= marks[0] * 1000.0:
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            shots.append('up %g km' % marks.pop(0))
        yield 0.1
    top = time.perf_counter()
    C.results['climb'] = {'seconds': round(top - began, 1), 'agl_m': round(agl()), 'tiles': planet.get_tile_count()}
    C.results['climb'].update(stats(began, top))
    sim(V(0, 0), False, False, False, False, False)
    yield 3.0
    unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    shots.append('orbit')
    yield 2.0
    C.save()

    # Down: crouch held until the ground.
    down = time.perf_counter()
    sim(V(0.3, 0), False, True, False, False, False)
    marks = [5.0, 2.0, 0.3]
    while agl() > 15.0 and time.perf_counter() < down + 240.0:
        if marks and agl() <= marks[0] * 1000.0:
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            shots.append('down %g km' % marks.pop(0))
        yield 0.1
    low = time.perf_counter()
    sim(V(0, 0), False, False, False, False, False)
    C.results['descent'] = {'seconds': round(low - down, 1), 'agl_m': round(agl()), 'tiles': planet.get_tile_count()}
    C.results['descent'].update(stats(down, low))
    yield 6.0
    unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    shots.append('ground')
    C.results['round_trip'] = stats(began)
    C.results['peak_agl_m'] = round(max(a for t, a in log))
    C.results['shots'] = shots
    unreal.PlanetInput.clear_simulation()
    C.save()
    yield 2.0
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
