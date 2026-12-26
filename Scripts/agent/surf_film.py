"""The rollers as they come in (T251): one shore seen from 3, 30 and 150 m up, eight pictures half a second apart each.
WORLD=anique films the ocean world instead of home, VIEWS=1 the second height alone. Run: sh Scripts/agent/surf_film.sh -> Saved/Screenshots."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    kind = os.environ.get('WORLD')
    if kind:
        space = planet.get_editor_property('systems')
        run('planet.Land %d' % next(i for i in range(space.get_body_count()) if kind in space.get_body_kind(i)))
    else:
        comp.teleport_to_direction(planet.find_biome('water:shore').normal())
    run('planet.Weather 0')
    yield 15.0
    here = pawn.get_actor_location()
    way = lambda deg: unreal.Vector(math.cos(math.radians(deg)), math.sin(math.radians(deg)), 0)
    # The nearest water that goes on to deeper water, and how far it is.
    found = None
    for metres in range(2, 600, 4):
        for deg in range(0, 360, 10):
            at = here + way(deg) * (metres * 100.0)
            if planet.ground_at(at) < -30.0 and all(planet.ground_at(at + way(deg) * more) < -80.0 for more in (3000.0, 8000.0, 20000.0)):
                found = (deg, metres); break
        if found: break
    C.results['shore'] = found
    deg, metres = found
    edge = here + way(deg) * (metres * 100.0)
    eye = unreal.PlanetInput.spawn_test_wall(w, here, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    C.hide_body(pawn, True)
    run('DisableAllScreenMessages')
    views = ((300.0, 600.0, -10.0), (3000.0, 4000.0, -28.0), (15000.0, 12000.0, -45.0))
    for up, back, pitch in [views[int(i)] for i in os.environ.get('VIEWS', '0,1,2').split(',')]:
        at = edge - way(deg) * back
        ground = max(0.0, planet.ground_at(at)) - planet.altitude_at(at)
        # A little along the coast, to see the crests come in from the side.
        eye.set_actor_location_and_rotation(at + unreal.Vector(0, 0, ground + up), unreal.Rotator(roll=0.0, pitch=pitch, yaw=deg + 25.0), False, True)
        pc.set_view_target_with_blend(eye, 0.0)
        yield 10.0
        for _ in range(8):
            run('Shot'); yield 0.5
    C.save()
    run('quit')


C.start(scenario)
