"""Read the actual surface camera settings and capture still, sky, return and pan."""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C


def scenario():
    yield 18.0
    world = C.world()
    pc = unreal.GameplayStatics.get_player_controller(world, 0)
    planet = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.ProceduralPlanet)[0]
    C.results['radius_cm'] = planet.get_editor_property('radius')
    system = unreal.SystemLibrary
    C.results['volumes'] = []
    for volume in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.PostProcessVolume):
        if not volume.get_editor_property('unbound'):
            continue
        post = volume.get_editor_property('settings')
        values = {'name': volume.get_name(), 'weight': volume.get_editor_property('blend_weight'),
                  'enabled': volume.get_editor_property('enabled')}
        for key in ('auto_exposure_bias', 'auto_exposure_min_brightness', 'auto_exposure_max_brightness',
                    'auto_exposure_speed_up', 'auto_exposure_speed_down', 'vignette_intensity',
                    'motion_blur_amount', 'local_exposure_highlight_contrast_scale',
                    'local_exposure_shadow_contrast_scale'):
            values[key] = [post.get_editor_property('override_' + key), post.get_editor_property(key)]
        C.results['volumes'].append(values)
    C.results['cvars'] = {key: system.get_console_variable_float_value(key) for key in (
        'r.MotionBlurQuality', 'r.EyeAdaptationQuality', 'r.DefaultFeature.LocalExposure.HighlightContrastScale',
        'r.DefaultFeature.LocalExposure.ShadowContrastScale', 'r.MotionBlur.Amount',
        'r.DynamicGlobalIlluminationMethod', 'r.ReflectionMethod', 'r.Shadow.Virtual.Enable',
        'r.Lumen.DiffuseIndirect.Allow', 'r.Lumen.Reflections.Allow')}
    C.save()
    yaw = pc.get_control_rotation().yaw
    if os.environ.get('CAMERA_RANGE') == 'cycle':
        # Test-only time of day at one fixed location. Keep the two lights opposed.
        system.execute_console_command(world, 'planet.Sun 0')
        lights = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.DirectionalLight)
        C.results['views'] = []
        for site, angle in [('day', 55), ('sunset', 5), ('night', -30), ('dawn', 5)]:
            if os.environ.get('CAMERA_SHADOW'):
                value = float(os.environ['CAMERA_SHADOW']) if angle < 0 else C.results['cvars']['r.DefaultFeature.LocalExposure.ShadowContrastScale']
                system.execute_console_command(world, 'r.DefaultFeature.LocalExposure.ShadowContrastScale %g' % value)
                C.results.setdefault('shadow_scale', {})[site] = system.get_console_variable_float_value(
                    'r.DefaultFeature.LocalExposure.ShadowContrastScale')
            for light in lights:
                source = light.get_component_by_class(unreal.DirectionalLightComponent)
                sun = (source.get_editor_property('atmosphere_sun_light') and
                       source.get_editor_property('atmosphere_sun_light_index') == 0)
                light.set_actor_rotation(unreal.Rotator(
                    pitch=-angle if sun else angle, yaw=40 if sun else 220, roll=0), False)
            for label, bearing, wait in (('land', 40, 6), ('backlight', 220, 4),
                                         ('return', 40, 0.3), ('settled', 40, 5)):
                pc.set_control_rotation(unreal.Rotator(pitch=-10, yaw=bearing, roll=0))
                yield wait
                C.results['views'].append(dict(site=site, view=label,
                    light_z=[round(a.get_actor_forward_vector().z, 3) for a in lights]))
                system.execute_console_command(world, 'Shot')
                yield 0.6
            C.save()
        C.results['complete'] = True
        C.save()
        system.execute_console_command(world, 'quit')
        return
    if os.environ.get('CAMERA_RANGE'):
        pawn = pc.get_controlled_pawn()
        comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
        C.results['views'] = []
        for site in ('spawn', 'Forest', 'Glacier', 'Desert'):
            if site != 'spawn':
                direction = planet.find_biome(site)
                if direction.length() < 0.5:
                    raise ValueError('Missing biome ' + site)
                comp.teleport_to_direction(direction.normal())
                yield 16.0
            if os.environ.get('DAYLIGHT'):
                # Recenter also moves lights. Restore the same light angle at each test site.
                for light in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.DirectionalLight):
                    source = light.get_component_by_class(unreal.DirectionalLightComponent)
                    sun = (source.get_editor_property('atmosphere_sun_light') and
                           source.get_editor_property('atmosphere_sun_light_index') == 0)
                    light.set_actor_rotation(unreal.Rotator(
                        pitch=-55 if sun else 55, yaw=40 if sun else 220, roll=0), False)
                yield 4.0
            yaw = pc.get_control_rotation().yaw
            for label, pitch, wait in (('land', -12, 5), ('sky', 65, 5),
                                       ('return', -12, 0.3), ('settled', -12, 5)):
                pc.set_control_rotation(unreal.Rotator(pitch=pitch, yaw=yaw, roll=0))
                yield wait
                location = pawn.get_actor_location()
                lights = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.DirectionalLight)
                C.results['views'].append(dict(site=site, view=label,
                    light_z=[round(a.get_actor_forward_vector().z, 3) for a in lights],
                    agl_m=round((planet.altitude_at(location) - planet.ground_at(location)) / 100, 2)))
                system.execute_console_command(world, 'Shot')
                yield 0.6
            C.save()
        C.results['complete'] = True
        C.save()
        system.execute_console_command(world, 'quit')
        return
    for pitch in (-12, 65, -12):
        pc.set_control_rotation(unreal.Rotator(pitch=pitch, yaw=yaw, roll=0))
        yield 5.0
        system.execute_console_command(world, 'HighResShot 1')
        yield 1.5

    def turn(dt):
        nonlocal yaw
        yaw += 55 * dt
        pc.set_control_rotation(unreal.Rotator(pitch=-10, yaw=yaw, roll=0))

    C.hooks.append(turn)
    yield 1.0
    system.execute_console_command(world, 'Shot')
    yield 1.5
    C.hooks.remove(turn)
    C.results['complete'] = True
    C.save()
    system.execute_console_command(world, 'quit')


C.start(scenario)
