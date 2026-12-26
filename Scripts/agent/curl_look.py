"""The breaking waves (T293): from the edge of the water, from the water and from above, with and without their skins, and what they cost.
Run: sh Scripts/agent/curl_look.sh -> Saved/Screenshots and Saved/curl_<radius>.json. VIEWS picks among edge, wade, high, close, cost."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    comp.teleport_to_direction(planet.find_biome('water:shore').normal())
    run('planet.Weather 0')
    yield 15.0
    here = pawn.get_actor_location()
    way = lambda deg: unreal.Vector(math.cos(math.radians(deg)), math.sin(math.radians(deg)), 0)
    found = None
    for metres in range(2, 600, 4):
        for deg in range(0, 360, 10):
            at = here + way(deg) * (metres * 100.0)
            if planet.ground_at(at) < -30.0 and all(planet.ground_at(at + way(deg) * more) < -80.0 for more in (3000.0, 8000.0, 20000.0)):
                found = (deg, metres); break
        if found: break
    C.results['shore'] = found
    deg, metres = found
    edge = here + way(deg) * (metres * 100.0)
    eye = unreal.PlanetInput.spawn_test_wall(w, here, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    C.hide_body(pawn, True)
    run('DisableAllScreenMessages')
    curl = lambda: pawn.get_component_by_class(unreal.PlanetCurl)

    def put(at, up, yaw, pitch):
        level = max(planet.sea_height_at(at), planet.ground_at(at)) - planet.altitude_at(at)
        eye.set_actor_location_and_rotation(at + unreal.Vector(0, 0, level + up), unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw), False, True)
        pc.set_view_target_with_blend(eye, 0.0)

    def note(name):
        s = curl().get_state()
        C.results.setdefault('states', []).append([name, round(s.x), round(s.y), round(s.z), round(s.w, 2)])

    yield 5.0
    sea = curl().get_sea()
    C.results['sea'] = [round(v, 3) for v in (sea.x, sea.y, sea.z, sea.w)]
    wanted = os.environ.get('VIEWS', 'edge,wade,high,close,cost').split(',')
    side = way(deg + 90.0)
    views = {'edge': (edge - way(deg) * 200.0, 170.0, deg + 48.0, -7.0, 8), 'wade': (edge + way(deg) * 950.0, 110.0, deg + 100.0, -4.0, 12),
             'high': (edge - way(deg) * 1500.0, 1100.0, deg + 30.0, -24.0, 4)}
    for name in ('edge', 'wade', 'high'):
        if name not in wanted: continue
        at, up, yaw, pitch, shots = views[name]
        put(at, up, yaw, pitch)
        yield 8.0
        for _ in range(shots):
            run('Shot'); note(name); yield 0.4
    run('r.MotionBlurQuality 0')
    if 'close' in wanted:
        run('r.MotionBlurQuality 0')
        # Beside a lip in the air, along the crest: the hollow shows.
        put(edge, 200.0, deg, -5.0)
        yield 6.0
        for _ in range(6):
            for _ in range(200):
                lip = curl().get_lip()
                if lip.length() > 1.0: break
                yield 0.05
            put(lip - side * 330.0 - way(deg) * 160.0, 50.0, deg + 70.0, -2.0)
            yield 0.25
            run('Shot'); note('close'); yield 0.8
    if 'cost' in wanted:
        for name in ('edge',):
            at, up, yaw, pitch, _ = views[name]
            put(at, up, yaw, pitch)
        for value in (0, 1, 0, 1):
            run('planet.Curls %d' % value)
            yield 4.0
            spent, frames, began = 0.0, 0, unreal.GameplayStatics.get_real_time_seconds(w)
            for _ in range(240):
                spent += curl().get_state().w; frames += 1
                yield 0.0
            took = unreal.GameplayStatics.get_real_time_seconds(w) - began
            C.results.setdefault('cost', []).append([value, round(1000.0 * took / frames, 2), round(spent / frames, 3)])
    C.save()
    run('quit')


C.start(scenario)
