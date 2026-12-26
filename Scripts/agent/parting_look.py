"""G4 (T064): plants giving way to a walker and a slow car, and swinging back. Run: python Scripts/agent/survey.py parting
Filmed from a fixed place at 30 images per second of game time. PARTING_SITES=Grassland:walk,Grassland:car,Forest:walk."""
import math, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

SITES = [v.split(':') for v in os.environ.get('PARTING_SITES', 'Grassland:walk,Grassland:car,Forest:walk').split(',')]


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    mpc = unreal.load_asset('/Game/ProceduralPlanet/Explorer/MPC_PlanetWind')
    run('planet.Weather 0')
    crafts = {v.get_editor_property('kind').name: v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft)}
    eye_craft = crafts['SUBMARINE']

    def patches():
        out = []
        for i in range(12):
            v = unreal.MaterialLibrary.get_vector_parameter_value(w, mpc, 'Part%d' % i)
            if v.a > 0.0:
                out.append((math.floor(v.a), round((v.a % 1.0 - 0.5) / 0.45, 2)))
        return out

    def film(at, eye):
        look = unreal.MathLibrary.find_look_at_rotation(eye, at)
        arm = eye_craft.get_component_by_class(unreal.SpringArmComponent)
        for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                            ('socket_offset', unreal.Vector()), ('target_offset', unreal.Vector())):
            arm.set_editor_property(prop, value)
        eye_craft.set_actor_hidden_in_game(True)
        eye_craft.set_actor_enable_collision(False)
        eye_craft.set_actor_location_and_rotation(eye, look, False, True)
        arm.set_world_rotation(look, False, True)
        pc.set_view_target_with_blend(eye_craft, 0.0)

    C.results['runs'] = runs = []
    for site, kind in SITES:
        comp.teleport_to_direction(planet.find_biome(site).normal())
        yield 15.0
        way = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0, 0, pawn.get_actor_rotation().yaw))
        side = unreal.MathLibrary.get_right_vector(unreal.Rotator(0, 0, pawn.get_actor_rotation().yaw))
        up = unreal.Vector(0, 0, 1)
        p = pawn.get_actor_location()
        pc.set_control_rotation(pawn.get_actor_rotation())
        spot = p + way * 350.0
        spot = spot + up * (planet.ground_at(spot) - planet.altitude_at(spot))
        body = pawn
        if kind == 'car':
            body = crafts['CAR']
            body.set_actor_location_and_rotation(p + up * 300.0, unreal.MathLibrary.make_rot_from_xz(way, up), False, True)
            entered = comp.enter_vehicle(body)
            yield 1.0
            p = pawn.get_actor_location()
            start = p - way * 250.0
            start = start + up * (planet.ground_at(start) - planet.altitude_at(start) + 30.0)
            body.launch(start, unreal.MathLibrary.make_rot_from_xz(way, up), 0.0, False)
            yield 3.0
            p = body.get_actor_location()
            spot = p + way * 500.0
            spot = spot + up * (planet.ground_at(spot) - planet.altitude_at(spot))
        far = 700.0 if kind == 'car' else 330.0
        eye = spot - side * far * 0.8 + way * far * 0.5
        eye = eye + up * (planet.ground_at(eye) - planet.altitude_at(eye) + (260.0 if kind == 'car' else 190.0))
        film(spot + up * 20.0, eye)
        yield 2.0
        run('t.OverrideFPS 30')
        run('r.DumpingMovie 240')
        most = [0]
        hook = lambda dt: most.__setitem__(0, max(most[0], len(patches())))
        C.hooks.append(hook)
        t0 = unreal.GameplayStatics.get_time_seconds(w)
        if kind == 'car':
            # Slower than what mows the grass (PlanetDetail::Mows).
            def push(dt):
                if unreal.GameplayStatics.get_time_seconds(w) - t0 < 3.0:
                    unreal.PlanetInput.simulate(unreal.Vector2D(0.6 if body.get_velocity().length() < 300.0 else 0.0, 0), False, False, False, False, False)
                else:
                    unreal.PlanetInput.simulate(unreal.Vector2D(0, 0), True, False, False, False, False)
            C.hooks.append(push)
        else:
            C.walking[0] = pawn
        while unreal.GameplayStatics.get_time_seconds(w) - t0 < 3.0:
            yield 0.05
        C.walking[0] = None
        moving = patches()
        while unreal.GameplayStatics.get_time_seconds(w) - t0 < (8.5 if kind == 'car' else 9.0):
            yield 0.05
        C.hooks.remove(hook)
        if kind == 'car':
            C.hooks.remove(push)
            unreal.PlanetInput.clear_simulation()
        run('t.OverrideFPS 0')
        runs.append({'site': site, 'kind': kind, 'most': most[0], 'moving': moving, 'after': patches(),
                     'moved_m': round((body.get_actor_location() - p).length() / 100.0, 1)})
        C.save()
        yield 2.0
        pc.set_view_target_with_blend(pawn, 0.0)
    C.results['complete'] = True
    C.save()
    run('quit')


C.start(scenario)
