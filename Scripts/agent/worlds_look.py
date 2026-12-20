"""Each kind of world of the first system (G22): goes to the landing site of every body with a ground (planet.Land), takes a picture
at eye level and walks 5 s. Figures in Saved/worlds_<r>.json. OCEAN=1 looks for a seed whose
system has an ocean world and goes there only. Run: sh Scripts/agent/worlds_look.sh"""
import os, sys, time
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    space = planet.get_editor_property('systems')
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    yield 15.0
    run('planet.Weather 0')
    C.results['worlds'] = rows = []
    seen = {}
    only = None
    if os.environ.get('OCEAN'):
        # Not every system has one: the first seed that does.
        only = 'océanique'
        for seed in range(1337, 1437):
            planet.set_editor_property('seed', seed)
            planet.regenerate()
            yield 1.0
            if only in [space.get_body_kind(i) for i in range(space.get_body_count())]:
                break
        C.results['seed'] = seed
        yield 10.0
    for i in range(space.get_body_count()):
        kind = space.get_body_kind(i)
        if kind in seen or (only and kind != only):
            continue
        seen[kind] = True
        t0 = time.perf_counter()
        run('planet.Land %d' % i)
        yield 1.0
        row = {'name': space.get_body_name(i), 'kind': kind, 'radius_km': round(space.get_body_radius(i) / 1e5, 1)}
        rows.append(row)
        if space.get_reference() != i:
            row['landed'] = False     # a star or a giant: no ground
            continue
        yield 14.0
        row['landed'] = True
        row['gravity'] = round(planet.get_gravity_share(), 3)
        at = pawn.get_actor_location()
        row['above_ground_m'] = round((planet.altitude_at(at) - planet.ground_at(at)) / 100.0, 2)
        run('HighResShot 1')
        yield 2.0
        start = pawn.get_actor_location()
        C.walking[0] = pawn
        yield 5.0
        C.walking[0] = None
        row['walked_m'] = round((pawn.get_actor_location() - start).length() / 100.0, 1)
        dts = sorted(dt * 1000.0 for t, dt in C.frames if t >= t0 + 8.0)
        row['median_ms'] = round(dts[len(dts) // 2], 1)
        C.save()
    C.save()
    run('quit')


C.start(scenario)
