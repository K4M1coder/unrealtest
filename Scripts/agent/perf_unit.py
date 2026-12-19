"""E2/E3 understood: where the frame time goes (game thread, render thread, GPU) in the forest on foot and in a plane flight,
at the radius of PERF_RADIUS, with the CSV profiler. Run: sh Scripts/agent/perf_unit.sh [radius_cm] -> Saved/unit_<radius>.json"""
import csv, glob, os, sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C


def summary(path):
    rows = list(csv.DictReader(open(path, encoding='utf-8', errors='replace')))
    out = {'frames': len(rows)}
    for key in ('FrameTime', 'GameThreadTime', 'RenderThreadTime', 'GPUTime', 'RHIThreadTime'):
        values = []
        for r in rows:
            try:
                values.append(float(r[key]))
            except (TypeError, ValueError, KeyError):
                pass    # the header repeated at the end, the metadata
        values.sort()
        if values:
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
        cmd('csvprofile start')
        yield seconds
        cmd('csvprofile stop')
        yield 3.0
        files = sorted(glob.glob('H:/ue5.8/CodexMCPTest/Saved/Profiling/CSV/*.csv'), key=os.path.getmtime)
        C.results[label] = summary(files[-1]) if files else {'error': 'no csv'}
        C.save()

    comp.teleport_to_direction(planet.find_biome('forest').normal())
    yield 14.0
    C.walking[0] = pawn
    yield 4.0
    yield from capture('forest', 20.0)
    C.walking[0] = None
    comp.respawn()
    yield 6.0
    comp.enter_vehicle(plane)
    yield 2.0
    sim(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 6.0
    sim(unreal.Vector2D(1, 0), True, False, True, False, False)
    yield 6.0
    sim(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 4.0
    yield from capture('plane', 20.0)
    C.save()
    cmd('quit')


C.start(scenario)
