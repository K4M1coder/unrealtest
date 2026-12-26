"""Outfits (C13) and loose cloth (C15): wears each outfit in turn, seen from the front and from behind, then runs in the
cape and notes how far the cloth streams out standing, in the wind and running. Run: sh Scripts/agent/outfit_look.sh;
pictures in Saved/Screenshots, figures in Saved/outfit_<r>.json. DAYLIGHT=1 puts the sun over the place (pictures only)."""
import math, os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    yield 18.0
    outfit = pawn.get_components_by_class(unreal.PlanetOutfitComponent)[0]
    if os.environ.get('DAYLIGHT'):
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-42.0, yaw=pawn.get_actor_rotation().yaw + 150.0), False)
        yield 2.0
    cam = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE'][0]
    arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    arm.set_editor_property('target_arm_length', 0.0)
    for flag in ('do_collision_test', 'enable_camera_lag', 'enable_camera_rotation_lag'):
        arm.set_editor_property(flag, False)
    for offset in ('socket_offset', 'target_offset'):
        arm.set_editor_property(offset, unreal.Vector(0.0, 0.0, 0.0))
    arm.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, True)
    cam.set_actor_hidden_in_game(True)
    cam.set_actor_enable_collision(False)
    view = [None]

    def follow(dt):
        # Around the character: degrees from its front, distance, height of the eye and of the aim over its middle.
        if view[0]:
            turn, far, eye_up, aim_up = view[0]
            yaw = math.radians(pawn.get_actor_rotation().yaw + turn)
            at = pawn.get_actor_location()
            eye = at + unreal.Vector(math.cos(yaw) * far, math.sin(yaw) * far, eye_up)
            rot = unreal.MathLibrary.make_rot_from_x((at + unreal.Vector(0.0, 0.0, aim_up) - eye).normal())
            cam.set_actor_location_and_rotation(eye, rot, False, True)
            arm.set_world_rotation(rot, False, True)
    C.hooks.append(follow)

    def hangs():
        # From straight down, degrees, for each loose cloth.
        return [round(math.degrees(math.acos(max(-1.0, min(1.0, -h.z / max(h.length(), 1.0))))), 1) for h in outfit.get_hangs()]

    pc.set_view_target_with_blend(cam, 0.0)
    rows = []
    C.results['outfits'] = rows
    for i in range(5):
        run('planet.Outfit %d' % i)
        for turn in (28.0, 165.0):
            view[0] = (turn, 230.0, 45.0, 10.0)
            yield 3.0
            run('HighResShot 1')
            yield 1.5
        rows.append({'name': outfit.get_outfit_name(), 'hang_deg': hangs()})
        C.save()

    def sample(seconds):
        out = []
        t = 0.0
        while t < seconds:
            yield 0.1
            t += 0.1
            h = hangs()
            out.append(max(h) if h else 0.0)
        C.results['last'] = {'mean': round(sum(out) / len(out), 1), 'min': min(out), 'max': max(out)}

    run('planet.Outfit 2')
    yield 2.0
    yield from sample(6.0)
    C.results['standing'] = C.results.pop('last')
    ahead = pawn.get_actor_forward_vector()
    push = lambda dt: pawn.add_movement_input(ahead, 1.0, False)
    C.hooks.append(push)
    view[0] = (115.0, 340.0, 20.0, 0.0)
    yield 2.5
    run('HighResShot 1')
    yield 1.0
    yield from sample(3.0)
    C.results['running'] = C.results.pop('last')
    C.results['speed_m_s'] = round(pawn.get_velocity().length() / 100.0, 1)
    view[0] = (200.0, 320.0, 40.0, 0.0)
    yield 1.0
    run('HighResShot 1')
    yield 1.5
    C.hooks.remove(push)
    yield 2.0
    for name, text in (('frozen_ms', 'planet.Cloth 0'), ('moving_ms', 'planet.Cloth 1'), ('frozen_again_ms', 'planet.Cloth 0')):
        run(text)
        yield 1.5
        start = len(C.frames)
        yield 6.0
        times = sorted(f[1] for f in C.frames[start:])
        C.results[name] = round(times[len(times) // 2] * 1000.0, 2)
    C.save()
    run('quit')


C.start(scenario)
