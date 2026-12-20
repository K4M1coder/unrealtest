"""The menu and the help as the player sees them (E1, E6, E14): pictures with the interface in Saved/Screenshots.
Run: sh Scripts/agent/ui_look.sh"""
import sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 12.0
    run('Shot showui'); yield 2.0
    run('planet.MenuPlay'); yield 8.0
    run('Shot showui'); yield 2.0
    run('planet.Fps 0'); yield 1.0
    run('Shot showui'); yield 2.0
    run('planet.Fps 1'); yield 1.0
    car = next((v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft)
                and v.get_editor_property('kind').name == 'HELICOPTER'), None)
    if car:
        comp.enter_vehicle(car); yield 4.0
        run('Shot showui'); yield 2.0
    run('quit')


C.start(scenario)
