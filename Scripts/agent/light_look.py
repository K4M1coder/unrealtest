"""Blacked out or burnt out (T046, A2): the player's own view in eight countries, a high then a low sun, looking with the
sun and against it. SITES=Forest,Snow picks the places, VARIANT='command;command' sets them first.
Run: sh Scripts/agent/light_look.sh -> pictures, shares of black and burnt pixels in Saved/light_shares.json."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

SITES = (os.environ.get('SITES') or 'Grassland,Forest,TropicalForest,MountainForest,Desert,Rock,Snow,Beach').split(',')


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    for command in ['planet.Weather 0', 'planet.Sun 0', 'DisableAllScreenMessages'] + [c for c in os.environ.get('VARIANT', '').split(';') if c]:
        run(command)
    C.results['shots'] = []
    for site in SITES:
        way = planet.find_biome(site)
        if way.length() < 0.5:
            continue
        comp.teleport_to_direction(way.normal())
        yield 14.0
        for height in (45.0, 12.0):
            for light in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
                sun = light.get_component_by_class(unreal.DirectionalLightComponent).get_editor_property('atmosphere_sun_light_index') == 0
                light.set_actor_rotation(unreal.Rotator(pitch=-height if sun else height, yaw=70 if sun else 250, roll=0), False)
            for name, yaw in (('with', 50.0), ('against', 230.0)):
                pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=-6.0, yaw=yaw))
                yield 5.0   # the meter settles
                run('Shot'); yield 1.0
                C.results['shots'].append([site, height, name])
        C.save()
    run('quit')


C.start(scenario)
