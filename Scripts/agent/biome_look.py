"""L2 survey: a picture at eye level and one from 60 m in each biome (B13 deserts and cliffs, B15 forest and rocks,
B6 sea floors). Run: sh Scripts/agent/biome_look.sh; pictures in Saved/Screenshots, list in Saved/biomes_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

BIOMES = os.environ.get('BIOMES', 'Desert,Rock,Forest,MountainForest,TropicalForest,Savanna,Glacier,Volcanic,Underwater').split(',')


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 20.0
    shots = []
    for name in BIOMES:
        d = planet.find_biome(name)
        if d.length() < 0.5:
            shots.append({'biome': name, 'found': False})
            continue
        comp.teleport_to_direction(d.normal())
        # Standing on the ground all along: metres over it, every second.
        over = []
        for _ in range(20):
            yield 1.0
            p = pawn.get_actor_location()
            over.append(round((planet.altitude_at(p) - planet.ground_at(p)) / 100.0, 1))
        if os.environ.get('DAYLIGHT'):
            # Pictures only: the sun high over the site (the vertical is Z after the recentre).
            for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
                sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-55.0, yaw=40.0), False)
            yield 4.0
        p = pawn.get_actor_location()
        entry = {'biome': name, 'found': True, 'over_ground_m': over, 'ground_m': round(planet.ground_at(p) / 100.0, 1),
                 'plants': planet.get_instance_count(), 'underwater': comp.is_underwater(),
                 'temperature_c': round(planet.temperature_at(p), 1), 'water_m': round(planet.water_level_at(p) / 100.0, 1)}
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
        yield 1.5
        # SWEEP="a 1|b 2,a 3": the same view after each set of commands, eight seconds for the eye to settle (T262).
        for order in filter(None, os.environ.get('SWEEP', '').split(',')):
            for text in order.split('|'):
                unreal.SystemLibrary.execute_console_command(w, text)
            yield 8.0
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            yield 1.5
        if os.environ.get('CLOSE'):
            # The ground at 1 m (A8 sand grain, wet sand): from 1.2 m, looking 50 degrees down, toward the water if any.
            planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE']
            if planes:
                cam = min(planes, key=lambda v: (v.get_actor_location() - p).length())
                up = (p - planet.get_actor_location()).normal()
                arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
                kept = {k: arm.get_editor_property(k) for k in ('target_arm_length', 'socket_offset', 'target_offset')}
                for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False),
                                    ('enable_camera_rotation_lag', False), ('socket_offset', unreal.Vector(0, 0, 0)), ('target_offset', unreal.Vector(0, 0, 0))):
                    arm.set_editor_property(prop, value)
                cam.set_actor_hidden_in_game(True)
                fwd = pawn.get_actor_forward_vector()
                fwd = (fwd - up * fwd.dot(up)).normal()
                for k, turn in enumerate((0.0, 180.0)):
                    look = unreal.MathLibrary.rotate_angle_axis(fwd, turn, up)
                    base = unreal.MathLibrary.make_rot_from_xz(look, up)
                    rot = unreal.Rotator(roll=base.roll, pitch=base.pitch - 50.0, yaw=base.yaw)
                    cam.set_actor_location_and_rotation(p + look * 120.0 + up * 30.0, rot, False, True)
                    arm.set_world_rotation(rot, False, True)
                    pc.set_view_target_with_blend(cam, 0.0)
                    yield 3.0
                    unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
                    yield 1.5
                pc.set_view_target_with_blend(pawn, 0.0)
                cam.set_actor_hidden_in_game(False)
                for prop, value in kept.items():
                    arm.set_editor_property(prop, value)
        # From 60 m: the parked plane nearest to the player carries the camera.
        planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE']
        if planes:
            cam = min(planes, key=lambda v: (v.get_actor_location() - p).length())
            up = (p - planet.get_actor_location()).normal()
            fwd = pawn.get_actor_forward_vector()
            fwd = (fwd - up * fwd.dot(up)).normal()
            rot = unreal.MathLibrary.make_rot_from_xz(fwd, up)
            rot = unreal.Rotator(roll=rot.roll, pitch=rot.pitch - 25.0, yaw=rot.yaw)
            cam.set_actor_location_and_rotation(p + up * 6000.0 - fwd * 3000.0, rot, False, True)
            cam.get_components_by_class(unreal.SpringArmComponent)[0].set_world_rotation(rot, False, True)
            pc.set_view_target_with_blend(cam, 0.0)
            yield 6.0
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            yield 1.5
            # Under water: a third picture 3 m above the sea floor, looking along it.
            ground = planet.ground_at(p)
            if ground < planet.water_level_at(p) - 300.0:
                lift = ground + 300.0 - planet.altitude_at(p)
                low = unreal.Rotator(roll=rot.roll, pitch=rot.pitch + 10.0, yaw=rot.yaw)
                cam.set_actor_location_and_rotation(p + up * lift, low, False, True)
                cam.get_components_by_class(unreal.SpringArmComponent)[0].set_world_rotation(low, False, True)
                pc.set_view_target_with_blend(cam, 0.0)
                yield 6.0
                entry['floor_shot'] = True
                unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
                yield 1.5
            pc.set_view_target_with_blend(pawn, 0.0)
        shots.append(entry)
        C.results['shots'] = shots
        C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
