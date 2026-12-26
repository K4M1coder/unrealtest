"""Stability: the explorer left standing for a long time (game minutes in IDLE_MIN, default 60), without rendering, as fast as it goes.
Looks every second for an invalid pose or place. Run: sh Scripts/agent/idle_soak.sh"""
import math, os, sys, time
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    mesh = pawn.get_components_by_class(unreal.SkeletalMeshComponent)[0]
    now = lambda: unreal.GameplayStatics.get_time_seconds(w)
    end = now() + 60.0 * float(os.environ.get('IDLE_MIN', '60'))
    told = -1e9
    wall = time.time()
    while now() < end:
        at, hip = pawn.get_actor_location(), mesh.get_socket_location('pelvis')
        bad = any(math.isnan(v) for v in (at.x, at.y, at.z, hip.x, hip.y, hip.z))
        if bad or now() - told >= 60.0:
            told = now()
            v = pawn.get_velocity()
            unreal.log('IDLE %s game %.0f s wall %.0f s at %.0f %.0f %.0f alt %.1f over %.1f hip %.2f speed %.1f lat/long %s' % ('BAD' if bad else 'ok', now(), time.time() - wall, at.x, at.y, at.z,
                       planet.altitude_at(at), planet.altitude_at(at) - planet.ground_at(at), hip.z - at.z, v.length(), [round(c, 5) for c in planet.direction_at(at).to_tuple()]))
        yield 0.2
    unreal.SystemLibrary.execute_console_command(w, 'planet.PoseTrace')
    unreal.log('IDLE done')
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
