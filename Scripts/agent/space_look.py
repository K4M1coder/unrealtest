"""Trip to the moon (G21, G23, D11): the hybrid sets its course (key G), takes off by itself, goes to the moon, the pilot lands it,
gets out and walks, then flies back home. Records distances, frame times, passages from one body to the other and the greatest jump of
the picture at that moment. Run: sh Scripts/agent/space_look.sh; pictures in Saved/Screenshots, figures in Saved/space_<r>.json."""
import math, os, sys, time
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D


def stats(since):
    dts = sorted(dt * 1000.0 for t, dt in C.frames if t >= since)
    return {'frames': len(dts), 'median_ms': round(dts[len(dts) // 2], 1), 'p99_ms': round(dts[min(len(dts) - 1, int(len(dts) * 0.99))], 1), 'max_ms': round(dts[-1], 1)} if dts else {}


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    space = planet.get_editor_property('systems')
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    sim = unreal.PlanetInput.simulate
    yield 15.0
    home = space.get_home()
    names = [space.get_body_name(i) for i in range(space.get_body_count())]
    C.results['bodies'] = [{'name': n, 'kind': space.get_body_kind(i), 'radius_km': round(space.get_body_radius(i) / 1e5, 1),
                            'away_km': round(space.get_body_centre(i).distance(space.get_body_centre(0)) / 1e5)} for i, n in enumerate(names)]
    moon = home + 1
    C.results['ready'] = [space.is_ready(i) for i in range(len(names))]
    C.results['shots'] = shots = []
    C.save()

    def shot(name):
        if not os.environ.get('NO_SHOTS'):
            run('HighResShot 1')
        shots.append(name)

    def look_at(body, craft=None):
        eye = unreal.GameplayStatics.get_player_camera_manager(w, 0).get_camera_location()
        rot = unreal.MathLibrary.make_rot_from_x((space.get_body_centre(body) - eye).normal())
        pc.set_control_rotation(rot)

    shot('start')
    yield 2.0
    look_at(moon)
    yield 2.0
    shot('moon from home')
    yield 2.0
    craft = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'HYBRID')
    track = []
    C.results['track'] = track
    began = time.perf_counter()
    last = [None, None, 0.0]

    def watch(dt):
        # How far the nose and the sun turn in the picture from one frame to the next, at a passage.
        sun = space.get_sun_direction()
        nose = craft.get_actor_forward_vector()
        angle = nose.dot(sun)
        if last[0] is not None and space.get_reference() != last[1]:
            C.results.setdefault('passage_jumps', []).append({'to': names[space.get_reference()], 'nose_to_sun_deg': round(abs(math.degrees(math.acos(max(-1, min(1, angle))) - math.acos(max(-1, min(1, last[0]))))), 3)})
        last[0], last[1] = angle, space.get_reference()
    C.hooks.append(watch)

    def note():
        names = [space.get_body_name(i) for i in range(space.get_body_count())]
        at = craft.get_actor_location()
        track.append({'t': round(time.perf_counter() - began, 1), 'ref': names[space.get_reference()], 'alt_km': round(planet.altitude_at(at) / 1e5, 1),
                      'speed_km_s': round(craft.get_velocity().length() / 1e5, 1), 'cosmic': craft.is_cosmic(), 'tiles': planet.get_tile_count()})

    def travel(to, limit, marks):
        names = [space.get_body_name(i) for i in range(space.get_body_count())]
        craft.set_course(to)
        t0 = time.perf_counter()
        k = 0
        while time.perf_counter() - t0 < limit:
            yield 0.5
            k += 1
            if k % 4 == 0:
                note()
            if marks and time.perf_counter() - t0 > marks[0][0]:
                shot(marks.pop(0)[1])
            if craft.get_course() == -1:
                break
        note()
        C.results.setdefault('trips', []).append(dict(stats(t0), to=names[to], seconds=round(time.perf_counter() - t0, 1), reference=names[space.get_reference()]))
        C.save()

    def land(limit):
        t0 = time.perf_counter()
        n = 0
        while time.perf_counter() - t0 < limit:
            at = craft.get_actor_location()
            agl = planet.altitude_at(at) - planet.ground_at(at)
            # Straight down, slower near the ground.
            sim(V(0.0, 0), False, agl > 3000.0 or n % 2 == 0, False, False, False)
            n += 1
            if agl < 400.0:
                break
            yield 0.1
        sim(V(0, 0), False, False, False, False, False)
        note()
        C.results.setdefault('landings', []).append(dict(stats(t0), seconds=round(time.perf_counter() - t0, 1), agl_m=round(agl / 100.0, 1)))
        C.save()

    comp.enter_vehicle(craft)
    yield 3.0
    if os.environ.get('STAR'):
        # Another star: up, a leap, and down on the mildest planet there.
        sim(V(0, 0), False, False, False, False, True)
        yield 0.2
        t0 = time.perf_counter()
        while not craft.is_cosmic() and time.perf_counter() - t0 < 60.0:
            sim(V(0, 0), True, False, False, False, False)
            yield 0.2
        sim(V(0, 0), False, False, False, False, False)
        unreal.PlanetInput.simulate_turn(0.0, 1.0, 0.0)   # nose up
        yield 1.6
        unreal.PlanetInput.simulate_turn(0.0, 0.0, 0.0)
        sim(V(1, 0), False, False, True, False, False)
        yield 12.0
        sim(V(0, 0), False, False, False, False, False)
        yield 2.0
        shot('stars')
        yield 2.0
        n = int(os.environ['STAR'])
        C.results['star'] = {'name': space.get_star_name(n), 'million_km': round(space.get_star_distance(n)), 'in_sky': space.get_star_count()}
        t0 = time.perf_counter()
        C.results['leap_accepted'] = space.leap(n)
        yield 3.0
        shot('leap')
        while space.is_leaping() and time.perf_counter() - t0 < 60.0:
            yield 0.1
        C.results['leap'] = dict(stats(t0), seconds=round(time.perf_counter() - t0, 1))
        yield 1.0
        shot('arrived')
        names = [space.get_body_name(i) for i in range(space.get_body_count())]
        C.results['new_bodies'] = [n + ', ' + space.get_body_kind(i) + ', %.0f km' % (space.get_body_radius(i) / 1e5) for i, n in enumerate(names)]
        yield 2.0
        goal = space.get_home()
        yield from travel(goal, 200.0, [(6.0, 'approach'), (16.0, 'near')])
        shot('above')
        yield from land(90.0)
        yield 5.0
        comp.exit_vehicle()
        yield 4.0
        shot('on another world')
        yield 3.0
        sun = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight)
        C.results['light'] = [{'up': round(-s.get_actor_forward_vector().z, 3), 'lux': round(s.light_component.intensity, 3)} for s in sun]
        run('planet.Weather 0')
        yield 12.0
        shot('clear')
        yield 2.0
        C.results['passages'] = space.get_passages()
        C.save()
        unreal.PlanetInput.clear_simulation()
        run('quit')
        return
    yield from travel(moon, 200.0, [(8.0, 'climb'), (20.0, 'leaving'), (40.0, 'on the way'), (60.0, 'near')])
    shot('above the moon')
    yield 2.0
    yield from land(90.0)
    yield 5.0
    shot('landed, in the ship')
    yield 2.0
    comp.exit_vehicle()
    yield 4.0
    shot('on the moon')
    yield 2.0
    C.results['gravity'] = round(planet.get_gravity_share(), 3)
    # A jump: how high with that weight.
    z0 = pawn.get_actor_location().z
    top = [z0]
    peak = lambda dt: top.__setitem__(0, max(top[0], pawn.get_actor_location().z))
    C.hooks.append(peak)
    pawn.jump()
    yield 6.0
    C.hooks.remove(peak)
    C.results['jump_m'] = round((top[0] - z0) / 100.0, 2)
    start = pawn.get_actor_location()
    C.walking[0] = pawn
    yield 8.0
    C.walking[0] = None
    C.results['walked_m'] = round((pawn.get_actor_location() - start).length() / 100.0, 1)
    look_at(home)
    yield 2.0
    shot('home from the moon')
    yield 2.0
    C.save()
    if not os.environ.get('ONE_WAY'):
        comp.enter_vehicle(craft)
        yield 3.0
        C.results['boarded_again'] = pc.get_controlled_pawn() == craft
        yield from travel(home, 200.0, [(20.0, 'back')])
        shot('above home')
        yield 2.0
        yield from land(120.0)
        yield 6.0
        shot('home again')
        yield 2.0
        C.results['vehicles_home'] = len(planet.get_vehicle_pawns())
    C.results['passages'] = space.get_passages()
    C.results['longest_passage_ms'] = round(space.get_longest_passage_ms(), 1)
    unreal.PlanetInput.clear_simulation()
    C.save()
    run('quit')


C.start(scenario)
