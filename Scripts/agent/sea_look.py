"""The sea from the air (T241): 1.5 km over three seas, two ways each.
Run: sh Scripts/agent/sea_look.sh -> pictures in Saved/Screenshots."""
import sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C


def scenario():
    yield 12.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    for place in ('water:sea', 'water:warmsea', 'water:coldsea'):
        comp.teleport_to_direction(planet.find_biome(place).normal()); yield 8.0
        p = pawn.get_actor_location()
        eye = unreal.PlanetInput.spawn_test_wall(w, p, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
        eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
        pawn.set_actor_hidden_in_game(True)
        for yaw in (0.0, 180.0):
            eye.set_actor_location_and_rotation(p + unreal.Vector(0, 0, 150000.0), unreal.Rotator(roll=0.0, pitch=-22.0, yaw=yaw), False, True)
            pc.set_view_target_with_blend(eye, 0.0); yield 12.0
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1'); yield 1.5
        pc.set_view_target_with_blend(pawn, 0.0); pawn.set_actor_hidden_in_game(False)
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
