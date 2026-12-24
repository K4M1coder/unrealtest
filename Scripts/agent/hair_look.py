"""Hair under the rain (T259): the head from behind, from the side and from three quarters, dry, then after a minute of rain.
ORDER=1 adds the rain views with the hair drawn after every see-through surface, to tell what covers it.
Run: sh Scripts/agent/hair_look.sh; pictures in Saved/Screenshots."""
import os, sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 20.0
    run('planet.Weather 0')
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=40.0), False)
    cam = [v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE'][0]
    arm = cam.get_component_by_class(unreal.SpringArmComponent)
    for key, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False),
                       ('enable_camera_rotation_lag', False), ('socket_offset', unreal.Vector()), ('target_offset', unreal.Vector())):
        arm.set_editor_property(key, value)
    arm.set_relative_location(unreal.Vector(), False, True)
    cam.set_actor_hidden_in_game(True)
    cam.set_actor_enable_collision(False)
    pc.set_view_target_with_blend(cam, 0.0)

    def views():
        head = pawn.mesh.get_socket_location('head')
        ahead, side = pawn.get_actor_forward_vector(), pawn.get_actor_right_vector()
        for way in (ahead * -1.0, side, ahead * 0.7 + side * 0.7):
            eye = head + way * 85.0 + unreal.Vector(0.0, 0.0, 12.0)
            rot = unreal.MathLibrary.make_rot_from_x((head - eye).normal())
            for step in range(12):
                cam.set_actor_location_and_rotation(eye, rot, False, True)
                arm.set_world_rotation(rot, False, True)
                yield 0.1
            run('HighResShot 1')
            yield 0.7

    yield 4.0
    if os.environ.get('VEIL'):
        # A see-through sheet two metres behind the head, as blown snow, dust or smoke: it must not cover the hair (T259).
        head = pawn.mesh.get_socket_location('head')
        veil = unreal.PlanetInput.spawn_test_wall(w, head + pawn.get_actor_forward_vector() * 200.0, pawn.get_actor_rotation(), unreal.Vector(0.02, 6.0, 6.0))
        part = veil.get_component_by_class(unreal.StaticMeshComponent)
        part.set_material(0, unreal.load_asset(os.environ['VEIL']))
        part.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        for order in (1, 3):
            run('r.HairStrands.ComposeAfterTranslucency %d' % order)
            yield 1.0
            yield from views()
        run('quit')
        return
    yield from views()
    run('planet.Weather 1')
    yield 60.0
    yield from views()
    if os.environ.get('COST'):
        # What the fog laid on the clouds before the high sheets costs (T260), the setting off and on in turn.
        for turn in range(6):
            run('r.VolumetricCloud.ApplyFogLate.CloudOnTranslucent %d' % (turn % 2))
            yield 3.0
            first = len(C.frames)
            yield 6.0
            spent = sorted(dt * 1000.0 for _, dt in C.frames[first:])
            C.results.setdefault('ms', []).append({'on': turn % 2, 'median': round(spent[len(spent) // 2], 2), 'p99': round(spent[int(len(spent) * 0.99)], 2)})
            C.save()
    if os.environ.get('PROBE'):
        # What whitens the far trees in the rain (T260): the same view with each suspect turned off in turn.
        ahead, side = pawn.get_actor_forward_vector(), pawn.get_actor_right_vector()
        eye = pawn.get_actor_location() + side * 250.0 + unreal.Vector(0.0, 0.0, 60.0)
        rot = unreal.MathLibrary.make_rot_from_x((side * -1.0 + unreal.Vector(0.0, 0.0, 0.1)).normal())
        sheets = [c for c in planet.get_components_by_class(unreal.PlanetHighClouds)]
        high = lambda order: [c.set_visibility(order[-1] == '1', True) for c in sheets]
        for off, on in (('', ''), ('r.Fog 0', 'r.Fog 1'), ('r.Lumen.Reflections.Allow 0', 'r.Lumen.Reflections.Allow 1'),
                        ('HIGH 0', 'HIGH 1'), ('r.VolumetricCloud 0', 'r.VolumetricCloud 1'),
                        ('r.VolumetricCloud.ApplyFogLate.CloudOnTranslucent 0', 'r.VolumetricCloud.ApplyFogLate.CloudOnTranslucent 1'), ('HIGH 0|r.VolumetricCloud 0', 'HIGH 1|r.VolumetricCloud 1')):
            for order in filter(None, off.split('|')):
                high(order) if order[:4] == 'HIGH' else run(order)
            for step in range(40):
                cam.set_actor_location_and_rotation(eye, rot, False, True)
                arm.set_world_rotation(rot, False, True)
                yield 0.1
            run('HighResShot 1')
            yield 0.7
            for order in filter(None, on.split('|')):
                high(order) if order[:4] == 'HIGH' else run(order)
    if os.environ.get('ORDER'):
        run('r.HairStrands.ComposeAfterTranslucency 2')
        yield 1.0
        yield from views()
    run('quit')


C.start(scenario)
