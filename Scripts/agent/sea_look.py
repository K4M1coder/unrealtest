"""The sea from the air (T241): 1.5 km over three seas, two ways each.
PLACES=Beach,Marsh HEIGHTS=30,150 (m) SUN=-30: other places and heights, a steady sun. CVARS=name=value,...: settings of the start only.
Run: sh Scripts/agent/sea_look.sh -> pictures in Saved/Screenshots, median frame of each view in Saved/sea_<radius>.json."""
import os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 12.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    rows = C.results['frame_ms'] = {}
    for place in os.environ.get('PLACES', 'water:sea,water:warmsea,water:coldsea').split(','):
        comp.teleport_to_direction(planet.find_biome(place).normal()); yield 8.0
        p = pawn.get_actor_location()
        eye = unreal.PlanetInput.spawn_test_wall(w, p, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
        eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
        C.hide_body(pawn, True)
        if os.environ.get('SUN'):
            unreal.SystemLibrary.execute_console_command(w, 'planet.Sun 0')
            for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
                sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=float(os.environ['SUN']), yaw=40.0), False)
        for high, yaw in [(float(h), y) for h in os.environ.get('HEIGHTS', '1500').split(',') for y in (0.0, 180.0)]:
            eye.set_actor_location_and_rotation(p + unreal.Vector(0, 0, high * 100.0), unreal.Rotator(roll=0.0, pitch=-22.0, yaw=yaw), False, True)
            pc.set_view_target_with_blend(eye, 0.0); yield 7.0
            first = len(C.frames); yield 5.0
            rows['%s %g m %g' % (place, high, yaw)] = round(1000 * statistics.median(f[1] for f in C.frames[first:]), 2)
            C.save()
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1'); yield 1.5
        pc.set_view_target_with_blend(pawn, 0.0); C.hide_body(pawn, False)
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
