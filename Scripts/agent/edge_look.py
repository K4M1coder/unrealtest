"""T032: where two layers of the ground meet, seen by someone standing there, then from 6 m up.

Run: python Scripts/agent/survey.py edge"""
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
    for site in ('sand', 'rock', 'snow', 'forest'):
        pc.set_view_target_with_blend(pawn, 0.0)
        pawn.set_actor_hidden_in_game(True)
        place = planet.find_biome('edge:' + site)
        if place.length() < 0.5:
            raise ValueError('no edge of ' + site)
        comp.teleport_to_direction(place.normal())
        # Noon-like light wherever the planet turned us.
        for light in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            source = light.get_component_by_class(unreal.DirectionalLightComponent)
            sun = source.get_editor_property('atmosphere_sun_light_index') == 0
            light.set_actor_rotation(unreal.Rotator(pitch=-42 if sun else 42, yaw=40 if sun else 220, roll=0), False)
        yield 12.0
        frame = planet.get_actor_transform()
        at = frame.transform_location(place.normal() * planet.get_editor_property('radius'))
        up = (at - planet.get_actor_location()).normal()
        at = at + up * planet.ground_at(at)
        away = frame.transform_location(unreal.Vector(1, 0, 0)) - planet.get_actor_location()
        away = (away - up * away.dot(up)).normal()
        for back, high in ((220.0, 165.0), (700.0, 600.0)):
            eye = at + away * back + up * high
            eye = eye + up * max(0.0, planet.ground_at(eye) + 120.0 - planet.altitude_at(eye))
            turn = unreal.MathLibrary.make_rot_from_x((at - eye).normal())
            for _ in range(8):
                camera.set_actor_location_and_rotation(eye, turn, False, True)
                arm.set_world_rotation(turn, False, True)
                pc.set_view_target_with_blend(camera, 0.0)
                yield 0.4
            seen = unreal.GameplayStatics.get_player_camera_manager(w, 0).get_camera_location()
            run('HighResShot 1')
            yield 2.0
            shots.append({'site': site, 'high_cm': high, 'off_cm': round((seen - eye).length(), 1)})
            C.save()
    run('quit')


C.start(scenario)
