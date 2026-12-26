"""The bare ground at 2, 20 and 200 m (T252, A1): five sites, plants hidden, then the same with them.
SITES=Desert,Rock picks the sites. VARIANTS='command;command|command' takes the 20 m view again after each
group of commands, at the last site. KEEP=1 never hides the plants, SUN=1 lets the sun go on as in play (a sun held still
keeps old shadows for good). STEEP=1: instead of the three heights, a steep
place in the sun near the site, seen from 2.5, 6 and 20 m. Run: sh Scripts/agent/ground_look.sh -> Saved/Screenshots, list in Saved/ground_<r>.json."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

SITES = (os.environ.get('SITES') or 'Grassland,Forest,Desert,Rock,Glacier').split(',')

KEEP = bool(os.environ.get('KEEP'))   # never hide the plants


def steep_view(planet, p, sun_yaw):
    """The steepest ground turned to the sun within 150 m: its place and the way downhill."""
    def height(x, y):
        q = p + unreal.Vector(x, y, 0)
        return planet.ground_at(q) - planet.altitude_at(q)
    to_sun = (-math.cos(math.radians(sun_yaw)), -math.sin(math.radians(sun_yaw)))
    best = None
    for i in range(-15, 16):
        for j in range(-15, 16):
            x, y = i * 1000.0, j * 1000.0
            gx = (height(x + 300, y) - height(x - 300, y)) / 600.0
            gy = (height(x, y + 300) - height(x, y - 300)) / 600.0
            slope = math.hypot(gx, gy)
            if slope < 0.5:
                continue
            down = (-gx / slope, -gy / slope)
            score = min(slope, 1.6) * (down[0] * to_sun[0] + down[1] * to_sun[1])
            if best is None or score > best[0]:
                best = (score, x, y, down, slope)
    return best, height


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.Weather 0')
    if not os.environ.get('SUN'):
        run('planet.Sun 0')
    run('DisableAllScreenMessages')
    eye = unreal.PlanetInput.spawn_test_wall(w, pawn.get_actor_location(), unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    C.hide_body(pawn, True)
    C.results['shots'] = []
    for site in SITES:
        way = planet.find_biome(site)
        if way.length() < 0.5:
            C.results['shots'].append([site, 'absent']); continue
        pc.set_view_target_with_blend(pawn, 0.0)
        comp.teleport_to_direction(way.normal())
        yield 16.0
        for light in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun = light.get_component_by_class(unreal.DirectionalLightComponent).get_editor_property('atmosphere_sun_light_index') == 0
            light.set_actor_rotation(unreal.Rotator(pitch=-38 if sun else 38, yaw=70 if sun else 250, roll=0), False)
        p = pawn.get_actor_location()
        ground = planet.ground_at(p) - planet.altitude_at(p)
        if os.environ.get('STEEP'):
            best, height = steep_view(planet, p, 70.0)
            if not best:
                C.results['shots'].append([site, 'no slope']); continue
            _, x, y, down, slope = best
            goal = p + unreal.Vector(x, y, height(x, y))
            for back in (250.0, 600.0, 2000.0):
                ex, ey = x + down[0] * back, y + down[1] * back
                at = p + unreal.Vector(ex, ey, max(height(ex, ey) + 170.0, height(x, y) - back * 0.5))
                eye.set_actor_location_and_rotation(at, unreal.MathLibrary.find_look_at_rotation(at, goal), False, True)
                pc.set_view_target_with_blend(eye, 0.0)
                yield 5.0
                run('Shot'); yield 1.0
                C.results['shots'].append([site, back, slope])
            C.save()
            continue
        for plants in ((1,) if KEEP else (0, 1)):
            run('showflag.InstancedStaticMeshes %d' % plants); run('showflag.NaniteMeshes %d' % plants)
            for up in (170.0, 1500.0, 12000.0):
                eye.set_actor_location_and_rotation(p + unreal.Vector(0, 0, ground + up), unreal.Rotator(roll=0.0, pitch=-32.0, yaw=15.0), False, True)
                pc.set_view_target_with_blend(eye, 0.0)
                yield 5.0
                run('Shot'); yield 1.0
                C.results['shots'].append([site, plants, up])
        if site == SITES[-1]:
            eye.set_actor_location_and_rotation(p + unreal.Vector(0, 0, ground + 1500.0), unreal.Rotator(roll=0.0, pitch=-32.0, yaw=15.0), False, True)
            for group in filter(None, os.environ.get('VARIANTS', '').split('|')):
                for command in group.split(';'): run(command)
                yield 5.0
                run('Shot'); yield 1.0
                C.results['shots'].append([site, group])
        C.save()
    run('quit')


C.start(scenario)
