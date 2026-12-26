"""L2 wildlife survey (G12 sea, G13 land, G14 air): in each biome, the species drawn near the player, then a picture
from a few metres of the nearest animal of each medium. Run: sh Scripts/agent/fauna_look.sh; pictures in
Saved/Screenshots, list in Saved/fauna_<r>.json. FILM=4 takes that many pictures from a still camera beside the animal, one a
second: it must go nose first. AWAY=12 stands back that many metres, to see the whole group. DAYLIGHT=1 puts the sun over the site (pictures only)."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

BIOMES = os.environ.get('BIOMES', 'Grassland,Savanna,Forest,Beach,Desert,Marsh,water:warmsea').split(',')


FILM = int(os.environ.get('FILM', '0'))


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    fauna = planet.get_editor_property('fauna')
    yield 20.0
    sites = []
    for name in BIOMES:
        d = planet.find_biome(name)
        if d.length() < 0.5:
            sites.append({'biome': name, 'found': False})
            continue
        comp.teleport_to_direction(d.normal())
        yield 15.0
        if os.environ.get('DAYLIGHT'):
            for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
                sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-55.0, yaw=40.0), False)
            yield 3.0
        p = pawn.get_actor_location()
        site = {'biome': name, 'found': True, 'animals': fauna.get_animal_count(),
                'species': fauna.get_species_shown(), 'temperature_c': round(planet.temperature_at(p), 1), 'views': []}
        planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE']
        cam = min(planes, key=lambda v: (v.get_actor_location() - p).length()) if planes else None
        names = [s for s in site['species'].split(',') if s]
        wanted = [s for s in os.environ.get('SPECIES', '').split(',') if s in names]
        for species in (wanted or names[:int(os.environ.get('VIEWS', '3'))]):
            if not cam or fauna.nearest_animal(p, species).length() < 1.0:
                continue
            # Close to the animal, so that the ground and the plants around it are the fine ones.
            a = fauna.nearest_animal(p, species)
            if (a - p).length() > 6000.0 and planet.ground_at(a) > -5000.0:
                # The ground is loaded around the view: give it back to the player first, or the player falls.
                pc.set_view_target_with_blend(pawn, 0.0)
                comp.teleport_to_direction(planet.direction_at(a + unreal.Vector(1500.0, 0.0, 0.0)))
                yield 10.0
                p = pawn.get_actor_location()
                if fauna.nearest_animal(p, species).length() < 1.0:
                    continue
            size = fauna.size_of(species)
            arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
            arm.set_editor_property('target_arm_length', 0.0)
            arm.set_editor_property('do_collision_test', False)
            arm.set_editor_property('enable_camera_lag', False)
            arm.set_editor_property('enable_camera_rotation_lag', False)
            arm.set_editor_property('socket_offset', unreal.Vector(0.0, 0.0, 0.0))
            arm.set_editor_property('target_offset', unreal.Vector(0.0, 0.0, 0.0))
            arm.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, True)
            cam.set_actor_hidden_in_game(True)
            pc.set_view_target_with_blend(cam, 0.0)
            # Fliers move metres a second: the camera follows the animal until the picture is taken.
            a = fauna.nearest_animal(p, species)
            heading = unreal.Vector(1.0, 0.0, 0.0)
            for step in range(11):
                was = a
                a = fauna.nearest_animal(a, species)
                if (a - was).length() > 1.0:
                    heading = (a - was).normal()
                up = (a - planet.get_actor_location()).normal()
                # Three quarters ahead of it, a little above its back.
                side = (heading.cross(up).normal() * 0.85 + heading * 0.55).normal()
                back = max(size * 1.9, 26.0, float(os.environ.get('AWAY') or 0) * 100.0)
                middle = a + up * (size * (0.4 if planet.altitude_at(a) - planet.ground_at(a) < size * 0.2 else 0.0))
                eye = middle + side * back + up * (size * 0.45)
                if planet.ground_at(a) < -30.0 and planet.altitude_at(a) < 0.0:
                    # A sea animal: from its own depth, under the surface.
                    eye = middle + side * back - up * max(0.0, planet.altitude_at(middle + side * back) + 70.0)
                rot = unreal.MathLibrary.make_rot_from_x((middle - eye).normal())
                cam.set_actor_location_and_rotation(eye, rot, False, True)
                arm.set_world_rotation(rot, False, True)
                if step == 10 and FILM:
                    # Side on, still, the animal crossing the picture.
                    eye = middle + heading.cross(up).normal() * max(size * 4.0, 60.0) + up * (size * 0.3)
                    rot = unreal.MathLibrary.make_rot_from_x((middle - eye).normal())
                    cam.set_actor_location_and_rotation(eye, rot, False, True)
                    arm.set_world_rotation(rot, False, True)
                    right = cam.get_actor_right_vector()
                    across = []
                    for _ in range(FILM):
                        yield 0.6
                        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
                        across.append(round((fauna.nearest_animal(a, species) - middle).dot(right) / 100.0, 2))
                        yield 0.4
                    site['film_' + species] = across   # metres to the right of the picture
                elif step == 10:
                    unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
                yield 0.25 if step < 9 else 0.0
            yield 1.5
            site['views'].append({'species': species, 'distance_m': round((a - p).length() / 100.0, 1),
                                  'above_ground_m': round((planet.altitude_at(a) - planet.ground_at(a)) / 100.0, 1),
                                  'camera_m': round((pc.player_camera_manager.get_camera_location() - a).length() / 100.0, 1)})
        pc.set_view_target_with_blend(pawn, 0.0)
        sites.append(site)
        C.results['sites'] = sites
        C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
