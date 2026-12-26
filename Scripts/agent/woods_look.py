"""T307: woods with every leaf cut out, then with whole leaves far away in their depths: from the ground, above the crowns, from a hill's height.
Run: sh Scripts/agent/woods_look.sh   pictures in Saved/Screenshots, frame times in Saved/woods_10000000.json"""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V3 = unreal.Vector


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    yield 12.0
    run('planet.Weather 0')
    rows = C.results['rows'] = []
    for biome in (os.environ.get('BIOMES') or 'Forest,TropicalForest,MountainForest').split(','):
        for whole in (0, 1):
            run('planet.WholeLeaves %d' % whole)
            comp.teleport_to_direction(planet.find_biome('Desert').normal())
            yield 8.0
            comp.teleport_to_direction(planet.find_biome(biome).normal())
            run("planet.Sun 0")
            yield 25.0
            first = len(C.frames)
            yield 6.0
            dts = sorted(f[1] for f in C.frames[first:])
            rows.append({'biome': biome, 'whole': whole, 'ms': round(1000 * dts[len(dts) // 2], 2), 'p99': round(1000 * dts[int(len(dts) * .99)], 1), 'plants': planet.get_instance_count()})
            C.save()
            run('HighResShot 1')
            yield 1.5
            planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft)]
            cam = planes[0]
            arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
            for key, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                               ('socket_offset', V3(0, 0, 0)), ('target_offset', V3(0, 0, 0))):
                arm.set_editor_property(key, value)
            arm.set_relative_location(V3(0, 0, 0), False, True)
            cam.set_actor_hidden_in_game(True)
            pc.set_view_target_with_blend(cam, 0.0)
            first = len(C.frames)
            for up, pitch in ((4500.0, -12.0), (9000.0, -30.0)):
                eye = pawn.get_actor_location() + V3(0.0, 0.0, up)
                rot = unreal.Rotator(roll=0.0, pitch=pitch, yaw=30.0)
                for _ in range(4):
                    cam.set_actor_location_and_rotation(eye, rot, False, True)
                    arm.set_world_rotation(rot, False, True)
                    yield 0.7
                run('HighResShot 1')
                yield 1.2
            rows[-1]['rise_worst'] = [round(1000 * x) for x in sorted((f[1] for f in C.frames[first:first + 90]), reverse=True)[:4]]
            pc.set_view_target_with_blend(pawn, 0.0)
            yield 1.0
    run('quit')


C.start(scenario)
