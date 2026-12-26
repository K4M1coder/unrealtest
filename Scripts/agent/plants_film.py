"""T320: how the plants come into view. The camera stands still and the distance at which a tier of plants stops grows as it would before someone who
walks: whatever changes in the film is a plant that appears. One film for each tier, then all the forest from a low plane.
Run: sh Scripts/agent/plants_film.sh, then python Scripts/agent/seams_read.py. PLACE=Forest, RUNS=trees,far."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

# name, tier (PlanetDetail: 0 small plants, 1 bushes, 2 trees, 3 grass, 4 far grass, 5 far trees), its distance (m), height of the eye (m), speed (m/s)
RUNS = [('grass', 3, 35.0, 1.7, 2.0), ('small', 0, 65.0, 1.7, 3.0), ('fargrass', 4, 150.0, 1.7, 5.0), ('bushes', 1, 170.0, 1.7, 5.0),
        ('trees', 2, 700.0, 40.0, 25.0), ('far', 5, 4000.0, 250.0, 150.0)]
STILL, FRAMES = 45, 300


def scenario():
    yield 18.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    ML, V3 = unreal.MathLibrary, unreal.Vector
    for command in ('planet.Weather 0', 'DisableAllScreenMessages', 'planet.Fauna 0', 'planet.Detail 1', 'planet.Sun 0', 'r.MotionBlurQuality 0',
                    'ShowFlag.Cloud 0', 'ShowFlag.Translucency 0', 'ShowFlag.Decals 0', 'planet.Motes 0'):
        run(command)
    comp.teleport_to_direction(planet.find_biome(os.environ.get('PLACE', 'Forest')).normal()); yield 25.0
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-35.0, yaw=40.0), False)
    # The wind would hide what appears: the plants hold still, and fade all the same.
    wind = unreal.load_asset('/Game/ProceduralPlanet/Explorer/MPC_PlanetWind')
    calm = lambda dt: unreal.MaterialLibrary.set_scalar_parameter_value(w, wind, 'Strength', 0.0)
    C.hooks.append(calm)
    eye = unreal.PlanetInput.spawn_test_wall(w, pawn.get_actor_location(), unreal.Rotator(), V3(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    C.hide_body(pawn)
    here = pawn.get_actor_location()
    only = [r for r in os.environ.get('RUNS', '').split(',') if r]
    C.results['runs'] = out = []
    number = 0
    for name, tier, end, high, speed in RUNS:
        if only and name not in only:
            continue
        ground = here + V3(0, 0, planet.ground_at(here) - planet.altitude_at(here))
        look = unreal.Rotator(roll=0.0, pitch=-4.0 if high < 10 else -7.0 if high < 100 else -12.0, yaw=0.0)
        eye.set_actor_location_and_rotation(ground + V3(0, 0, high * 100.0), look, False, True)
        pc.set_view_target_with_blend(eye, 0.0)
        first = max(0.3, 1.0 - speed * (FRAMES - STILL) / 30.0 / end)
        planet.set_plant_reach(-1, 1.0); planet.set_plant_reach(tier, first); yield 12.0
        run('r.DumpingMovie %d' % FRAMES)
        shown = []
        for i in range(FRAMES):
            share = first
            if i >= STILL:
                share = min(1.0, first + speed * (i - STILL + 1) / 30.0 / end)
                planet.set_plant_reach(tier, share)
            shown.append([round((1.0 - share) * end), planet.get_visible_tile_count()])
            yield 0.0
        out.append({'name': name, 'first': number, 'frames': FRAMES, 'still': STILL, 'left_m': shown})
        number += FRAMES
        C.save(); yield 4.0
        C.keep_film('seams/' + name)
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
