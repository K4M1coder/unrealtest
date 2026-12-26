"""Every change of view, frame by frame (C12, T286): boarding, leaving at speed, orbit, falls, getting up. For each passage, the worst step of
the eye told from the body it follows, in cm and as a share of its distance, and the worst turn in degrees. The mouse is still.
Run: sh Scripts/agent/view_look.sh -> Saved/view_<r>.json"""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    camera = unreal.GameplayStatics.get_player_camera_manager(w, 0)
    run = lambda c: unreal.SystemLibrary.execute_console_command(w, c)
    fleet = lambda kind: next((v for v in planet.get_vehicle_pawns() if v and (v.get_editor_property('kind').name if isinstance(v, unreal.PlanetCraft) else 'CHAOS') == kind), None)
    run('planet.Weather 0')
    planet.set_editor_property('vehicle_damage', False)
    rows = C.results['passages'] = {}
    row, last = [None], [None]

    def tick(dt):
        body = pc.get_controlled_pawn()
        if not body or dt <= 0:
            return
        eye, turn, at, speed = camera.get_camera_location(), camera.get_camera_rotation(), body.get_actor_location(), body.get_velocity()
        before, last[0] = last[0], (eye, turn, at, body)
        if row[0] is None or before is None:
            return
        far = max(300.0, (eye - at).length())
        # The same body: told from it. Another one: in the world, less the way it goes.
        step = ((eye - at) - (before[0] - before[2])).length() if body == before[3] else (eye - before[0] - speed * dt).length()
        a, b = turn.get_forward_vector(), before[1].get_forward_vector()
        angle = math.degrees(math.acos(max(-1.0, min(1.0, a.dot(b)))))
        r = row[0]
        r['frames'] += 1
        if step > r['step_cm']:
            r.update(step_cm=round(step, 1), share=round(step / far, 3), at_frame=r['frames'])
        r['turn_deg'] = round(max(r['turn_deg'], angle), 1)
    C.hooks.append(tick)

    def begin(name):
        row[0] = rows[name] = dict(frames=0, step_cm=0.0, share=0.0, turn_deg=0.0)

    def passage(name, act, seconds=1.5):
        begin(name)
        yield 0.2
        act()
        yield 0.25
        if os.environ.get('SHOTS'):
            run('HighResShot 1')
        yield seconds
        row[0] = None
        C.save()

    pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=-12.0, yaw=60.0))
    yield 2.0
    yield from passage('standing', lambda: None)
    for kind in ('MOTORBIKE', 'CHAOS', 'HELICOPTER', 'PLANE', 'HYBRID'):
        v = fleet(kind)
        if not v:
            rows[kind] = 'absent'
            continue
        yield from passage(kind + ' board', lambda: comp.enter_vehicle(v))
        if kind in ('PLANE', 'HYBRID', 'HELICOPTER'):
            v.set_actor_location(v.get_actor_location() + unreal.Vector(0, 0, 80000.0), False, True)
            yield 1.0
        unreal.PlanetInput.pretend_pad(V(0, 0), V(0, 0), 1.0, 0.0)
        yield 4.0
        rows[kind + ' speed_ms'] = round(v.get_velocity().length() / 100.0, 1)
        yield from passage(kind + ' leave at speed', comp.exit_vehicle)
        unreal.PlanetInput.pretend_pad(V(0, 0), V(0, 0), 0.0, 0.0)
        if kind == 'PLANE':
            yield from passage('ragdoll in the fall', comp.toggle_ragdoll, 2.5)
            yield from passage('up again in the fall', comp.toggle_ragdoll)
        unreal.PlanetInput.clear_simulation()
        comp.respawn()
        yield 8.0
        pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=-12.0, yaw=60.0))
        yield 1.0
    yield from passage('ragdoll', comp.toggle_ragdoll, 3.0)
    yield from passage('getting up', comp.toggle_ragdoll)
    yield 1.0
    yield from passage('to orbit', lambda: comp.set_orbit_view(True), 3.0)
    yield from passage('from orbit', lambda: comp.set_orbit_view(False), 3.0)
    begin('fall of 60 m and landing')
    comp.lift_to(max(0.0, planet.ground_at(pawn.get_actor_location())) + 6000.0)
    yield 0.3
    begin('fall of 60 m and landing')
    yield 7.0
    row[0] = None
    C.save()
    run('quit')


C.start(scenario)
