"""Points of interest (B7): goes to the nearest camp, dock, strip and ruins, takes a picture of each from the side and
drops the player onto it to check that it carries them. Run: sh Scripts/agent/sites_look.sh; pictures in
Saved/Screenshots, figures in Saved/sites_<r>.json. DAYLIGHT=1 puts the sun over the site (pictures only)."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

# Camera (x along the site, y across, height) and what it looks at, cm; where the player stands, cm.
VIEWS = {
    'camp': ((750.0, 420.0, 300.0), (-100.0, 0.0, 60.0), (330.0, -60.0)),
    'dock': ((-700.0, -1100.0, 600.0), (900.0, 0.0, 100.0), (1200.0, 0.0)),
    'strip': ((-9700.0, 500.0, 700.0), (-5000.0, 0.0, 0.0), (-8000.0, 0.0)),
    'ruins': ((-1250.0, 700.0, 400.0), (0.0, 0.0, 100.0), (-200.0, 120.0)),
}


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    sites = planet.get_editor_property('sites')
    yield 20.0
    start = pawn.get_actor_location()
    runs = []
    for kind in os.environ.get('KINDS', 'camp,dock,strip,ruins').split(','):
        eye_at, look_at, stand = VIEWS[kind]
        spot = planet.site_point(pawn.get_actor_location(), kind, stand[0], stand[1])
        if spot.length() < 1.0:
            runs.append({'kind': kind, 'found': False})
            continue
        run = {'kind': kind, 'found': True, 'from_last_m': round((spot - pawn.get_actor_location()).length() / 100.0)}
        comp.teleport_to_direction(planet.direction_at(spot))
        yield 12.0
        # Now that the collision is there, fall from 4 m onto the site.
        centre = planet.get_actor_location()
        place = planet.site_point(pawn.get_actor_location(), kind, stand[0], stand[1])
        up = (place - centre).normal()
        half = pawn.get_components_by_class(unreal.CapsuleComponent)[0].get_scaled_capsule_half_height()
        level = max(planet.ground_at(place), planet.water_level_at(place))
        pawn.set_actor_location(place + up * (level - planet.ground_at(place) + 400.0), False, True)
        yield 4.0
        feet = pawn.get_actor_location()
        run['shown'] = sites.get_sites_shown()
        run['laid_by_pcg'] = [d.get_count() for d in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.PlanetSiteDressing)]
        run['feet_above_ground_m'] = round((planet.altitude_at(feet) - half - planet.ground_at(feet)) / 100.0, 2)
        run['feet_above_water_m'] = round((planet.altitude_at(feet) - half - planet.water_level_at(feet)) / 100.0, 2)
        run['movement'] = str(pawn.get_components_by_class(unreal.CharacterMovementComponent)[0].get_editor_property('movement_mode').name)
        if os.environ.get('DAYLIGHT'):
            for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
                sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=40.0), False)
            yield 2.0
        planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE']
        if planes:
            cam = planes[0]
            arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
            arm.set_editor_property('target_arm_length', 0.0)
            for flag in ('do_collision_test', 'enable_camera_lag', 'enable_camera_rotation_lag'):
                arm.set_editor_property(flag, False)
            arm.set_editor_property('socket_offset', unreal.Vector(0.0, 0.0, 0.0))
            arm.set_editor_property('target_offset', unreal.Vector(0.0, 0.0, 0.0))
            arm.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, True)
            cam.set_actor_hidden_in_game(True)
            pc.set_view_target_with_blend(cam, 0.0)
            for step in range(8):
                here = pawn.get_actor_location()

                def above(x, y, z):
                    q = planet.site_point(here, kind, x, y)
                    return q + (q - centre).normal() * (max(0.0, planet.water_level_at(q) - planet.ground_at(q)) + z)
                eye, aim = above(*eye_at), above(*look_at)
                rot = unreal.MathLibrary.make_rot_from_x((aim - eye).normal())
                cam.set_actor_location_and_rotation(eye, rot, False, True)
                arm.set_world_rotation(rot, False, True)
                if step == 7:
                    unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
                yield 0.3 if step < 6 else 0.0
            yield 1.5
            pc.set_view_target_with_blend(pawn, 0.0)
        runs.append(run)
        C.results['runs'] = runs
        C.save()
    C.results['runs'] = runs
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
