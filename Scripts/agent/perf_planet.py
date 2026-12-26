"""Frame times of the walk, the car, the plane at cruise speed and the forest, in a standalone game (not PIE).
Radius from the environment (PERF_RADIUS, cm); one JSON per radius in Saved/perf_planet_<radius>.json.
Run: sh Scripts/agent/perf_planet.sh   (see docs/PERF.md)."""
import json, math, os, time
import unreal

RADIUS = float(os.environ.get('PERF_RADIUS', '10000000'))
WARMUP, MEASURE = 12.0, 20.0
OUT = unreal.SystemLibrary.get_project_directory() + 'Saved/perf_planet_%d.json' % RADIUS
results = {'radius_cm': RADIUS}
samples = []        # (wall seconds, dt) of the window being measured
last = [None]
recording = [False]
walking = [None]   # pawn pushed forward every frame while set


def world():
    for w in unreal.ObjectIterator(unreal.World):
        if unreal.GameplayStatics.get_player_controller(w, 0):
            return w


def stats(label, extra=None):
    d = sorted(s[1] for s in samples)
    n = len(d)
    if not n:
        results[label] = {'frames': 0}
        return
    r = {'frames': n, 'mean_ms': 1000 * sum(d) / n, 'p99_ms': 1000 * d[min(n - 1, int(n * 0.99))],
         'max_ms': 1000 * d[-1], 'over50': len([x for x in d if x > 0.05]), 'over100': len([x for x in d if x > 0.1])}
    # Hitches: the instants (seconds into the window) of frames over 50 ms.
    t0 = samples[0][0]
    r['hitches_at_s'] = [round(s[0] - t0, 1) for s in samples if s[1] > 0.05][:20]
    r.update(extra or {})
    results[label] = r
    unreal.log('PERF %s %s' % (label, json.dumps(r)))
    json.dump(results, open(OUT, 'w'), indent=1)


def scenario():
    yield 3.0
    w = world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    planet.set_editor_property('radius', RADIUS)
    results['tiles_after_resize'] = planet.get_tile_count()
    yield WARMUP

    def clear():
        unreal.PlanetInput.clear_simulation()

    def window(label, seconds, extra=None):
        del samples[:]
        recording[0] = True
        yield_until[0] = seconds
        return label

    craft = [v for v in planet.get_vehicle_pawns()]
    plane = next(v for v in craft if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE')
    cars = []
    for v in craft:
        if isinstance(v, unreal.PlanetCraft):
            continue
        try:
            v.get_actor_location()
            cars.append(v)
        except Exception:
            pass

    # 1. Walk: forward at a run.
    comp.respawn()
    yield WARMUP
    walking[0] = pawn
    yield 3.0
    p0 = pawn.get_actor_location()
    del samples[:]; recording[0] = True
    yield MEASURE
    recording[0] = False
    walked = (pawn.get_actor_location() - p0).length() / 100.0
    stats('walk', {'metres': round(walked), 'altitude_cm': planet.altitude_at(pawn.get_actor_location())})
    walking[0] = None

    # 2. Forest: stand in the densest wood and walk through it.
    forest = planet.find_biome('forest')
    comp.teleport_to_direction(forest.normal())
    yield WARMUP
    results['forest_instances'] = planet.get_instance_count()
    walking[0] = pawn
    yield 3.0
    f0 = pawn.get_actor_location()
    del samples[:]; recording[0] = True
    yield MEASURE
    recording[0] = False
    stats('forest', {'instances': planet.get_instance_count(), 'tiles': planet.get_tile_count(), 'metres': round((pawn.get_actor_location() - f0).length() / 100.0)})
    walking[0] = None

    # 3. Car: back on open ground, driven flat out.
    if cars:
        comp.respawn()
        yield WARMUP
        car = cars[0]
        here = pawn.get_actor_location()
        up = (here - planet.get_actor_location()).normal()
        try:
            car.set_actor_location(here + up * 150.0 + pawn.get_actor_forward_vector() * 400.0, False, True)
        except Exception as error:
            results['car'] = {'frames': 0, 'error': str(error)}
            cars = []
            unreal.log('PERF car skipped: %s' % error)
        yield 3.0
        if not cars:
            car = None
    if cars:
        comp.enter_vehicle(car)
        yield 2.0
        unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), False, False, False, False, False)
        yield 6.0
        c0 = car.get_actor_location()
        del samples[:]; recording[0] = True
        yield MEASURE
        recording[0] = False
        stats('car', {'metres': round((car.get_actor_location() - c0).length() / 100.0)})
        clear()
        comp.exit_vehicle()
        yield 2.0

    # 4. Plane: take off, then cruise.
    comp.respawn()
    yield 6.0
    comp.enter_vehicle(plane)
    yield 2.0
    unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 6.0
    unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), True, False, True, False, False)
    yield 6.0
    unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 4.0
    a0 = plane.get_actor_location()
    del samples[:]; recording[0] = True
    yield MEASURE
    recording[0] = False
    stats('plane', {'altitude_m': round(planet.altitude_at(plane.get_actor_location()) / 100.0),
                    'airborne': plane.is_airborne(), 'speed_ms': round(plane.get_velocity().length() / 100.0)})
    clear()
    json.dump(results, open(OUT, 'w'), indent=1)
    unreal.SystemLibrary.execute_console_command(w, 'quit')


steps = scenario()
wait = [0.0]
yield_until = [0.0]


def tick(dt):
    now = time.perf_counter()
    if last[0] is not None and recording[0]:
        samples.append((now, now - last[0]))
    last[0] = now
    if walking[0] is not None:
        p = walking[0]
        p.add_movement_input(p.get_actor_forward_vector(), 1.0, False)
    wait[0] -= dt
    if wait[0] > 0 or not world():
        return
    try:
        wait[0] = next(steps)
    except StopIteration:
        unreal.unregister_slate_post_tick_callback(handle)


handle = unreal.register_slate_post_tick_callback(tick)
