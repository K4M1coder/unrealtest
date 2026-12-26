"""E2, E3, E4 in one run: standing, jogging and sprinting in a forest, car, plane at full speed, hybrid to orbit, weightless.
The player moves by the game's own input actions: PlanetInput.simulate does not move someone on foot.
For each part: metres covered and mean speed, median, p99, worst frames with the time they came at, longest recentring.
Run: sh Scripts/agent/perf_tour.sh [-PlanetQuality=0..2]   -> Saved/tour_10000000.json"""
import os, sys, time
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D
PARTS = os.environ.get('PARTS', 'stand,walk,run,drive,flight,orbit').split(',')


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    sim = unreal.PlanetInput.simulate
    enhanced = next(s for s in unreal.ObjectIterator(unreal.EnhancedInputLocalPlayerSubsystem) if not s.get_name().startswith('Default__'))
    actions = {name: unreal.load_asset('/Game/Input/IA_' + name) for name in ('Move', 'Sprint')}
    moved = [0.0]       # metres, summed from the speed: positions shift when the planet turns
    stuck = [0.0, 0]    # seconds without getting on, turns taken because of it
    pushing = [None]    # None, 'walk', 'run' or a car

    def push(dt):
        body = pc.get_controlled_pawn()
        speed = body.get_velocity().length() if body else 0.0
        moved[0] += speed * dt / 100.0
        if pushing[0] is None:
            return
        stuck[0] = stuck[0] + dt if speed < 100.0 else 0.0
        if isinstance(pushing[0], str):
            enhanced.inject_input_vector_for_action(actions['Move'], unreal.Vector(0.0, 1.0, 0.0), [], [])
            if pushing[0] == 'run':
                enhanced.inject_input_vector_for_action(actions['Sprint'], unreal.Vector(1.0, 0.0, 0.0), [], [])
            if stuck[0] > 0.7:
                view = pc.get_control_rotation()
                pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=view.pitch, yaw=view.yaw + 70.0))
                stuck[0] = 0.0
                stuck[1] += 1
        else:
            drive = pushing[0].get_component_by_class(unreal.ChaosWheeledVehicleMovementComponent)
            back = stuck[0] > 1.5
            drive.set_handbrake_input(False)
            drive.set_throttle_input(0.0 if back else 0.6)
            drive.set_brake_input(1.0 if back else 0.0)
            drive.set_steering_input(1.0 if back else 0.0)
            if stuck[0] > 1.5 and stuck[0] - dt <= 1.5:
                stuck[1] += 1
    C.hooks.append(push)

    def begin():
        moved[0] = 0.0
        stuck[:] = [0.0, 0]
        return time.perf_counter()

    turns = []
    seen = [planet.get_recenter_count()]

    def watch(dt):
        n = planet.get_recenter_count()
        if n != seen[0]:
            seen[0] = n
            turns.append((time.perf_counter(), planet.get_last_recenter_ms()))
    C.hooks.append(watch)

    def note(name, since, **more):
        part = [(t - since, dt * 1000.0) for t, dt in C.frames if t >= since]
        dts = sorted(d for _, d in part)
        own = [ms for t, ms in turns if t >= since]
        span = max(time.perf_counter() - since, 0.001)
        C.results[name] = dict(more, metres=round(moved[0]), mean_kmh=round(moved[0] / span * 3.6, 1), blocked=stuck[1], frames=len(dts), median_ms=round(dts[len(dts) // 2], 1), p99_ms=round(dts[int(len(dts) * .99)], 1),
                               over_50=sum(d > 50 for d in dts), worst=[(round(t, 1), round(d)) for t, d in sorted(part, key=lambda p: -p[1])[:6]],
                               recentres=len(own), longest_recentre_ms=round(max(own or [0]), 1))
        unreal.log('TOUR %s %s' % (name, C.results[name]))
        C.save()

    yield 12.0
    comp.teleport_to_direction(planet.find_biome('Forest').normal())
    yield 25.0
    if 'stand' in PARTS:
        t = begin(); yield 15.0; note('stand', t)
    for name in ('walk', 'run'):
        if name in PARTS:
            pushing[0] = name; yield 2.0
            t = begin(); yield 30.0; note(name, t)
            pushing[0] = None; yield 1.0
    craft = lambda kind: next(v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == kind)
    comp.respawn(); yield 20.0
    if 'drive' in PARTS:
        road = next(v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft))
        comp.enter_vehicle(road); yield 2.0
        pushing[0] = road; yield 4.0
        t = begin(); yield 45.0; note('drive', t, car=road.get_class().get_name())
        pushing[0] = None
        comp.exit_vehicle(); yield 2.0
        comp.respawn(); yield 20.0
    if 'flight' in PARTS:
        plane = craft('PLANE')
        comp.enter_vehicle(plane); yield 2.0
        hook = C.autopilot_on(plane, planet); yield 25.0
        t = begin(); yield 60.0
        note('flight', t, speed_ms=round(plane.get_velocity().length() / 100.0))
        C.autopilot_off(hook); unreal.PlanetInput.clear_simulation()
        comp.respawn(); yield 20.0
    if 'orbit' in PARTS:
        ship = craft('HYBRID')
        comp.enter_vehicle(ship); yield 2.0
        sim(V(0, 0), True, False, False, False, False)
        nosed = False
        height = lambda: (planet.altitude_at(ship.get_actor_location()) - planet.ground_at(ship.get_actor_location())) / 1.0e5
        t = begin()
        while height() < 20.0 and time.perf_counter() - t < 200.0:
            if ship.is_cosmic():
                # Six axes from here: nose up once, then straight ahead.
                if not nosed:
                    nosed = True
                    sim(V(0, 0), False, False, False, False, False)
                    unreal.PlanetInput.simulate_turn(0.0, 1.0, 0.0); yield 1.4
                    unreal.PlanetInput.simulate_turn(0.0, 0.0, 0.0)
                sim(V(0.65, 0), False, False, False, False, False)
            yield 0.2
        note('climb', t, km=round(height(), 1))
        sim(V(0, 0), False, False, False, False, False); yield 3.0
        t = begin(); yield 10.0; note('orbit', t)
        comp.exit_vehicle(); yield 3.0
        t = begin(); yield 10.0; note('weightless', t)
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1'); yield 2.0
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
