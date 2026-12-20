"""E2, E3, E4 in one run: standing, walking and running in a forest, plane at full speed, hybrid to orbit, weightless.
For each part: median, p99, worst frames with the time they came at, longest recentring.
Run: sh Scripts/agent/perf_tour.sh [-PlanetQuality=0..2]   -> Saved/tour_10000000.json"""
import os, sys, time
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

V = unreal.Vector2D
PARTS = os.environ.get('PARTS', 'stand,walk,run,flight,orbit').split(',')


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    sim = unreal.PlanetInput.simulate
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
        C.results[name] = dict(more, frames=len(dts), median_ms=round(dts[len(dts) // 2], 1), p99_ms=round(dts[int(len(dts) * .99)], 1),
                               over_50=sum(d > 50 for d in dts), worst=[(round(t, 1), round(d)) for t, d in sorted(part, key=lambda p: -p[1])[:6]],
                               recentres=len(own), longest_recentre_ms=round(max(own or [0]), 1))
        unreal.log('TOUR %s %s' % (name, C.results[name]))
        C.save()

    yield 12.0
    comp.teleport_to_direction(planet.find_biome('Forest').normal())
    yield 25.0
    if 'stand' in PARTS:
        t = time.perf_counter(); yield 15.0; note('stand', t)
    for name, fast in (('walk', False), ('run', True)):
        if name in PARTS:
            sim(V(1, 0), False, False, fast, False, False); yield 2.0
            t = time.perf_counter(); yield 30.0; note(name, t)
            sim(V(0, 0), False, False, False, False, False); yield 1.0
    craft = lambda kind: next(v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == kind)
    comp.respawn(); yield 20.0
    if 'flight' in PARTS:
        plane = craft('PLANE')
        comp.enter_vehicle(plane); yield 2.0
        hook = C.autopilot_on(plane, planet); yield 25.0
        t = time.perf_counter(); yield 60.0
        note('flight', t, speed_ms=round(plane.get_velocity().length() / 100.0))
        C.autopilot_off(hook); unreal.PlanetInput.clear_simulation()
        comp.respawn(); yield 20.0
    if 'orbit' in PARTS:
        ship = craft('HYBRID')
        comp.enter_vehicle(ship); yield 2.0
        sim(V(0, 0), False, False, False, False, True); yield 0.2
        sim(V(0.3, 0), True, False, False, False, False)
        height = lambda: (planet.altitude_at(ship.get_actor_location()) - planet.ground_at(ship.get_actor_location())) / 1.0e5
        t = time.perf_counter()
        while height() < 20.0 and time.perf_counter() - t < 200.0:
            yield 0.2
        note('climb', t, km=round(height(), 1))
        sim(V(0, 0), False, False, False, False, False); yield 3.0
        t = time.perf_counter(); yield 10.0; note('orbit', t)
        comp.exit_vehicle(); yield 3.0
        t = time.perf_counter(); yield 10.0; note('weightless', t)
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1'); yield 2.0
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
