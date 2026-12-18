"""E5: a long session in a standalone game at 100 km: walks in several biomes, teleports, plane flights, vehicle in and out.
Every minute it logs the frame times and the planet's state; the process then quits by itself. Judge: exit code 0,
Saved/Logs/*.result.json, ue_log_digest.py on the log. Run: sh Scripts/agent/perf_soak.sh [radius_cm] [seconds]"""
import os, random
import unreal
import sys
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

TOTAL = float(os.environ.get('PERF_SECONDS', '900'))
BIOMES = ['forest', 'desert', 'snow', 'beach', 'grassland', 'rock', 'tropicalforest', 'savanna']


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
    sim = unreal.PlanetInput.simulate
    minutes = []
    clock = {'t': 0.0, 'mark': 0.0, 'frames': 0}
    state = {'flying': False}

    def tick(dt):
        clock['t'] += dt
        if state['flying']:
            loc = plane.get_actor_location()
            ahead = loc + plane.get_actor_forward_vector() * 400000.0
            alt = planet.altitude_at(loc)
            target = max(planet.ground_at(ahead), planet.ground_at(loc), 0.0) + 50000.0
            sim(unreal.Vector2D(1, 0), alt < max(target, 100000.0), alt > target + 40000.0, True, False, False)
        if clock['t'] - clock['mark'] >= 60.0:
            clock['mark'] = clock['t']
            recent = [f[1] for f in C.frames[-1800:]]
            loc = pawn.get_actor_location()
            minutes.append({'t': round(clock['t']), 'max_ms': round(1000 * max(recent), 1) if recent else None,
                            'tiles': planet.get_tile_count(), 'instances': planet.get_instance_count(),
                            'recentres': planet.get_recenter_count(), 'alt_m': round(planet.altitude_at(loc) / 100.0)})
            unreal.log('SOAK ' + str(minutes[-1]))
            C.results['minutes'] = minutes
            C.save()
    C.hooks.append(tick)
    rng = random.Random(5)
    comp.respawn()
    yield 8.0
    step = 0
    while clock['t'] < TOTAL:
        name = BIOMES[step % len(BIOMES)]
        step += 1
        d = planet.find_biome(name)
        if d.length() > 0.5:
            comp.teleport_to_direction(d.normal())
            yield 10.0
        C.walking[0] = pawn
        for _ in range(4):
            pawn.get_controller().set_control_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=rng.uniform(0, 360)))
            yield 7.0
        C.walking[0] = None
        if step % 3 == 0 and clock['t'] < TOTAL - 150:
            comp.respawn()
            yield 6.0
            comp.enter_vehicle(plane)
            yield 2.0
            sim(unreal.Vector2D(1, 0), False, False, True, False, False)
            yield 6.0
            sim(unreal.Vector2D(1, 0), True, False, True, False, False)
            yield 6.0
            state['flying'] = True
            yield 60.0
            state['flying'] = False
            sim(unreal.Vector2D(0, 0), False, False, False, False, False)
            unreal.PlanetInput.clear_simulation()
            comp.exit_vehicle()
            yield 3.0
    C.results['done_s'] = round(clock['t'])
    C.results['max_frame_ms'] = round(1000 * max(f[1] for f in C.frames), 1)
    C.results['frames'] = len(C.frames)
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
