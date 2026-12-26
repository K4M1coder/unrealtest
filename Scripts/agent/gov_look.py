"""E8, T192: what the detail governor weighs each frame (game thread, render thread, graphics card) beside the frame time and the
factor, standing then walking. Run in a real window (not -AgentMode, which renders off screen):
sh Scripts/agent/gov_look.sh [-PlanetQuality=N] -> Saved/gov_10000000.json"""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 22.0
    w = C.world()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    rows = C.results['rows'] = []
    C.hooks.append(lambda dt: rows.append([round(dt * 1000, 2)] + [round(v, 2) for v in (lambda f: (f.x, f.y, f.z))(planet.get_frame_work())] + [round(planet.get_detail_factor(), 2), round(unreal.SystemLibrary.get_console_variable_float_value('r.ScreenPercentage'), 1)]))
    yield 30.0
    C.walking[0] = pawn
    yield 30.0
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
