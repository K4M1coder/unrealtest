"""R146, R147: axe, fire, bow, rod, torch, used through the same code as the player's button, filmed from the front and from the side.
Run: sh Scripts/agent/gear_look.sh; pictures in Saved/Screenshots, figures in Saved/gear_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    gear = pawn.get_components_by_class(unreal.PlanetGearComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.Weather 0')
    run('planet.SmoothView 0')
    run('planet.Sun 0')
    only = [k for k in os.environ.get('ONLY', '').split(',') if k]
    rows = C.results['gear'] = {}
    kind_of = lambda v: v.get_editor_property('kind').name if isinstance(v, unreal.PlanetCraft) else ''
    cam = next(v for v in planet.get_vehicle_pawns() if v and kind_of(v) == 'PLANE')
    arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    for p, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False), ('enable_camera_rotation_lag', False),
                     ('socket_offset', V(0, 0, 0)), ('target_offset', V(0, 0, 0))):
        arm.set_editor_property(p, value)
    cam.set_actor_enable_collision(False)
    cam.set_actor_hidden_in_game(True)
    seat = [None]

    def hold(dt):
        """Rides beside the character: (ahead, aside, up, height aimed at), or a place in the world."""
        if not seat[0]:
            return
        ahead, aside, up, high = seat[0]
        at = pawn.get_actor_location() + V(0, 0, high)
        eye = at + pawn.get_actor_forward_vector() * ahead + pawn.get_actor_right_vector() * aside + V(0, 0, up)
        rot = unreal.MathLibrary.find_look_at_rotation(eye, at)
        cam.set_actor_location_and_rotation(eye, rot, False, True)
        arm.set_world_rotation(rot, False, True)
        pc.set_view_target_with_blend(cam, 0.0)
    C.hooks.append(hold)

    def sun(pitch, yaw):
        for light in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            light.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw), False)

    def upright():
        """A fall at the arrival would leave the body on the ground."""
        if comp.get_editor_property('action') == unreal.PlanetAction.RAGDOLL:
            unreal.log_warning('GEAR fell at the arrival')
            comp.toggle_ragdoll()
        yield 2.5

    def away():
        """The player's own view, for what is judged from there."""
        seat[0] = None
        pc.set_view_target_with_blend(pawn, 0.0)

    def shots(n, every):
        for _ in range(n):
            run('HighResShot 1')
            yield every

    wants = lambda k: not only or k in only
    look = lambda yaw, pitch=0.0: pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw))

    if wants('AXE'):
        comp.teleport_to_direction(planet.find_biome('Forest').normal())
        yield 16.0
        sun(-48.0, 40.0)
        # In front of the nearest tree that is not a giant.
        trees = [t for t in planet.get_trees_near(pawn.get_actor_location(), 6000.0) if 5.0 < t.scale3d.x < 22.0]
        here = pawn.get_actor_location()
        trees.sort(key=lambda t: (t.translation - here).length())
        tree = trees[0]
        side = (here - tree.translation)
        side.z = 0.0
        spot = tree.translation + side.normal() * 105.0
        spot.z += 110.0
        pawn.set_actor_location(spot, False, True)
        yaw = unreal.MathLibrary.find_look_at_rotation(spot, tree.translation).yaw
        pawn.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw), True)
        look(yaw)
        gear.take(1)
        seat[0] = (120.0, 260.0, 40.0, 20.0)
        yield 1.5
        yield from shots(1, 0.3)
        row = rows['axe'] = {'height_m': round(tree.scale3d.x, 1)}
        felled = planet.get_editor_property('felled_count') if hasattr(planet, 'felled_count') else None
        for blow in range(40):
            gear.pretend(True)
            yield 0.1
            gear.pretend(False)
            if blow in (0, 1):
                yield from shots(7, 0.13)
            else:
                yield 1.0
            if gear.get_counts()[0] > 0:
                break
            if blow == 20:
                pass
        row['blows'] = gear.get_counts()[3]
        row['wood'] = gear.get_counts()[0]
        yield 0.5
        yield from shots(2, 0.6)
        C.save()
    if wants('FIRE'):
        if not wants('AXE'):
            comp.teleport_to_direction(planet.find_biome('Grassland').normal())
            yield 14.0
        gear.give_wood(12)
        gear.take(0)
        sun(-4.0, 60.0)
        yield 3.0
        lit = False
        for turn in range(12):
            pawn.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=turn * 30.0), True)
            yield 0.2
            lit = gear.kindle()
            if lit:
                break
            pawn.add_actor_world_offset(V(120, 60, 60), False, True)
            yield 0.8
        rows['fire'] = {'lit': lit}
        yield 9.0
        seat[0] = (60.0, 330.0, 40.0, -40.0)
        yield 0.5
        yield from shots(2, 0.4)
        seat[0] = (330.0, 60.0, 10.0, -50.0)
        yield 0.5
        yield from shots(1, 0.4)
        sun(25.0, 60.0)   # night
        yield 6.0
        yield from shots(2, 0.5)
        seat[0] = (-300.0, 260.0, 120.0, -30.0)
        yield 0.5
        yield from shots(1, 0.5)
        run('planet.Weather 1')
        yield 60.0
        rows['fire']['alight_after_60s_rain'] = gear.get_counts()[5]
        run('planet.Weather 0')
        C.save()
    if wants('LAMP'):
        comp.teleport_to_direction(planet.find_biome('Forest').normal())
        yield 12.0
        sun(25.0, 60.0)
        yield 5.0
        gear.take(0)
        gear.set_lamp(True)
        seat[0] = (230.0, -130.0, 20.0, 30.0)
        yield 1.0
        yield from shots(1, 0.5)
        away()
        yield 1.5
        yield from shots(1, 0.5)
        gear.take(2)
        seat[0] = (230.0, -130.0, 20.0, 30.0)
        yield 1.0
        yield from shots(1, 0.5)
        gear.set_lamp(False)
        rows['lamp'] = True
    if wants('BOW'):
        comp.teleport_to_direction(planet.find_biome('Savanna').normal())
        yield 14.0
        yield from upright()
        sun(-42.0, 40.0)
        gear.take(2)
        look(30.0)
        seat[0] = (170.0, -260.0, 20.0, 30.0)
        yield 1.5
        yield from shots(1, 0.3)
        gear.pretend(True)
        yield 0.25
        yield from shots(1, 0.35)
        yield 0.6
        yield from shots(1, 0.35)
        seat[0] = (260.0, 60.0, 10.0, 40.0)
        yield 0.4
        yield from shots(1, 0.35)
        gear.pretend(False)
        yield from shots(2, 0.15)
        # At a beast: brought within sixty metres of one, aimed at it from there.
        fauna = planet.get_components_by_class(unreal.PlanetFaunaComponent)[0]
        away()
        row = rows['bow'] = {'shots': 0}
        for _ in range(14):
            here = pawn.get_actor_location()
            beast = fauna.nearest_animal(here, (os.environ.get('BEAST') or 'Gazelle'))
            if beast.length() < 1.0:
                break
            gap = beast - here
            gap.z = 0.0
            if gap.length() > 2500.0:
                spot = beast - gap.normal() * 1800.0
                up = spot - planet.get_actor_location()
                pawn.set_actor_location(planet.get_actor_location() + up.normal() * (planet.radius + planet.ground_at(spot) + 100.0), False, True)
                yield 0.6
            seen, clock = None, unreal.GameplayStatics.get_time_seconds(w)
            for step in range(14):
                beast = fauna.nearest_animal(pawn.get_actor_location(), (os.environ.get('BEAST') or 'Gazelle'))
                # Ahead of it, as one must: where it will be when the arrow gets there.
                now, was = unreal.GameplayStatics.get_time_seconds(w), clock
                pace = (beast - seen) / (now - was) if seen and now > was else V(0, 0, 0)
                seen, clock = beast, now
                if pace.length() < 2000.0:
                    beast = beast + pace * ((beast - pawn.get_actor_location()).length() / 5000.0)
                eye = pc.player_camera_manager.get_camera_location()
                look(unreal.MathLibrary.find_look_at_rotation(eye, beast + V(0, 0, 25)).yaw, unreal.MathLibrary.find_look_at_rotation(eye, beast + V(0, 0, 25)).pitch)
                gear.pretend(step < 13)
                yield 0.09
            row['shots'] += 1
            row.setdefault('ranges_m', []).append(round((beast - pawn.get_actor_location()).length() / 100.0, 1))
            if row['shots'] == 1:
                yield from shots(1, 0.1)
            yield 0.9
            row['hits'] = gear.get_counts()[4]
            row['down'] = fauna.get_down_count()
            if row['down']:
                break
        yield 0.5
        yield from shots(1, 0.4)
        row['species'] = fauna.get_species_shown()
        C.save()
    if wants('ROD'):
        comp.teleport_to_direction(planet.find_biome('water:shore').normal())
        yield 14.0
        yield from upright()
        sun(-42.0, 40.0)
        gear.take(3)
        # Towards the open water.
        here = pawn.get_actor_location()
        best = max(range(0, 360, 15), key=lambda a: -planet.ground_at(here + unreal.MathLibrary.get_forward_vector(unreal.Rotator(roll=0, pitch=0, yaw=a)) * 1200.0))
        out = unreal.MathLibrary.get_forward_vector(unreal.Rotator(roll=0, pitch=0, yaw=best))
        for step in range(1, 400):
            # Knee deep at most, with enough water where the line falls.
            if planet.ground_at(here + out * (100.0 * step)) < -45.0 or planet.ground_at(here + out * (100.0 * step + 1500.0)) < -80.0:
                pawn.set_actor_location(here + out * (100.0 * (step - 1)) + V(0, 0, 30), False, True)
                break
        look(best, -8.0)
        # From behind: the line goes where the view looks, and the view is this camera.
        seat[0] = (-420.0, 170.0, 90.0, 60.0)
        yield 1.5
        yield from shots(1, 0.3)
        gear.pretend(True)
        yield 0.1
        gear.pretend(False)
        yield from shots(8, 0.14)
        row = rows['rod'] = {'phases': [], 'float': str(gear.get_places()[1]), 'ground_m': [round(planet.ground_at(pawn.get_actor_location() + out * d) / 100.0, 2) for d in (0.0, 500.0, 1000.0, 1500.0, 2500.0)]}
        yield 2.0
        yield from shots(1, 0.3)
        spent = 0.0
        held = False
        shot = set()
        while spent < 120.0:
            phase, tension, pull, out_m = gear.get_fishing()
            phase = int(phase)
            if not row['phases'] or row['phases'][-1][0] != phase:
                row['phases'].append([phase, round(spent, 1), round(out_m, 1)])
            if phase == 3:
                gear.pretend(not held)
                held = not held
            elif phase == 4:
                held = tension < 0.6 and (pull < 0.6 or tension < 0.3)
                gear.pretend(held)
            else:
                held = False
                gear.pretend(False)
            if phase in (4, 5) and phase not in shot:
                shot.add(phase)
                yield 0.8
                yield from shots(1, 0.2)
            if phase in (5, 6) and spent > 5.0:
                break
            yield 0.05
            spent += 0.05
        gear.pretend(False)
        row['fish'] = gear.get_counts()[1]
    rows['counts'] = list(gear.get_counts())
    C.save()
    run('quit')


C.start(scenario)
