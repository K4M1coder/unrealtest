"""The sky from the ground to space without a cut (T247), then the shadow of the middle and high clouds and what it costs.
Run: sh Scripts/agent/sky_climb.sh -> pictures in Saved/Screenshots, Saved/climbsky_10000000.json. PLACE, PARTS (climb,shadow,cost), SHOTS."""
import csv, glob, math, os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 12.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    parts = os.environ.get('PARTS', 'climb,shadow,cost').split(',')
    run('planet.Weather 0')
    comp.teleport_to_direction(planet.find_biome(os.environ.get('PLACE', 'Grassland')).normal()); yield 14.0
    p = pawn.get_actor_location()
    eye = unreal.PlanetInput.spawn_test_wall(w, p, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    C.hide_body(pawn, True)
    pc.set_view_target_with_blend(eye, 0.0)

    M = unreal.MathLibrary
    # Kept in the space of the planet: it turns under the player when the world is brought back around the view.
    stood = M.inverse_transform_location(planet.get_actor_transform(), p)
    north = M.inverse_transform_direction(planet.get_actor_transform(), unreal.Vector(1, 0, 0))

    def view(up_m, pitch, yaw):
        here = planet.get_actor_transform()
        up = M.transform_direction(here, stood.normal())
        ahead = M.rotate_angle_axis(M.transform_direction(here, north), yaw, up)
        ahead = (ahead * math.cos(math.radians(pitch)) + up * math.sin(math.radians(pitch))).normal()
        eye.set_actor_location_and_rotation(M.transform_location(here, stood) + up * (up_m * 100.0), M.make_rot_from_xz(ahead, up), False, True)
        if pc.get_view_target() != eye:
            C.results['lost_view'] = C.results.get('lost_view', 0) + 1
            pc.set_view_target_with_blend(eye, 0.0)

    if 'shadow' in parts:
        run('planet.CloudsMiddle 0.6')
        for up_m, pitch, yaw in ((3.0, 3.0, 0.0), (500.0, -25.0, 0.0), (1300.0, -40.0, 90.0)):
            view(up_m, pitch, yaw); yield 8.0
            for on in (1, 0):
                run('planet.CloudsShadow %d' % on); yield 1.5
                run('HighResShot 1'); yield 1.5
        run('planet.CloudsShadow 1'); run('planet.CloudsMiddle -1')
    if 'cost' in parts:
        folder = os.path.join(unreal.Paths.project_saved_dir(), 'Profiling', 'CSV', '*.csv')
        view(500.0, -25.0, 0.0); yield 5.0
        before = set(glob.glob(folder))
        run('csvprofile start')
        base, spans = len(C.frames), []
        for _ in range(4):
            for on in (1, 0):
                run('planet.CloudsShadow %d' % on); yield 0.8
                first = len(C.frames) - base
                yield 2.0
                spans.append((on, first, len(C.frames) - base))
        run('csvprofile stop'); run('planet.CloudsShadow 1')
        size = -1
        for _ in range(20):
            yield 1.0
            made = set(glob.glob(folder)) - before
            now = os.path.getsize(next(iter(made))) if made else -1
            if now > 0 and now == size:
                break
            size = now
        with open(next(iter(made)), encoding='utf-8-sig', errors='replace') as stream:
            rows = [row for row in csv.DictReader(stream) if (row.get('FrameTime') or '').replace('.', '', 1).isdigit()]
        for key in ('FrameTime', 'GPUTime'):
            C.results[key] = {'on' if on else 'off': [round(statistics.median(float(r[key] or 0) for r in rows[a + 8:b - 8]), 2) for n, a, b in spans if n == on] for on in (1, 0)}
        C.save()
    if 'climb' in parts:
        # From the eyes of a man to TOP metres (40 km, 400 with TOP=400000), each second a constant share higher; the view goes down with the horizon.
        shots, C.results['climb_m'] = int(os.environ.get('SHOTS', '20')), []
        top = float(os.environ.get('TOP', '40000'))
        view(2.0, 6.0, 0.0); yield 8.0
        for k in range(shots):
            for part in range(60):
                t = (k + part / 60.0) / shots
                up_m = 2.0 * (top / 2.0) ** t
                dip = math.degrees(math.acos(1.0 / (1.0 + up_m * 100.0 / C.RADIUS)))
                view(up_m, 6.0 - dip, 0.0)
                yield 0.04
            C.results['climb_m'].append(round(up_m))
            run('HighResShot 1')
        yield 2.0
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
