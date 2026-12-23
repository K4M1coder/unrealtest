"""Capture the close terrain material while translating the camera over grass, sand and forest floor."""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C


def scenario():
    yield 10.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    for command in ('planet.Sun 0', 'planet.Water 0', 'planet.Weather 0', 'planet.SnowCover 0',
                    'ShowFlag.InstancedStaticMeshes 0',
                    'ShowFlag.InstancedFoliage 0', 'ShowFlag.InstancedGrass 0'):
        unreal.SystemLibrary.execute_console_command(w, command)
    C.results['motion'] = []
    for site in ('Grassland', 'Desert', 'Forest'):
        direction = planet.find_biome(site)
        if direction.length() < 0.5:
            raise ValueError(site)
        pawn.get_component_by_class(unreal.PlanetCharacterComponent).teleport_to_direction(direction.normal())
        yield 9.0
        for light in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            source = light.get_component_by_class(unreal.DirectionalLightComponent)
            sun = source.get_editor_property('atmosphere_sun_light_index') == 0
            light.set_actor_rotation(unreal.Rotator(pitch=-32 if sun else 32, yaw=40 if sun else 220, roll=0), False)

        p = pawn.get_actor_location()
        up = (p - planet.get_actor_location()).normal()
        ground = p + up * (planet.ground_at(p) - planet.altitude_at(p))
        camera = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft)
                      and v.get_editor_property('kind').name == 'PLANE')
        arm = camera.get_component_by_class(unreal.SpringArmComponent)
        for key, value in (('target_arm_length', 0.0), ('do_collision_test', False),
                           ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                           ('socket_offset', unreal.Vector()), ('target_offset', unreal.Vector())):
            arm.set_editor_property(key, value)
        camera.set_actor_enable_collision(False)   # else the ground pushes the parked plane away
        camera.set_actor_hidden_in_game(True)
        pawn.set_actor_hidden_in_game(True)
        rot = unreal.Rotator(pitch=-30, yaw=15, roll=0)
        world_axis = unreal.Vector(1, 0, 0)
        tangent = (world_axis - up * world_axis.dot(up)).normal()
        camera.set_actor_location_and_rotation(ground + up * 100.0 - tangent * 30.0, rot, False, True)
        arm.set_world_rotation(rot, False, True)
        pc.set_view_target_with_blend(camera, 0.0)
        yield 4.0
        for step in range(7):
            offset = (step - 3) * 10.0
            eye = ground + up * 100.0 + tangent * offset
            camera.set_actor_location_and_rotation(eye, rot, False, True)
            arm.set_world_rotation(rot, False, True)
            yield 0.5
            here = unreal.GameplayStatics.get_player_camera_manager(w, 0).get_camera_location()
            C.results['motion'].append(dict(site=site, step=step, offset_cm=offset,
                measured_cm=round((here - ground).dot(tangent), 2),
                height_m=round((planet.altitude_at(here) - planet.ground_at(here)) / 100, 2)))
            unreal.SystemLibrary.execute_console_command(w, 'Shot')
            yield 0.5
        # The jump replaces the parked craft: give the view back first.
        pc.set_view_target_with_blend(pawn, 0.0)
        pawn.set_actor_hidden_in_game(False)
        yield 0.5
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
