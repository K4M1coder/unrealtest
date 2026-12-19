"""E2/E3 understood: where the frame time goes (game thread, render thread, GPU) in the forest on foot and in a plane flight,
at the radius of PERF_RADIUS, with the CSV profiler. Run: sh Scripts/agent/perf_unit.sh [radius_cm] -> Saved/unit_<radius>.json"""
import csv, glob, os, sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C


def summary(path):
    with open(path, encoding='utf-8-sig', errors='replace') as stream:
        rows = list(csv.DictReader(stream))
    out = {}
    for key in ('FrameTime', 'GameThreadTime', 'RenderThreadTime', 'GPUTime', 'RHIThreadTime'):
        values = []
        for r in rows:
            try:
                values.append(float(r[key]))
            except (TypeError, ValueError, KeyError):
                pass    # the header repeated at the end, the metadata
        values.sort()
        if values:
            if key == 'FrameTime':
                out['frames'] = len(values)
                out['over50'] = sum(ms > 50 for ms in values)
            out[key] = {'mean_ms': round(sum(values) / len(values), 2), 'p99_ms': round(values[int(len(values) * 0.99)], 2)}
    return out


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
    cmd = lambda c: unreal.SystemLibrary.execute_console_command(w, c)

    def capture(label, seconds):
        pattern = os.path.join(unreal.Paths.project_saved_dir(), 'Profiling', 'CSV', '*.csv')
        before = set(glob.glob(pattern))
        cmd('csvprofile start')
        samples = []
        expected = plane if label == 'plane' else pawn
        camera = unreal.GameplayStatics.get_player_camera_manager(w, 0)
        for _ in range(int(seconds)):
            yield 1.0
            actor = pc.get_controlled_pawn()
            if actor != expected:
                raise RuntimeError(label + ': unexpected controlled pawn')
            loc = actor.get_actor_location()
            alt = planet.altitude_at(loc)
            samples.append(dict(alt_m=round(alt / 100, 2),
                                clearance_m=round((alt - planet.ground_at(loc)) / 100, 2),
                                speed_m_s=round(actor.get_velocity().length() / 100, 2),
                                camera_alt_m=round(planet.altitude_at(camera.get_camera_location()) / 100, 2)))
        cmd('csvprofile stop')
        previous = None
        for _ in range(30):
            yield 1.0
            files = set(glob.glob(pattern)) - before
            if len(files) > 1:
                raise RuntimeError(label + ': ambiguous CSV capture')
            if not files:
                continue
            path = next(iter(files))
            stamp = (path, os.path.getsize(path), os.path.getmtime(path))
            if stamp == previous and stamp[1]:
                data = summary(path)
                if 'FrameTime' in data:
                    C.results[label] = dict(data, csv_file=os.path.basename(path),
                                            controlled=expected.get_name(), samples=samples)
                    break
            previous = stamp
        else:
            raise RuntimeError(label + ': no fresh stable CSV with FrameTime')
        C.save()

    comp.teleport_to_direction(planet.find_biome('forest').normal())
    yield 14.0
    C.walking[0] = pawn
    yield 4.0
    yield from capture('forest', 20.0)
    C.walking[0] = None
    comp.respawn()
    yield 6.0
    comp.set_orbit_view(True)
    yield 5.0
    yield from capture('orbit_view', 20.0)
    comp.set_orbit_view(False)
    yield 3.0
    comp.enter_vehicle(plane)
    yield 2.0
    sim(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 6.0
    sim(unreal.Vector2D(1, 0), True, False, True, False, False)
    yield 6.0
    sim(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 4.0
    yield from capture('plane', 20.0)
    unreal.PlanetInput.clear_simulation()
    C.results['complete'] = True
    C.save()
    cmd('quit')


C.start(scenario)
