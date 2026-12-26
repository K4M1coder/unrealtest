"""Dust, blown snow and spray (B8, E7): the same places in the breeze of the moment, then thicker, and what is asked of Niagara.
Run: DAYLIGHT=1 sh Scripts/agent/drift_look.sh; pictures in Saved/Screenshots, figures in Saved/drift_<r>.json."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def sea_shore(planet):
    """From the warm sea towards the land: the first ground out of the water, on the side the wind comes from or not."""
    sea = planet.find_biome('water:warmsea').normal()
    side = sea.cross(unreal.Vector(0.0, 0.0, 1.0)).normal()
    step = 5.0e4 / C.RADIUS
    for k in range(1, 12000):
        at = (sea * math.cos(k * step) + side * math.sin(k * step)).normal()
        if planet.get_height_at(at) > 15.0:
            low, high = (k - 1) * step, k * step
            for _ in range(20):
                mid = 0.5 * (low + high)
                if planet.get_height_at((sea * math.cos(mid) + side * math.sin(mid)).normal()) > 15.0: high = mid
                else: low = mid
            return (sea * math.cos(high) + side * math.sin(high)).normal()
    return unreal.Vector(0.0, 0.0, 0.0)


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda line: unreal.SystemLibrary.execute_console_command(w, line)
    yield 12.0
    if os.environ.get('DAYLIGHT'):
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-35.0, yaw=40.0), False)
    C.results['rows'] = rows = []
    for name in os.environ.get('PLACES', 'Desert,Glacier,Volcanic,sea').split(','):
        if name == 'sea':
            d = sea_shore(planet)
        else:
            d = planet.find_biome(name)
        if d.length() < 0.5:
            rows.append({'place': name, 'found': False}); C.save(); continue
        comp.teleport_to_direction(d.normal())
        yield 8.0
        if name == 'sea':
            # Along the edge of the water, the sea on one side.
            pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=-8.0, yaw=float(os.environ.get('YAW', '60'))))
        drift = pawn.get_components_by_class(unreal.PlanetDrift)[0]
        for share in os.environ.get('SHARES', '1,3').split(','):
            run('planet.Drift ' + share)
            yield 6.0
            # Waits for a gust, at most the time of one swing.
            for i in range(40):
                if max(drift.get_rates().x, drift.get_rates().y) / float(share) > 40.0: break
                yield 1.0
            rates = drift.get_rates()
            eye = pc.get_editor_property('player_camera_manager').get_camera_location()
            far = [c.get_world_location() - eye for c in pawn.get_components_by_class(unreal.NiagaraComponent)]
            if name == 'sea' and rates.y > 0.0:
                pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=-6.0, yaw=math.degrees(math.atan2(far[-1].y, far[-1].x))))
            clouds = [c.get_name() for c in pawn.get_components_by_class(unreal.NiagaraComponent) if c.is_active()]
            yield 3.0
            rows.append({'place': name, 'share': share, 'ground_per_s': round(rates.x, 1), 'surf_per_s': round(rates.y, 1), 'waited_s': i, 'clouds': clouds, 'from_eye_m': [[round(v.x / 100.0), round(v.y / 100.0), round(v.z / 100.0, 1)] for v in far]})
            C.save()
            run('HighResShot 1')
            yield 1.5
    run('quit')


C.start(scenario)
