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
        'r.DefaultFeature.LocalExposure.ShadowContrastScale', 'r.MotionBlur.Amount')}
    C.save()
    yaw = pc.get_control_rotation().yaw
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
