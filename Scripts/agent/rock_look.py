"""T032: the traced relief of bare rock. The same close views of two rocky slopes, relief off then on.

Run: python Scripts/agent/survey.py rock"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C


def scenario():
    yield 10.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    for command in ('planet.Sun 0', 'planet.Water 0', 'planet.Weather 0', 'planet.SnowCover 0',
                    'ShowFlag.InstancedStaticMeshes 0'):
        run(command)
    camera = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft)
                  and v.get_editor_property('kind').name == 'PLANE')
    arm = camera.get_component_by_class(unreal.SpringArmComponent)
    for key, value in (('target_arm_length', 0.0), ('do_collision_test', False),
                       ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                       ('socket_offset', unreal.Vector()), ('target_offset', unreal.Vector())):
        arm.set_editor_property(key, value)
    camera.set_actor_enable_collision(False)
    camera.set_actor_hidden_in_game(True)
    C.results['shots'] = shots = []
    for site in ('Rock', 'water:fall-view'):
        pc.set_view_target_with_blend(pawn, 0.0)
        pawn.set_actor_hidden_in_game(True)
        comp.teleport_to_direction(planet.find_biome(site).normal())
        yield 12.0
        here = pawn.get_actor_location()

        def ground(x, y):
            p = here + unreal.Vector(x, y, 0.0)
            return p + unreal.Vector(0, 0, planet.ground_at(p) - planet.altitude_at(p))

        # The steepest ground within 60 m.
        best = None
        for x in range(-6000, 6001, 300):
            for y in range(-6000, 6001, 300):
                a, b, c = ground(x, y), ground(x + 100, y), ground(x, y + 100)
                n = (b - a).cross(c - a).normal()
                if best is None or n.z < best[1].z:
                    best = (a, n)
        at, n = best
        level = unreal.Vector(n.x, n.y, 0.0).normal()
        eye = at + n * 120.0 + level.cross(unreal.Vector(0, 0, 1)) * 90.0
        turn = unreal.MathLibrary.make_rot_from_x((at - eye).normal())
        for relief in (0, 1):
            run('planet.Relief %d' % relief)
            for _ in range(8):
                camera.set_actor_location_and_rotation(eye, turn, False, True)
                arm.set_world_rotation(turn, False, True)
                pc.set_view_target_with_blend(camera, 0.0)
                yield 0.4
            seen = unreal.GameplayStatics.get_player_camera_manager(w, 0).get_camera_location()
            run('HighResShot 1')
            yield 2.0
            shots.append({'site': site, 'relief': relief, 'upright': round(n.z, 3), 'off_cm': round((seen - eye).length(), 1)})
            C.save()
    run('quit')


C.start(scenario)
