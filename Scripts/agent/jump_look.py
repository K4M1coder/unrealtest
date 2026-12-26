"""The rivers are still there, and the right ones, after the player is sent about (T236): the river seen from above on arrival,
after a jump to the desert and back, then the river of another planet. Run: sh Scripts/agent/jump_look.sh"""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)

    def above():
        cam = next(v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE')
        arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
        for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                            ('socket_offset', unreal.Vector(0, 0, 0)), ('target_offset', unreal.Vector(0, 0, 0))):
            arm.set_editor_property(prop, value)
        cam.set_actor_hidden_in_game(True)
        p = pawn.get_actor_location()
        eye = p + unreal.Vector(-6000.0, 0.0, 5000.0)
        rot = unreal.MathLibrary.find_look_at_rotation(eye, p)
        cam.set_actor_location_and_rotation(eye, rot, False, True)
        arm.set_world_rotation(rot, False, True)
        pc.set_view_target_with_blend(cam, 0.0)

    for step in ('river', 'back', 'other'):
        if step == 'back':
            comp.teleport_to_direction(planet.find_biome('Desert').normal()); yield 5.0
        if step == 'other':
            run('planet.MenuPlay 42'); yield 15.0
        comp.teleport_to_direction(planet.find_biome('water:river').normal()); yield 12.0
        above(); yield 3.0
        run('HighResShot 1'); yield 2.0
        pc.set_view_target_with_blend(pawn, 0.0); yield 0.5
    run('quit')


C.start(scenario)
