"""Caves (B12): goes to the nearest cave, walks in from outside to the far end with the stick, notes how deep under the
ground the player gets, and takes pictures of the mouth, the tunnel and the chamber. Run: sh Scripts/agent/cave_look.sh;
pictures in Saved/Screenshots, figures in Saved/cave_<r>.json. DAYLIGHT=1 puts the sun over the site (pictures only).
RAIN=1 makes it rain, SOAK=0..1 sets the rain sunk into the hill, PROBE=1 only puts
out the lights one by one, to find where a stray one comes from. COST=1 only times the frames outside, by the
first chamber and at the far end, and takes a close series of the fall. CAVE_LAND=Marsh takes the cave
nearest to that country. STREAM=1 goes to a cave with a stream
and looks at its fall, its run and its sink instead."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

LENGTH = 6400.0


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 20.0
    if os.environ.get('CAVE_LAND'):   # the cave nearest to another country than the landing site
        comp.teleport_to_direction(planet.find_biome(os.environ['CAVE_LAND']).normal())
        yield 12.0
    mouth = planet.site_point(pawn.get_actor_location(), 'river cave' if os.environ.get('STREAM') else 'cave', -500.0, 0.0)
    C.results['found'] = mouth.length() > 1.0
    C.save()
    if not C.results['found']:
        unreal.SystemLibrary.execute_console_command(w, 'quit')
        return
    C.results['from_landing_m'] = round((mouth - pawn.get_actor_location()).length() / 100.0)
    comp.teleport_to_direction(planet.direction_at(mouth))
    yield 15.0
    if os.environ.get('RAIN'):   # none of it may fall inside
        unreal.SystemLibrary.execute_console_command(C.world(), 'planet.Weather 1')
    if os.environ.get('SOAK'):   # the ground above as after a long rain (1) or a long drought (0)
        unreal.SystemLibrary.execute_console_command(C.world(), 'planet.CaveSoak ' + os.environ['SOAK'])
    if os.environ.get('DAYLIGHT'):
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=40.0), False)
        yield 2.0
    half = pawn.get_components_by_class(unreal.CapsuleComponent)[0].get_scaled_capsule_half_height()
    centre = planet.get_actor_location()
    cam = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE'][0]
    arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    arm.set_editor_property('target_arm_length', 0.0)
    for flag in ('do_collision_test', 'enable_camera_lag', 'enable_camera_rotation_lag'):
        arm.set_editor_property(flag, False)
    arm.set_editor_property('socket_offset', unreal.Vector(0.0, 0.0, 0.0))
    arm.set_editor_property('target_offset', unreal.Vector(0.0, 0.0, 0.0))
    arm.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, True)
    cam.set_actor_hidden_in_game(True)
    cam.set_actor_enable_collision(False)

    def view(eye, aim):
        rot = unreal.MathLibrary.make_rot_from_x((aim - eye).normal())
        cam.set_actor_location_and_rotation(eye, rot, False, True)
        arm.set_world_rotation(rot, False, True)

    def shoot(eye_of, aim_of):
        pc.set_view_target_with_blend(cam, 0.0)
        for step in range(10):
            view(eye_of(), aim_of())
            if step == 9:
                unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            yield 0.3 if step < 8 else 0.0
        yield 1.5
        pc.set_view_target_with_blend(pawn, 0.0)

    def me():
        return pawn.get_actor_location()

    def outside():
        q = planet.site_point(me(), 'cave', -1000.0, 350.0)
        return q + (q - centre).normal() * 330.0

    if os.environ.get('COST'):
        def timed(name, eye, aim, seconds=5.0):
            pc.set_view_target_with_blend(cam, 0.0)
            view(eye, aim)
            yield 3.0
            first = len(C.frames)
            yield seconds
            spent = sorted(dt * 1000.0 for _, dt in C.frames[first:])
            C.results.setdefault('ms', {})[name] = {'median': round(spent[len(spent) // 2], 2), 'p99': round(spent[int(len(spent) * 0.99)], 2), 'frames': len(spent)}
            C.save()
        def fall_eye():
            return planet.cave_point(me(), 2600.0, 150.0)
        def fall_aim():
            return planet.cave_stream_point(me(), 2750.0) + unreal.Vector(0.0, 0.0, 120.0)
        wet = planet.cave_stream_point(me(), 2750.0).length() > 1.0
        for turn in range(2):
            yield from timed('outside_%d' % turn, outside(), planet.cave_point(me(), 500.0, 150.0))
            yield from timed('chamber_%d' % turn, planet.cave_point(me(), 2300.0, 170.0), fall_aim() if wet else planet.cave_point(me(), 3300.0, 120.0))
            yield from timed('far_%d' % turn, planet.cave_point(me(), 4700.0, 170.0), planet.cave_point(me(), 5700.0, 60.0))
        if wet:
            for _ in range(8):
                view(fall_eye(), fall_aim())
                unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
                yield 0.05
            yield 2.0
        unreal.SystemLibrary.execute_console_command(w, 'quit')
        return
    if os.environ.get('PROBE'):
        # The same view of the first chamber, one suspect put out at a time and lit again.
        run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
        lights = list(unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight))
        C.results['lights'] = [{'name': l.get_name(), 'shadows': l.light_component.get_editor_property('cast_shadows'),
                                'intensity': l.light_component.get_editor_property('intensity')} for l in lights]
        C.save()
        look = lambda: shoot(lambda: planet.cave_point(me(), 2000.0, 190.0), lambda: planet.cave_point(me(), 3000.0, 110.0))
        yield from look()
        for l in lights:
            l.light_component.set_visibility(False)
            yield from look()
            l.light_component.set_visibility(True)
        for off, on in (('planet.CaveDay 0', 'planet.CaveDay 2.5'), ('ShowFlag.LumenReflections 0', 'ShowFlag.LumenReflections 1'),
                        ('ShowFlag.SkyLighting 0', 'ShowFlag.SkyLighting 1'), ('ShowFlag.LumenGlobalIllumination 0', 'ShowFlag.LumenGlobalIllumination 1')):
            run(off)
            yield from look()
            run(on)
        run('quit')
        return
    yield from shoot(outside, lambda: planet.cave_point(me(), 500.0, 150.0))
    track = []
    C.results['track'] = track
    x, stuck = 0.0, 0.0
    last = me()
    heading = [None]

    def push(dt):
        # On foot the stick goes through the character's own movement input, every frame.
        if heading[0]:
            pawn.add_movement_input(heading[0], 1.0, False)
    C.hooks.append(push)
    def against_the_wall():
        # The player's own view, back to the rock: the camera is pushed into the head, which must not fill the screen.
        along = planet.cave_point(me(), x + 250.0, half) - me()
        side = unreal.Vector(-along.y, along.x, 0.0).normal()
        start = me()
        heading[0] = side
        yield 4.0
        heading[0] = None
        pc.set_control_rotation(unreal.MathLibrary.make_rot_from_x(side * -1.0))
        yield 1.5
        eye = pc.player_camera_manager.get_camera_location()
        body = pawn.get_component_by_class(unreal.SkeletalMeshComponent)
        C.results['wall'] = {'walked_cm': round((me() - start).length()), 'eye_to_head_cm': round((eye - body.get_socket_location('head')).length()),
                             'hidden_from_own_view': body.get_editor_property('owner_no_see')}
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
        yield 1.5

    shots = {1500.0: (2100.0, -200.0, 180.0, 150.0), 2600.0: (2000.0, 3000.0, 190.0, 110.0), 3600.0: (3500.0, 2500.0, 210.0, 90.0), 4600.0: (4000.0, 5000.0, 180.0, 120.0)}
    while x < LENGTH - 600.0 and stuck < 6.0:
        goal = planet.cave_point(me(), x + 250.0, half)
        if (goal - me()).length() < 260.0:
            x += 100.0
            if x in shots:
                heading[0] = None
                yield 0.5
                a, b, ha, hb = shots[x]
                if os.environ.get('STREAM'):
                    if x > 1500.0:
                        continue
                    # All from here: the player stands behind, out of the picture. Eye: X, share of the way to the stream, height.
                    for ex, near, eh, tx, th in ((2450.0, -0.3, 170.0, 2750.0, 130.0), (2800.0, -0.2, 150.0, 2750.0, 150.0), (3150.0, 0.0, 170.0, 3700.0, 0.0),
                                                 (4000.0, 0.6, 150.0, 4500.0, 0.0), (5250.0, 0.2, 170.0, 5650.0, 0.0)):
                        def eye():
                            axis = planet.cave_point(me(), ex, eh)
                            side = planet.cave_stream_point(me(), ex) - planet.cave_point(me(), max(ex, 2750.0), 0.0)
                            return axis + unreal.Vector(side.x, side.y, 0.0) * near
                        yield from shoot(eye, lambda: planet.cave_stream_point(me(), tx) + unreal.Vector(0.0, 0.0, th))
                    continue
                yield from shoot(lambda: planet.cave_point(me(), a, ha), lambda: planet.cave_point(me(), b, hb))
                if x == 2600.0:
                    yield from against_the_wall()
            if int(x) % 500 == 0:
                p = me()
                track.append({'x_m': x / 100.0, 'feet_under_ground_m': round((planet.ground_at(p) - planet.altitude_at(p) + half) / 100.0, 2),
                              'movement': str(pawn.get_components_by_class(unreal.CharacterMovementComponent)[0].get_editor_property('movement_mode').name)})
                C.save()
            continue
        aim = goal - me()
        heading[0] = unreal.Vector(aim.x, aim.y, 0.0).normal()
        pc.set_control_rotation(unreal.MathLibrary.make_rot_from_x(heading[0]))
        yield 0.1
        stuck = 0.0 if (me() - last).length() > 5.0 else stuck + 0.1
        last = me()
    heading[0] = None
    C.results['reached_m'] = x / 100.0
    C.results['stuck'] = stuck >= 6.0
    C.results['sky_light_inside'] = round(unreal.GameplayStatics.get_all_actors_of_class(w, unreal.SkyLight)[0].light_component.get_editor_property('intensity'), 3)
    yield from shoot(lambda: planet.cave_point(me(), 4900.0, 200.0), lambda: planet.cave_point(me(), 5900.0, 120.0))
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
