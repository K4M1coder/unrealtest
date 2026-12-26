"""Pad and joystick presets in the game (docs/specs/manette-joystick.md): each craft is asked something by a device that is not there,
and what it does is written down. The joystick's buttons go the whole way, as keys. Run: sh Scripts/agent/controls_look.sh
-> Saved/controls_*.json, pictures of the help and of the menu in Saved/Screenshots."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D
I = unreal.PlanetInput
STICK = 'Essai joystick'


def pad(lx=0, ly=0, rx=0, ry=0, rt=0, lt=0):
    I.pretend_pad(V(lx, ly), V(rx, ry), rt, lt)


def stick(x=0.5, y=0.5, z=1.0, r=0.5, buttons=0, hat=-1, name=STICK):
    I.pretend_stick(name, [x, y, z, r], buttons, hat)


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    comp = pc.get_controlled_pawn().get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda c: unreal.SystemLibrary.execute_console_command(w, c)
    fleet = lambda kind: next((v for v in planet.get_vehicle_pawns() if v and (v.get_editor_property('kind').name if isinstance(v, unreal.PlanetCraft) else 'CHAOS') == kind), None)
    for _ in range(60):
        if fleet('HYBRID') and fleet('CHAOS'): break
        yield 1.0
    told = C.results.setdefault('told', {})

    def state(v):
        if not v: return 'absent'
        s, r = v.get_velocity(), v.get_actor_rotation()
        ahead = s.dot(v.get_actor_forward_vector())
        return dict(ahead_kmh=round(ahead * 0.036, 1), up_ms=round(s.z / 100.0, 1), yaw=round(r.yaw), pitch=round(r.pitch), roll=round(r.roll))

    def tell(name, v):
        told[name] = state(v)
        C.save()

    press = lambda n, **k: stick(buttons=1 << (n - 1), **k)
    run('planet.Sun 0')
    run('planet.Weather 0')
    planet.set_editor_property('vehicle_damage', False)   # no tree is to throw the rider off here
    field = planet.find_biome('Desert').normal()
    planet.move_cars(field)   # the Chaos cars do not follow by themselves
    comp.teleport_to_direction(field); yield 25.0
    for _ in range(60):
        if fleet('HYBRID') and fleet('CHAOS') and fleet('PLANE'): break
        yield 1.0
    pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=-12.0, yaw=0.0))

    # On foot: the joystick is recognised, its seventh button boards nothing here but its twelfth opens the menu.
    stick(); yield 1.0
    stick(x=1.0); yield 0.5
    stick(); yield 0.5
    press(12); yield 0.3
    stick(); yield 2.0
    run('Shot showui'); yield 1.0
    unreal.SystemLibrary.execute_console_command(w, 'planet.MenuPlay ' + str(planet.get_editor_property('seed'))); yield 2.0

    # Wheels.
    for kind in ('MOTORBIKE', 'CHAOS'):
        if kind == 'CHAOS':   # only there within 60 m
            planet.move_cars(field)
            comp.teleport_to_direction(field); yield 12.0
        v = fleet(kind)
        comp.enter_vehicle(v); yield 3.0
        home = v.get_actor_transform() if v else None
        if kind == 'MOTORBIKE':
            pad(rt=1.0); yield 4.0
            tell(kind + ' pad RT', v)
            pad(rt=0.4, lx=0.6); yield 1.5
            tell(kind + ' pad turning right', v)
            run('Shot showui'); yield 0.5
            pad(lt=1.0); yield 3.0
            tell(kind + ' pad LT', v)
            pad(); yield 1.0
            v.set_actor_transform(home, False, True); yield 1.0   # the way ahead was free
        stick(y=0.0); yield 4.0
        tell(kind + ' stick forward', v)
        stick(y=0.2, x=0.8); yield 1.5
        tell(kind + ' stick right', v)
        run('Shot showui'); yield 0.5
        stick(y=1.0); yield 3.0
        tell(kind + ' stick back', v)
        stick(); yield 2.0
        comp.exit_vehicle(); yield 2.0

    # Plane: throttle, nose, then the lever.
    v = fleet('PLANE')
    comp.enter_vehicle(v); yield 3.0
    v.set_actor_location(v.get_actor_location() + unreal.Vector(0, 0, 60000.0), False, True)
    pad(rt=1.0); yield 6.0
    tell('PLANE pad RT', v)
    pad(rt=1.0, ly=-0.5); yield 1.2
    tell('PLANE pad stick back', v)
    run('Shot showui'); yield 0.3
    pad(rt=1.0, lx=0.6); yield 1.5
    tell('PLANE pad stick right', v)
    pad(); yield 3.0
    stick(z=1.0); yield 0.5
    stick(z=0.6); yield 0.5
    for share in (0.7, 0.3):
        stick(z=1.0 - share); yield 9.0
        tell('PLANE lever %.1f' % share, v)
    stick(z=0.7, y=0.7); yield 1.2
    tell('PLANE stick back', v)
    run('Shot showui'); yield 0.5
    stick(z=0.7); yield 1.0
    comp.exit_vehicle(); yield 3.0

    # The ship: up on the triggers, its mode by the second button of the joystick, then turned by it.
    comp.respawn(); yield 6.0
    v = fleet('HYBRID')
    comp.enter_vehicle(v); yield 3.0
    pad(rt=1.0); yield 6.0
    tell('SHIP pad RT', v)
    pad(lx=1.0); yield 2.0
    tell('SHIP pad glides aside', v)
    run('Shot showui'); yield 0.3
    pad(); yield 1.0
    v.set_actor_location(v.get_actor_location() + unreal.Vector(0, 0, 80000.0), False, True); yield 2.0
    stick(); yield 0.5
    press(2); yield 0.3
    stick(); yield 1.0
    told['SHIP six axes after button 2'] = v.is_six_axis()
    stick(z=0.5); yield 3.0
    tell('SHIP lever half', v)
    stick(z=0.5, x=1.0); yield 1.0
    tell('SHIP stick right (roll)', v)
    stick(z=0.5, y=1.0); yield 1.0
    tell('SHIP stick back (nose up)', v)
    run('Shot showui'); yield 0.5
    lights = v.has_lights() if hasattr(v, 'has_lights') else None
    press(8, z=0.5); yield 0.3
    stick(z=0.5); yield 0.5
    told['SHIP lights before, after button 8'] = [lights, v.has_lights() if hasattr(v, 'has_lights') else None]
    press(5, z=0.5); yield 0.3
    stick(z=0.5); yield 3.0
    run('Shot showui'); yield 1.0
    stick(name=''); yield 1.0
    tell('unplugged', v)
    I.clear_simulation()
    yield 1.0
    run('quit')


C.start(scenario)
