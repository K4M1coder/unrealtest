"""T229: the landing site and the fresh water of a planet of real size: fall, torrent and lake, seen near and from the air.

Each place is reached on foot, then a parked plane holds the camera. Run: python Scripts/agent/survey.py water"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C

# place, how far back and how high the eye stands from what it looks at, m
VIEWS = tuple(v for v in (('fall', 14, 5), ('fall', 60, 40), ('torrent', 12, 5), ('torrent', 150, 120), ('tarn', 60, 25), ('tarn', 500, 350),
         ('tarn', 8000, 20000), ('shore', 90, 70), ('shore', 25, 8), ('widest', 600, 300), ('lake', 200, 80))
              if v[0] in os.environ.get('WATER_ONLY', v[0]).split(','))   # WATER_ONLY=shore: these places only
if os.environ.get('WATER_VIEWS'):   # WATER_VIEWS=sea:2000:100,lake:200:80 replaces the list; WATER_WEATHER=3: in the fog
    VIEWS = tuple((n, float(b), float(h)) for n, b, h in (v.split(':') for v in os.environ['WATER_VIEWS'].split(',')))


def scenario():
    yield 10.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    for command in ('planet.Sun 0', 'planet.Weather ' + os.environ.get('WATER_WEATHER', '0')):
        run(command)
    yield 8.0
    C.results['shots'] = shots = []
    run('HighResShot 1')
    yield 2.0
    shots.append({'view': 'start', 'height_m': round(planet.altitude_at(pawn.get_actor_location()) / 100, 1)})
    camera = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft)
                  and v.get_editor_property('kind').name == 'PLANE')
    arm = camera.get_component_by_class(unreal.SpringArmComponent)
    for key, value in (('target_arm_length', 0.0), ('do_collision_test', False),
                       ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                       ('socket_offset', unreal.Vector()), ('target_offset', unreal.Vector())):
        arm.set_editor_property(key, value)
    camera.set_actor_enable_collision(False)
    camera.set_actor_hidden_in_game(True)
    last = None
    for name, back, high in VIEWS:
        place = planet.find_biome('water:' + name)
        if place.length() < 0.5:
            raise ValueError('no ' + name)
        pc.set_view_target_with_blend(pawn, 0.0)
        # The fall is looked at from downstream.
        stand = planet.find_biome('water:fall-view') if name == 'fall' else place
        if name != last:
            comp.teleport_to_direction(stand.normal())
            # Noon-like light wherever the planet turned us.
            for light in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
                source = light.get_component_by_class(unreal.DirectionalLightComponent)
                sun = source.get_editor_property('atmosphere_sun_light_index') == 0
                light.set_actor_rotation(unreal.Rotator(pitch=-42 if sun else 42, yaw=40 if sun else 220, roll=0), False)
            yield 12.0
        last = name
        frame = planet.get_actor_transform()
        world = lambda d: frame.transform_location(d.normal() * planet.get_editor_property('radius'))
        level = planet.get_water_level_at(place)
        up = (world(place) - planet.get_actor_location()).normal()
        target = world(place) + up * level
        away = world(stand) - world(place)
        if away.length() < 100.0:   # an axis of the planet, not of the world: the same view at each start
            away = frame.transform_location(unreal.Vector(1, 0, 0)) - planet.get_actor_location()
        away = (away - up * away.dot(up)).normal()
        eye = target + away * (back * 100.0) + up * (high * 100.0)
        # Never in the hill.
        lift = planet.ground_at(eye) + 200.0 - planet.altitude_at(eye)
        eye = eye + up * max(0.0, lift)
        turn = unreal.MathLibrary.make_rot_from_x((target - eye).normal())
        for _ in range(8):
            camera.set_actor_location_and_rotation(eye, turn, False, True)
            arm.set_world_rotation(turn, False, True)
            pc.set_view_target_with_blend(camera, 0.0)
            yield 0.5
        seen = unreal.GameplayStatics.get_player_camera_manager(w, 0).get_camera_location()
        run('HighResShot 1')
        yield 2.0
        shots.append({'view': '%s %d m' % (name, back), 'water_m': round(level / 100, 1), 'off_cm': round((seen - eye).length(), 1)})
        C.save()
    run('quit')


C.start(scenario)
