"""Message 103: what breaks the picture in fast flight. Flies the plane flat out and films every frame (r.DumpingMovie), with a record of
the camera and of the plane in the planet's own frame: a smooth path there is a smooth picture, whatever the world does around it.
Run: sh Scripts/agent/flight_film.sh, then python Scripts/agent/flight_film_read.py"""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

FRAMES = int(os.environ.get('FILM', '900'))


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 12.0
    plane = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE')
    comp.respawn()
    yield 6.0
    # Where there is most land ahead: that is where squares are built.
    here, up = plane.get_actor_location(), unreal.Vector(0, 0, 1)
    def land(yaw):
        way = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0, 0, yaw))
        return sum(planet.ground_at(here + way * (km * 1.0e5)) > 1000.0 for km in range(1, 31))
    yaw = max(range(0, 360, 15), key=land)
    C.results['land'] = land(yaw)
    plane.set_actor_rotation(unreal.Rotator(0, 0, yaw), True)
    comp.enter_vehicle(plane)
    yield 2.0
    unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 6.0
    low = float(os.environ.get('LOW', '300')) * 100.0

    def fly(dt):
        pull, push = C.autopilot_stick(plane, planet, low, low, low * 0.6)
        unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), pull, push, True, False, False)
    C.hooks.append(fly)
    yield float(os.environ.get('CLIMB', '12'))
    track = []

    def record(dt):
        home = planet.get_actor_transform()
        eye = unreal.MathLibrary.inverse_transform_location(home, pc.player_camera_manager.get_camera_location())
        body = unreal.MathLibrary.inverse_transform_location(home, plane.get_actor_location())
        look = unreal.MathLibrary.inverse_transform_rotation(home, pc.player_camera_manager.get_camera_rotation())
        ahead = look.get_forward_vector()
        track.append([round(dt, 5), planet.get_recenter_count(), planet.get_visible_tile_count()] +
                     [round(v, 2) for v in (eye.x, eye.y, eye.z, body.x, body.y, body.z)] +
                     [round(v, 7) for v in (ahead.x, ahead.y, ahead.z)] + [round(plane.get_velocity().length()), planet.get_update_count(), round(planet.get_detail_factor(), 2), round(planet.get_plant_share(), 3), planet.get_instance_count()])
    C.hooks.append(record)
    unreal.SystemLibrary.execute_console_command(w, 'planet.Journal 1')
    if FRAMES:
        unreal.SystemLibrary.execute_console_command(w, 'r.DumpingMovie %d' % FRAMES)
    else:
        unreal.SystemLibrary.execute_console_command(w, 'csvprofile start')
    while len(track) < (FRAMES or 2400):
        yield 0.0
    C.hooks.remove(record)
    unreal.SystemLibrary.execute_console_command(w, 'planet.Journal 0')
    unreal.SystemLibrary.execute_console_command(w, 'csvprofile stop')
    C.results['track'] = track
    C.results['longest_recenter_ms'] = planet.get_longest_recenter_ms()
    C.save()
    yield 2.0
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
