"""The fleet (D10): boards each machine, drives it, looks at it from outside and from the driver's eyes, gets out. Figures in
Saved/fleet_<r>.json, pictures in Saved/Screenshots (NO_SHOTS=1: none). ONLY=BICYCLE keeps one. Run: sh Scripts/agent/fleet_look.sh"""
import math, os, sys, time
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    sim = unreal.PlanetInput.simulate
    yield 15.0
    run('planet.Weather 0')

    def shot():
        if not os.environ.get('NO_SHOTS'):
            run('HighResShot 1')

    fleet = [v for v in planet.get_vehicle_pawns()]
    C.results['parked'] = [(v.get_editor_property('kind').name if isinstance(v, unreal.PlanetCraft) else v.get_class().get_name()) +
                           ' %.0f m' % ((v.get_actor_location() - pawn.get_actor_location()).length() / 100.0) for v in fleet]
    C.results['runs'] = runs = []
    for kind in ('BICYCLE', 'MOTORBIKE', 'CAR', 'HELICOPTER', 'SUBMARINE'):
        if os.environ.get('ONLY') and os.environ['ONLY'] != kind:
            continue
        craft = next((v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == kind), None)
        row = {'kind': kind, 'found': craft is not None}
        runs.append(row)
        if not craft:
            continue
        if kind in ('BICYCLE', 'MOTORBIKE', 'CAR'):
            # Away from the river.
            turn = craft.get_actor_rotation()
            craft.set_actor_rotation(unreal.Rotator(roll=turn.roll, pitch=turn.pitch, yaw=turn.yaw + float(os.environ.get('YAW', '150'))), True)
        row['boarded'] = comp.enter_vehicle(craft)
        yield 5.0
        row['seen'] = not pawn.get_editor_property('hidden')
        shot()
        yield 1.0
        start = craft.get_actor_location()
        z0 = planet.altitude_at(start)
        high = [0.0, 0.0, 0.0, z0, z0]

        def watch(dt):
            high[0] = max(high[0], craft.get_velocity().length())
            high[1] = max(high[1], abs(craft.get_actor_rotation().roll))
            at = planet.altitude_at(craft.get_actor_location())
            high[3], high[4] = min(high[3], at), max(high[4], at)
            high[2] = max(high[2], abs(at - planet.ground_at(craft.get_actor_location()))) if kind in ('BICYCLE', 'MOTORBIKE', 'CAR') else 0.0
        C.hooks.append(watch)
        t0 = time.perf_counter()
        up, down = kind == 'HELICOPTER', kind == 'SUBMARINE'
        sim(V(0.0 if up else 1.0, 0), up, down, False, False, False)
        yield 5.0
        sim(V(1.0, 0.0), False, False, False, False, False)
        yield 5.0
        sim(V(1.0, 0.7), False, False, False, False, False)
        yield 1.5
        shot()
        yield 1.0
        sim(V(1.0, 0.0), False, False, False, False, False)
        craft.set_inside(True)
        yield 1.5
        shot()
        yield 1.0
        craft.set_inside(False)
        sim(V(1.0, 0.0), False, False, True, False, False)
        yield 4.0
        sim(V(-1.0, 0.0), False, up, False, False, False)
        yield 3.0
        sim(V(0.0, 0.0), down, up, False, False, False)
        yield 5.0 if not up else 14.0
        sim(V(0.0, 0.0), False, False, False, False, False)
        yield 1.0
        C.hooks.remove(watch)
        dts = sorted(dt * 1000.0 for t, dt in C.frames if t >= t0)
        row.update(top_km_h=round(high[0] * 0.036), lean_deg=round(high[1], 1), off_ground_cm=round(high[2]), lowest_m=round(high[3] / 100.0, 1), highest_m=round(high[4] / 100.0, 1),
                   went_m=round((craft.get_actor_location() - start).length() / 100.0), median_ms=round(dts[len(dts) // 2], 1), p99_ms=round(dts[int(len(dts) * 0.99)], 1))
        comp.exit_vehicle()
        yield 3.0
        row['on_foot'] = pc.get_controlled_pawn() == pawn
        shot()
        yield 1.5
        C.save()
    unreal.PlanetInput.clear_simulation()
    C.save()
    run('quit')


C.start(scenario)
