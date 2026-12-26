"""D7/B10: continuous flight with the hybrid. Lift becomes pitch in space.
Thrust outwards, set course for home, then descend in hover mode.
Run: sh Scripts/agent/perf_orbit.sh; result Saved/orbit_<radius>.json, pictures in Saved/Screenshots."""
import os, sys, time
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D
ORBIT_KM = 20.0


def shoot(w, command):
    # A picture stops the game for half a second: NO_SHOTS=1 leaves only the hitches of the game itself.
    if not os.environ.get('NO_SHOTS'):
        unreal.SystemLibrary.execute_console_command(w, command)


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
    levels = []
    C.results['detail_changes'] = levels
    C.results['radius_cm'] = planet.get_editor_property('radius')
    C.results['missing_samples'] = 0

    def sample(dt):
        now = time.perf_counter()
        altitude = round(agl())
        log.append((now, altitude))
        if len(log) % 6:
            return
        level = planet.get_tile_level_at(planet.direction_at(craft.get_actor_location()))
        if level < 0:
            C.results['missing_samples'] += 1
        if not levels or levels[-1]['level'] != level:
            levels.append(dict(t=round(now - log[0][0], 3), altitude_m=altitude, level=level,
                               plants=planet.get_instance_count(), far_trees=planet.get_far_tree_count()))

    C.hooks.append(sample)
    C.results['start_agl_m'] = round(agl())

    # Straight up on its downward engines.
    began = time.perf_counter()
    sim(V(0, 0), True, False, False, False, False)
    space = False
    shots, peak, deadline = [], 0.0, began + 240.0
    marks = [2.0, 5.0, ORBIT_KM]
    while agl() < ORBIT_KM * 1000.0 and time.perf_counter() < deadline:
        if craft.is_cosmic() and not space:
            space = True
            C.results['space_entry_m'] = round(agl())
            # Six axes: nose up first, then push.
            sim(V(0, 0), False, False, False, False, False)
            unreal.PlanetInput.simulate_turn(0.0, 1.0, 0.0)
            yield 1.4
            unreal.PlanetInput.simulate_turn(0.0, 0.0, 0.0)
            yield 0.4
            sim(V(0.65, 0), False, False, False, False, False)
            C.save()
        peak = max(peak, agl())
        if marks and agl() >= marks[0] * 1000.0:
            shoot(w, 'HighResShot 1')
            shots.append('up %g km' % marks.pop(0))
        yield 0.1
    top = time.perf_counter()
    C.results['climb'] = {'seconds': round(top - began, 1), 'agl_m': round(agl()), 'tiles': planet.get_tile_count()}
    C.results['climb'].update(stats(began, top))
    sim(V(0, 0), False, False, False, False, False)
    if agl() < ORBIT_KM * 1000:
        raise RuntimeError('Orbit not reached')
    yield 3.0
    craft.set_course(planet.get_editor_property('systems').get_home())
    yield 2.8
    shoot(w, 'HighResShot 1')
    shots.append('orbit')
    yield 2.0
    C.save()

    # Down: crouch held until the ground.
    down = time.perf_counter()
    marks = [5.0, 2.0, 0.3, 0.08, 0.03]
    while agl() > 15.0 and time.perf_counter() < down + 240.0:
        if not craft.is_cosmic() and space:
            space = False
            C.results['space_exit_m'] = round(agl())
            boom = craft.get_component_by_class(unreal.SpringArmComponent)
            boom.set_world_rotation(unreal.Rotator(pitch=-65, yaw=craft.get_actor_rotation().yaw, roll=0), False, True)
            sim(V(0, 0), False, True, False, False, False)
            C.save()
        if marks and agl() <= marks[0] * 1000.0:
            shoot(w, 'HighResShot 1')
            shots.append('down %g km' % marks.pop(0))
        yield 0.1
    low = time.perf_counter()
    sim(V(0, 0), False, False, False, False, False)
    C.results['descent'] = {'seconds': round(low - down, 1), 'agl_m': round(agl()), 'tiles': planet.get_tile_count()}
    C.results['descent'].update(stats(down, low))
    yield 6.0
    shoot(w, 'HighResShot 1')
    shots.append('ground')
    C.results['round_trip'] = stats(began)
    C.results['peak_agl_m'] = round(max(a for t, a in log))
    C.results['shots'] = shots
    unreal.PlanetInput.clear_simulation()
    C.hooks.remove(sample)
    C.results['detail_samples'] = len(log) // 6
    if agl() < 25:
        # Settle the craft before leaving it. Keep the final camera still to observe wind.
        sim(V(0, 0), False, True, False, False, False)
        yield 1.6
        unreal.PlanetInput.clear_simulation()
        comp.exit_vehicle()
        yield 4.0
        pc.set_control_rotation(unreal.Rotator(pitch=-42, yaw=pawn.get_actor_rotation().yaw, roll=0))
        yield 2.0
        C.results['end_agl_m'] = round((planet.altitude_at(pawn.get_actor_location()) -
                                       planet.ground_at(pawn.get_actor_location())) / 100, 2)
        C.results['end_plants'] = planet.get_instance_count()
        for i in range(3):
            shoot(w, 'Shot')
            shots.append('foot %d' % i)
            yield 0.6
    C.save()
    yield 2.0
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
