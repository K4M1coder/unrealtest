"""Message 103: what breaks the picture in fast flight. Flies the plane flat out and films every frame (r.DumpingMovie), with a record of
the camera and of the plane in the planet's own frame: a smooth path there is a smooth picture, whatever the world does around it.
Run: sh Scripts/agent/flight_film.sh, then python Scripts/agent/flight_film_read.py"""
import os, sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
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
    comp.enter_vehicle(plane)
    yield 2.0
    unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 6.0
    C.autopilot_on(plane, planet)
    yield 25.0
    track = []

    def record(dt):
        home = planet.get_actor_transform()
        eye = unreal.MathLibrary.inverse_transform_location(home, pc.player_camera_manager.get_camera_location())
        body = unreal.MathLibrary.inverse_transform_location(home, plane.get_actor_location())
        look = unreal.MathLibrary.inverse_transform_rotation(home, pc.player_camera_manager.get_camera_rotation())
        ahead = look.get_forward_vector()
        track.append([round(dt, 5), planet.get_recenter_count(), planet.get_visible_tile_count()] +
                     [round(v, 2) for v in (eye.x, eye.y, eye.z, body.x, body.y, body.z)] +
                     [round(v, 7) for v in (ahead.x, ahead.y, ahead.z)] + [round(plane.get_velocity().length())])
    C.hooks.append(record)
    if FRAMES:
        unreal.SystemLibrary.execute_console_command(w, 'r.DumpingMovie %d' % FRAMES)
    while len(track) < (FRAMES or 2400):
        yield 0.0
    C.hooks.remove(record)
    C.results['track'] = track
    C.results['longest_recenter_ms'] = planet.get_longest_recenter_ms()
    C.save()
    yield 1.0
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
