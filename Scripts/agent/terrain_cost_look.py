"""T032: what the traced ground relief costs. The same close view of bare ground, relief off and on in turn.

One CSV capture covers the series; the passes of the graphics card are read frame by frame. Alternating pairs cancel
the slow drift of the run. AgentMode: read the difference, not the frame rate. COST_SITE=Volcanic: elsewhere than the forest.
COST_CVAR=planet.Parting:2 compares another switch (0 against 2), with the plants shown."""
import csv
import glob
import os
import statistics
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C

PAIRS = 6
SWITCH, ON = (os.environ.get('COST_CVAR') or 'planet.Relief:1').split(':')


def scenario():
    yield 10.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    for command in ('planet.Sun 0', 'planet.Water 0', 'planet.Weather 0', 'planet.SnowCover 0',
                    'ShowFlag.InstancedStaticMeshes %d' % ('COST_CVAR' in os.environ)):
        run(command)
    pawn.get_component_by_class(unreal.PlanetCharacterComponent).teleport_to_direction(planet.find_biome(os.environ.get('COST_SITE', 'Forest')).normal())
    yield 12.0
    p = pawn.get_actor_location()
    up = (p - planet.get_actor_location()).normal()
    ground = p + up * (planet.ground_at(p) - planet.altitude_at(p))
    camera = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft)
                  and v.get_editor_property('kind').name == 'PLANE')
    arm = camera.get_component_by_class(unreal.SpringArmComponent)
    for key, value in (('target_arm_length', 0.0), ('do_collision_test', False),
                       ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                       ('socket_offset', unreal.Vector()), ('target_offset', unreal.Vector())):
        arm.set_editor_property(key, value)
    camera.set_actor_enable_collision(False)
    camera.set_actor_hidden_in_game(True)
    pawn.set_actor_hidden_in_game(True)
    rot = unreal.Rotator(pitch=-15 if 'COST_CVAR' in os.environ else -50, yaw=15, roll=0)
    camera.set_actor_location_and_rotation(ground + up * 160.0, rot, False, True)
    arm.set_world_rotation(rot, False, True)
    pc.set_view_target_with_blend(camera, 0.0)
    yield 5.0
    here = unreal.GameplayStatics.get_player_camera_manager(w, 0).get_camera_location()
    C.results['height_m'] = round((planet.altitude_at(here) - planet.ground_at(here)) / 100, 2)
    for relief in (0, 1):
        run('%s %d' % (SWITCH, relief * int(ON)))
        yield 1.5
        run('Shot')
        yield 1.0
    folder = os.path.join(unreal.Paths.project_saved_dir(), 'Profiling', 'CSV', '*.csv')
    before = set(glob.glob(folder))
    run('r.GPUCsvStatsEnabled 1')
    yield 1.0
    run('csvprofile start')
    base = len(C.frames)
    spans = []
    for pair in range(PAIRS):
        for relief in ((0, 1) if pair % 2 else (1, 0)):
            run('%s %d' % (SWITCH, relief * int(ON)))
            yield 0.6
            first = len(C.frames) - base
            yield 1.8
            spans.append((pair, relief, first, len(C.frames) - base))
    run('csvprofile stop')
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
    # The two counts may differ by a few frames: the ends of each span are left out.
    C.results.update(frames=len(rows), counted=len(C.frames) - base, cost={})
    for key in ('GPU/Basepass', 'GPUTime') + (('GPU/ShadowDepths', 'GameThreadTime') if 'COST_CVAR' in os.environ else ()):
        if key not in rows[0]:
            continue
        table = {}
        for pair, relief, first, last in spans:
            table[pair, relief] = statistics.median(float(row[key]) for row in rows[first + 8:last - 8])
        deltas = [table[p, 1] - table[p, 0] for p in range(PAIRS)]
        C.results['cost'][key] = dict(off_ms=round(statistics.median(table[p, 0] for p in range(PAIRS)), 3),
                                      delta_ms=round(statistics.median(deltas), 3), deltas=[round(d, 3) for d in deltas])
    C.save()
    run('quit')


C.start(scenario)
