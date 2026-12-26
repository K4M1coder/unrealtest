"""Measure short walks at biome lookup locations in a standalone game.

Run with AgentMode and bounded timeouts. Set PERF_NAME to a fresh name so the
shared harness writes a new Saved/<name>_<radius>.json. Frame times measured in
AgentMode include its off-screen rendering overhead; do not compare them to an
on-screen 60 fps budget without a separate calibrated run.
"""
import math
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals()
                else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

BIOMES = ('Forest', 'Desert', 'Snow', 'Beach', 'Grassland', 'Rock',
          'TropicalForest', 'Savanna', 'Glacier', 'Marsh', 'MountainForest',
          'HighPlains', 'Volcanic')


def scenario():
    yield 3.0
    w = C.world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    planet.set_editor_property('radius', C.RADIUS)
    C.results.update({'method': 'biome lookup, teleport, 12 s settling, 3 s warmup, 20 s walk',
                      'agent_mode': True, 'locations': {}})
    C.save()
    yield 12.0
    for name in BIOMES:
        direction = planet.find_biome(name)
        if direction.length() < 0.5:
            C.results['locations'][name] = {'error': 'lookup returned no direction'}
            C.save()
            continue
        comp.teleport_to_direction(direction.normal())
        yield 12.0
        C.walking[0] = pawn
        yield 3.0
        first_frame = len(C.frames)
        last = pawn.get_actor_location()
        distance = 0.0
        gaps = []
        for _ in range(20):
            yield 1.0
            loc = pawn.get_actor_location()
            distance += (loc - last).length()
            last = loc
            gaps.append(planet.altitude_at(loc) - planet.ground_at(loc))
        C.walking[0] = None
        dts = sorted(frame[1] for frame in C.frames[first_frame:])
        if not dts or not all(math.isfinite(x) for x in gaps):
            raise RuntimeError('missing or non-finite samples at ' + name)
        row = {'walked_m': round(distance / 100.0, 1), 'frames': len(dts),
               'mean_ms': round(1000 * sum(dts) / len(dts), 1),
               'p99_ms': round(1000 * dts[min(len(dts) - 1, int(len(dts) * 0.99))], 1),
               'max_ms': round(1000 * dts[-1], 1),
               'over50': sum(dt > 0.05 for dt in dts),
               'ground_gap_cm_min': round(min(gaps), 1),
               'ground_gap_cm_max': round(max(gaps), 1),
               'instances': planet.get_instance_count(), 'tiles': planet.get_tile_count()}
        C.results['locations'][name] = row
        C.save()
        unreal.log('BIOME_WALK ' + name + ' ' + str(row))
    C.results['complete'] = True
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
