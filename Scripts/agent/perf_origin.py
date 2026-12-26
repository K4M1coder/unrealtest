"""D13: no tremble and no drift far from the origin. At three places (landing site, a quarter of the way round, the antipode)
the player stands 20 s, then walks 60 s: the position (world and over the ground), the frame times, the recentres of the
planet (count, longest in ms). Run: sh Scripts/agent/perf_origin.sh [radius_cm]"""
import math, os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def spread(values):
    mean = sum(values) / len(values)
    return math.sqrt(sum((v - mean) ** 2 for v in values) / len(values))


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    planet.set_editor_property('radius', C.RADIUS)
    yield 12.0
    comp.respawn()
    yield 8.0
    home = planet.direction_at(pawn.get_actor_location())
    other = home.cross(unreal.Vector(0.3, 0.5, 0.8)).normal()
    places = [('landing site', home)]
    for name, angle in (('quarter turn', math.pi / 2), ('antipode', math.pi - 0.05)):
        places.append((name, (home * math.cos(angle) + other * math.sin(angle)).normal()))
    for name, direction in places:
        # A dry spot near the direction: the nearest of a ring with a height over 5 m.
        spot = direction
        for ring in range(0, 200):
            a = ring * 0.0004 * 1e7 / C.RADIUS * 10
            for k in range(8):
                d = (direction + (other * math.cos(k * 0.785) + home.cross(other).normal() * math.sin(k * 0.785)) * a).normal()
                if planet.get_height_at(d) > 500.0:
                    spot = d
                    break
            else:
                continue
            break
        comp.teleport_to_direction(spot)
        yield 12.0
        # Standing still.
        samples = []
        n0 = len(C.frames)
        c0 = planet.get_recenter_count()
        p0 = pawn.get_actor_location()
        for i in range(20):
            yield 1.0
            loc = pawn.get_actor_location()
            samples.append((loc.x, loc.y, loc.z, planet.altitude_at(loc)))
        still = {
            'world_pos_m': [round(p0.x / 100.0, 1), round(p0.y / 100.0, 1), round(p0.z / 100.0, 1)],
            'dist_from_origin_m': round(p0.length() / 100.0, 1),
            'altitude_std_cm': round(spread([s[3] for s in samples]), 3),
            'altitude_span_cm': round(max(s[3] for s in samples) - min(s[3] for s in samples), 3),
            'horizontal_std_cm': round(spread([s[0] for s in samples]) + spread([s[1] for s in samples]), 3),
            'recentres_while_still': planet.get_recenter_count() - c0}
        # Walking: the jitter of the step length, the recentres.
        C.walking[0] = pawn
        yield 3.0
        n1 = len(C.frames)
        c1 = planet.get_recenter_count()
        l1 = planet.get_longest_recenter_ms()
        pos = []
        for i in range(60):
            yield 1.0
            loc = pawn.get_actor_location()
            pos.append(loc)
        C.walking[0] = None
        dts = sorted(f[1] for f in C.frames[n1:])
        steps = [(pos[i + 1] - pos[i]).length() for i in range(len(pos) - 1)]
        walk = {'metres': round(sum(steps) / 100.0), 'step_spread_cm_per_s': round(spread(steps), 1),
                'recentres': planet.get_recenter_count() - c1, 'longest_recenter_ms': round(planet.get_longest_recenter_ms(), 2),
                'frames': len(dts), 'mean_ms': round(1000 * sum(dts) / len(dts), 1), 'p99_ms': round(1000 * dts[int(len(dts) * 0.99)], 1),
                'max_ms': round(1000 * dts[-1], 1), 'over50': len([d for d in dts if d > 0.05]),
                'altitude_after_cm': round(planet.altitude_at(pawn.get_actor_location()))}
        C.results[name] = {'still': still, 'walk': walk}
        C.save()
        yield 2.0
    C.results['recentres_total'] = planet.get_recenter_count()
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
