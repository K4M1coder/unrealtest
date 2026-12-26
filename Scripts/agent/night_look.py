"""The day as the sun goes down and through the night (A3, A4): the same open place, the sun set at each height and the moon across from it.
SITE=Savanna ELEVATIONS=20,5,0,-4,-8,-14,-30 (degrees) SWEEP="command,command": the same views after each.
Run: sh Scripts/agent/night_look.sh -> pictures in Saved/Screenshots: towards the sun, then away from it."""
import os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

YAW = 40.0


def scenario():
    yield 12.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.Weather 0')
    run('planet.Sun 0')
    lights = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight)
    comp.teleport_to_direction(planet.find_biome(os.environ.get('SITE', 'Savanna')).normal())
    yield 18.0
    for up in [float(e) for e in os.environ.get('ELEVATIONS', '20,5,0,-4,-8,-14,-30').split(',')]:
        for light in lights:
            sun = light.get_component_by_class(unreal.DirectionalLightComponent).get_editor_property('atmosphere_sun_light_index') == 0
            light.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-up if sun else up, yaw=YAW if sun else YAW + 180.0), False)
        for turned in (180.0, 0.0):
            pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=2.0, yaw=YAW + turned))
            yield 5.0
            first = len(C.frames); yield 4.0
            C.results.setdefault('frame_ms', {})['%g %g' % (up, turned)] = round(1000 * statistics.median(f[1] for f in C.frames[first:]), 2)
            C.save()
            run('HighResShot 1'); yield 1.5
            for order in filter(None, os.environ.get('SWEEP', '').split(',')):
                run(order); yield 6.0
                run('HighResShot 1'); yield 1.5
    run('quit')


C.start(scenario)
