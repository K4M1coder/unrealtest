"""Rivers (T238, T239): the banks seen by someone standing there and from above, then the current filmed straight down with a still
eye, the flow of the simulation pointing to the top of the picture. river_look.sh measures which way the pictures really move.
Run: sh Scripts/agent/river_look.sh -> Saved/river_10000000.json, pictures in Saved/Screenshots."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

FRAMES = 12


def scenario():
    yield 12.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    M = unreal.MathLibrary
    unreal.PlanetInput.simulate(unreal.Vector2D(0, 0), False, False, False, False, False)
    C.results['places'] = []
    for place in os.environ.get('PLACES', 'water:river,water:torrent').split(','):
        comp.teleport_to_direction(planet.find_biome(place).normal()); yield 12.0
        eye = unreal.PlanetInput.spawn_test_wall(w, pawn.get_actor_location(), unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
        eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
        C.hide_body(pawn, True)
        p = pawn.get_actor_location()
        # The middle of the bed: the deepest point near the place.
        best = min((p + unreal.Vector(x * 100.0, y * 100.0, 0.0) for x in range(-30, 31, 2) for y in range(-30, 31, 2)),
                   key=lambda q: planet.ground_at(q) - planet.water_level_at(q))
        best.z += planet.water_level_at(best) - planet.altitude_at(best)
        flow = planet.current_at(best)
        ahead = unreal.Vector(flow.x, flow.y, 0.0).normal() if flow.length() > 1.0 else unreal.Vector(1, 0, 0)
        side = unreal.Vector(-ahead.y, ahead.x, 0.0)
        row = {'place': place, 'flow_cm_s': [round(v, 1) for v in (flow.x, flow.y, flow.z)], 'first_frame': 0}
        # The ground across: from the water outwards, every 5 m, cm over the water.
        level = planet.water_level_at(best)
        row['across_cm'] = {s: [round(planet.ground_at(best + side * (k * 500.0 * s)) - level) for k in range(0, 31)] for s in (1, -1)}
        # Downstream the water must be lower.
        row['level_cm'] = [round(planet.water_level_at(best + ahead * (k * 1000.0)) - level) for k in range(-3, 4)]
        C.results['places'].append(row); C.save()

        def look(at, to):
            eye.set_actor_location_and_rotation(at, M.find_look_at_rotation(at, to), False, True)
            pc.set_view_target_with_blend(eye, 0.0)
        stand = best + side * 1800.0
        stand.z += max(0.0, planet.ground_at(stand) - planet.altitude_at(stand)) + 170.0
        look(stand, best + ahead * 2500.0); yield 6.0
        run('HighResShot 1'); yield 1.5
        look(best - ahead * 6000.0 + side * 2500.0 + unreal.Vector(0, 0, 4000.0), best + ahead * 1500.0); yield 4.0
        run('HighResShot 1'); yield 1.5
        # Straight down, the top of the picture downstream.
        eye.set_actor_location_and_rotation(best + unreal.Vector(0, 0, 700.0), unreal.Rotator(roll=0.0, pitch=-89.9, yaw=math.degrees(math.atan2(ahead.y, ahead.x))), False, True)
        yield 3.0
        for _ in range(FRAMES):
            run('HighResShot 1'); yield 0.15
        yield 1.5
        pc.set_view_target_with_blend(pawn, 0.0); C.hide_body(pawn, False)
    unreal.PlanetInput.clear_simulation()
    run('quit')


C.start(scenario)
