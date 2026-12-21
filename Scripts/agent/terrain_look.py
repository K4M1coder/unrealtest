"""Compare dry and wet ground at nominal viewing distances of 2 and 200 m."""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C


def scenario():
    yield 18.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    C.results.update(radius_cm=planet.get_editor_property('radius'), shots=[])
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.Sun 0')
    for site in ('Desert', 'Forest', 'Grassland'):
        d = planet.find_biome(site)
        if d.length() < 0.5:
            if site != 'Grassland':
                raise ValueError(site)
            comp.respawn()
            site = 'spawn'
        else:
            comp.teleport_to_direction(d.normal())
        yield 16.0
        for light in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            source = light.get_component_by_class(unreal.DirectionalLightComponent)
            sun = source.get_editor_property('atmosphere_sun_light_index') == 0
            light.set_actor_rotation(unreal.Rotator(pitch=-32 if sun else 32, yaw=40 if sun else 220, roll=0), False)
        p = pawn.get_actor_location()
        up = (p - planet.get_actor_location()).normal()
        ground = p + up * (planet.ground_at(p) - planet.altitude_at(p))
        cam = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft)
                   and v.get_editor_property('kind').name == 'PLANE')
        arm = cam.get_component_by_class(unreal.SpringArmComponent)
        for key, value in (('target_arm_length', 0.0), ('do_collision_test', False),
                           ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                           ('socket_offset', unreal.Vector()), ('target_offset', unreal.Vector())):
            arm.set_editor_property(key, value)
        cam.set_actor_hidden_in_game(True)
        pawn.set_actor_hidden_in_game(True)
        for distance in (2, 200):
            rot = unreal.Rotator(pitch=-30, yaw=15, roll=0)
            eye = ground + up * (distance * 50)
            cam.set_actor_location_and_rotation(eye, rot, False, True)
            arm.set_world_rotation(rot, False, True)
            pc.set_view_target_with_blend(cam, 0.0)
            for water in (0, 0.85):
                run('planet.Water %g' % water)
                yield 4.0
                here = unreal.GameplayStatics.get_player_camera_manager(w, 0).get_camera_location()
                C.results['shots'].append(dict(site=site, distance=distance, water=water,
                    height_m=round((planet.altitude_at(here) - planet.ground_at(here)) / 100, 2)))
                run('Shot')
                yield 1.0
        pc.set_view_target_with_blend(pawn, 0.0)
        pawn.set_actor_hidden_in_game(False)
        C.save()
    run('quit')


C.start(scenario)
