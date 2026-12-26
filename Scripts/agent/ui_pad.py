"""The help and the prompts with a gamepad button pressed for real, then with the keyboard again (E6).
Run: sh Scripts/agent/ui_pad.sh; pictures in Saved/Screenshots."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    # Scripts/scenarios/pad_help.json: the pad at 10 s, the keyboard at 25 s, the end at 50 s.
    yield 13.0
    run('Shot showui'); yield 1.0
    comp.enter_vehicle(next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft)
                            and v.get_editor_property('kind').name == 'HYBRID')); yield 2.0
    run('Shot showui'); yield 20.0
    run('Shot showui'); yield 60.0


C.start(scenario)
