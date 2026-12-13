"""Scripted play test, run while PIE is active: sh Scripts/agent/ue.sh Scripts/agent/playtest.py
Drives the player with simulated input and logs PLAYTEST lines; screenshots go to Saved/Screenshots/playtest_*."""
import builtins
import math
import unreal

V2 = unreal.Vector2D


def game():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()


class Ctx:
    def __init__(self):
        self.world = game()
        self.pc = unreal.GameplayStatics.get_player_controller(self.world, 0)
        self.pawn = self.pc.get_controlled_pawn()
        self.comp = self.pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
        self.move = self.pawn.get_component_by_class(unreal.CharacterMovementComponent)
        self.planet = unreal.GameplayStatics.get_all_actors_of_class(self.world, unreal.ProceduralPlanet)[0]

    def input(self, x=0.0, y=0.0, jump=False, crouch=False, boost=False, interact=False, mode=False):
        unreal.PlanetInput.simulate(V2(x, y), jump, crouch, boost, interact, mode)

    def action(self):
        return self.comp.get_editor_property('action').name

    def altitude(self):
        return self.planet.altitude_at(self.pawn.get_actor_location())

    def log(self, label, extra=''):
        unreal.log('PLAYTEST %-22s action=%-8s alt=%.0f speed=%.0f %s' % (
            label, self.action(), self.altitude(), self.pawn.get_velocity().length(), extra))

    def shot(self, name):
        unreal.SystemLibrary.execute_console_command(
            self.world, 'HighResShot 1280x720 filename=playtest_%s' % name)

    def find(self, wanted):
        """A planet direction whose height satisfies wanted(height), closest to where we stand."""
        here = self.planet.direction_at(self.pawn.get_actor_location())
        side = here.cross(unreal.Vector(0.3, 0.5, 0.8)).normal()
        other = here.cross(side)
        for ring in range(1, 400):
            angle = ring * 0.008
            for step in range(36):
                a = step * math.pi / 18
                d = (here * math.cos(angle) + (side * math.cos(a) + other * math.sin(a)) * math.sin(angle)).normal()
                if wanted(self.planet.get_height_at(d)):
                    return d
        return None


def slide(c):
    c.comp.respawn()
    yield 3
    c.pawn.set_actor_rotation(unreal.Rotator(yaw=90), False)
    for _ in range(12):
        c.pawn.add_movement_input(unreal.Vector(0, 1, 0), 1.0)
        yield 0.05
    c.move.set_editor_property('velocity', unreal.Vector(0, 750, 0))
    c.input(crouch=True)
    yield 0.4
    c.log('slide_start')
    c.shot('slide')
    yield 0.4
    c.log('slide_0.8s')
    c.input(jump=True)
    yield 0.15
    c.log('slide_hop')
    c.input()
    yield 2


def swim(c):
    water = c.find(lambda h: h < -1200)
    unreal.log('PLAYTEST water_found=%s' % (water is not None))
    if water is None:
        return
    c.input()
    c.comp.teleport_to_direction(water)
    yield 5
    c.log('swim_surface')
    c.input(x=1)
    yield 3
    c.log('swim_forward')
    c.pc.set_control_rotation(unreal.Rotator(pitch=-20, yaw=c.pawn.get_actor_rotation().yaw + 90))
    yield 1
    c.shot('swim')
    yield 1
    c.input(x=0.4, crouch=True)
    yield 3
    c.log('dive', 'underwater=%s breath=%.2f' % (c.comp.is_underwater(), c.comp.get_breath()))
    c.shot('dive')
    yield 1
    c.input(jump=True)
    yield 4
    c.input()
    yield 2
    c.log('resurface', 'underwater=%s breath=%.2f' % (c.comp.is_underwater(), c.comp.get_breath()))
    c.input()


def test_wall(c, ahead=130):
    """A 7 m block `ahead` cm in front of the player (its centre), facing it."""
    c.comp.respawn()
    yield 3
    base = c.pawn.get_actor_location()
    wall = unreal.PlanetInput.spawn_test_wall(c.world, base + unreal.Vector(0, ahead, 100),
                                               unreal.Rotator(), unreal.Vector(4, 0.6, 7))
    c.planet.add_rider(wall)  # carried along if the world is recentred
    c.pawn.set_actor_rotation(unreal.Rotator(yaw=90), False)
    c.pc.set_control_rotation(unreal.Rotator(yaw=90))
    yield 1
    return wall, unreal.Vector(0, 1, 0)


def clear_shot(c, name):
    """A shot with the vegetation hidden: the chase camera often ends up inside a tree."""
    unreal.SystemLibrary.execute_console_command(c.world, 'showflag.InstancedStaticMeshes 0')
    yield 0.1
    c.shot(name)
    yield 0.2
    unreal.SystemLibrary.execute_console_command(c.world, 'showflag.InstancedStaticMeshes 2')


def climb(c):
    c.input()
    wall, forward = yield from test_wall(c)
    start = c.altitude()
    c.pawn.jump()
    c.input(x=1, jump=True)
    for _ in range(14):
        c.pawn.add_movement_input(forward, 1.0)
        yield 0.05
    c.log('climb_start')
    yield 0.8
    c.log('climbing', 'gained=%.0f' % (c.altitude() - start))
    yield from clear_shot(c, 'climb')
    yield 3
    c.log('climb_top', 'gained=%.0f' % (c.altitude() - start))
    c.input(crouch=True)
    yield 2
    c.input()
    wall.destroy_actor()
    # Wall bounce: fly at a wall, then press jump again.
    wall, forward = yield from test_wall(c, 260)
    base = c.pawn.get_actor_location()
    c.move.set_movement_mode(unreal.MovementMode.MOVE_FALLING)
    c.move.set_editor_property('velocity', forward * 650 + unreal.Vector(0, 0, 300))
    for _ in range(60):  # press once close to the wall, while still moving into it
        yield 0.0
        if (c.pawn.get_actor_location() - base).dot(forward) > 130:
            break
    c.input(jump=True)
    yield 0.08
    v = c.pawn.get_velocity()
    c.log('wall_bounce', 'away=%.0f vz=%.0f' % (-v.dot(forward), v.z))
    c.input()
    yield 2
    wall.destroy_actor()


def space(c):
    c.comp.respawn()
    yield 3
    c.input()
    c.comp.lift_to(95000)
    yield 1
    c.log('eva_enter')
    c.input(jump=True)
    yield 3
    c.log('eva_thrust_up')
    c.input()
    yield 3
    c.log('eva_drift')
    c.shot('eva')
    yield 1
    c.comp.lift_to(68000)
    yield 4
    c.log('reentry_falling')
    c.input(jump=True)
    yield 25
    c.log('reentry_braked')
    ground = c.planet.ground_at(c.pawn.get_actor_location())
    c.comp.lift_to(max(0.0, ground) + 2000)
    c.input(jump=True)
    yield 8
    c.log('landed')
    c.input()


def tour(c):
    """Walks around the planet by 40 m hops: recentring, gravity and streaming."""
    c.comp.respawn()
    yield 3
    c.input()
    travelled = 0.0
    lowest = 1e9
    for hop in range(120):
        here = c.pawn.get_actor_location()
        ahead = here + unreal.Vector(0, 4000, 0)
        direction = c.planet.direction_at(ahead)
        c.move.set_editor_property('velocity', unreal.Vector(0, 0, 0))
        c.pawn.set_actor_location(c.planet.surface_point(direction, 120.0), False, True)
        travelled += 40.0
        yield 0.5
        up = c.planet.up_at(c.pawn.get_actor_location())
        lowest = min(lowest, up.z)
        unreal.log('PLAYTEST hop %d' % hop)
        if hop % 30 == 29:
            c.log('tour_%dm' % travelled, 'up.z=%.4f action=%s' % (up.z, c.action()))
            c.shot('tour_%d' % hop)
    unreal.log('PLAYTEST tour_result metres=%.0f worst_up=%.4f instances=%d' % (travelled, lowest, c.planet.get_instance_count()))


def hold(c, seconds, **actions):
    """Feeds GASP's own input actions (keys never reach Enhanced Input in a scripted run)."""
    # Python has no accessor for local player subsystems: take the live instance.
    subsystem = next(s for s in unreal.ObjectIterator(unreal.EnhancedInputLocalPlayerSubsystem)
                     if not s.get_name().startswith('Default__'))
    spent = 0.0
    while spent < seconds:
        for name, value in actions.items():
            action = unreal.load_asset('/Game/Input/IA_%s' % name)
            subsystem.inject_input_vector_for_action(action, unreal.Vector(*value), [], [])
        yield 0.0
        spent += unreal.GameplayStatics.get_world_delta_seconds(c.world)


def gait(c):
    """On foot: run, sprint, crouch, jump, then a low and a high obstacle."""
    def state(label, extra=''):
        capsule = c.pawn.get_component_by_class(unreal.CapsuleComponent)
        c.log(label, 'capsule=%.0f %s' % (capsule.get_scaled_capsule_half_height(), extra))

    c.comp.respawn()
    yield 4
    forward = {'Move': (0.0, 1.0, 0.0)}
    yield from hold(c, 1.5, **forward)
    state('gait_run_1.5s')
    yield from hold(c, 1.5, **forward)
    state('gait_run_3s')
    c.shot('run')
    yield from hold(c, 3.0, Sprint=(1.0, 0.0, 0.0), **forward)
    state('gait_sprint')
    yield 1
    yield from hold(c, 0.1, Crouch=(1.0, 0.0, 0.0))
    yield 0.5
    yield from hold(c, 2.0, **forward)
    state('gait_crouch')
    c.shot('crouch')
    yield 0.3
    yield from hold(c, 0.1, Crouch=(1.0, 0.0, 0.0))
    yield 1
    start = c.altitude()
    yield from hold(c, 0.1, Jump=(1.0, 0.0, 0.0))
    yield 0.3
    state('gait_jump', 'gained=%.0f' % (c.altitude() - start))
    yield 2
    for label, height in (('vault', 100.0), ('mantle', 200.0)):
        c.comp.respawn()
        yield 4
        base = c.pawn.get_actor_location()
        yaw = c.pawn.get_actor_rotation().yaw
        c.pc.set_control_rotation(unreal.Rotator(yaw=yaw))
        ahead = c.pawn.get_actor_forward_vector()
        thick = 0.3 if label == 'vault' else 2.0
        centre = base + ahead * (250.0 + thick * 50.0) + unreal.Vector(0, 0, height / 2 - 90.0)
        wall = unreal.PlanetInput.spawn_test_wall(c.world, centre, unreal.Rotator(yaw=yaw - 90),
                                                  unreal.Vector(3, thick, height / 100.0))
        c.planet.add_rider(wall)
        yield 0.5
        start = c.altitude()
        for _ in range(3):
            yield from hold(c, 0.4, **forward)
        c.input(x=1, jump=True)  # the same key also drives our climb
        yield from hold(c, 0.1, Jump=(1.0, 0.0, 0.0), **forward)
        yield from hold(c, 0.4, **forward)
        c.shot(label)
        yield from hold(c, 1.6, **forward)
        c.input()
        state('gait_%s' % label, 'gained=%.0f travelled=%.0f' % (
            c.altitude() - start, (c.pawn.get_actor_location() - base).length()))
        wall.destroy_actor()


def find_vehicle(c, wanted):
    for vehicle in c.planet.get_vehicle_pawns():
        if isinstance(vehicle, unreal.PlanetCraft):
            if vehicle.get_editor_property('kind').name == wanted:
                return vehicle
        elif wanted == 'CAR':
            return vehicle
    return None


def open_water(c, boat):
    """Turns the boat towards the heading with the longest run of water, so the test measures sailing."""
    here = boat.get_actor_location()
    def run_of(yaw):
        ahead = unreal.Vector(math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0)
        for step in range(1, 21):
            if c.planet.get_height_at(c.planet.direction_at(here + ahead * (step * 600.0))) > -60.0:
                return step
        return 21
    yaw = max(range(0, 360, 10), key=run_of)
    boat.set_actor_rotation(unreal.Rotator(yaw=yaw), True)
    unreal.log('PLAYTEST boat_heading yaw=%d water_m=%d' % (yaw, (run_of(yaw) - 1) * 6))


def vehicles(c):
    for wanted in ('CAR', 'HYBRID', 'PLANE', 'BOAT'):
        c.comp.respawn()
        yield 6
        vehicle = find_vehicle(c, wanted)
        if vehicle is None:
            unreal.log('PLAYTEST missing_%s' % wanted)
            continue
        name = vehicle.get_class().get_name()
        craft = isinstance(vehicle, unreal.PlanetCraft)
        if craft:
            name = vehicle.get_editor_property('kind').name
        c.input()
        entered = c.comp.enter_vehicle(vehicle)
        yield 2
        if name == 'BOAT':
            open_water(c, vehicle)
            yield 0.5
        start = vehicle.get_actor_location()
        unreal.log('PLAYTEST enter_%s ok=%s' % (name, entered))
        if craft:
            c.input(x=1, boost=True)
        else:
            motor = vehicle.get_component_by_class(unreal.ChaosWheeledVehicleMovementComponent)
        for second in range(5):
            if not craft:
                motor.set_handbrake_input(False)
                motor.set_throttle_input(1.0)
            yield 1
            if not craft:
                unreal.log('PLAYTEST car_%d speed=%.0f rpm=%.0f gear=%d up=%.2f ground_gap=%.0f' % (
                    second, motor.get_forward_speed(), motor.get_engine_rotation_speed(), motor.get_current_gear(),
                    vehicle.get_actor_up_vector().z,
                    c.planet.altitude_at(vehicle.get_actor_location()) - c.planet.ground_at(vehicle.get_actor_location())))
        here = vehicle.get_actor_location()
        unreal.log('PLAYTEST drive_%s speed=%.0f moved=%.0f alt=%.0f' % (
            name, vehicle.get_velocity().length(), (here - start).length(), c.planet.altitude_at(here)))
        c.shot('vehicle_%s' % name)
        if name == 'PLANE':
            c.input(x=1, jump=True, boost=True)
            yield 6
            unreal.log('PLAYTEST fly_PLANE airborne=%s alt=%.0f' % (vehicle.is_airborne(), c.planet.altitude_at(vehicle.get_actor_location())))
            c.shot('flight')
        if name == 'HYBRID':
            c.input(mode=True)
            yield 0.3
            c.input(x=1, jump=True)
            yield 5
            unreal.log('PLAYTEST fly_HYBRID airborne=%s alt=%.0f' % (vehicle.is_airborne(), c.planet.altitude_at(vehicle.get_actor_location())))
        c.input()
        if not craft:
            motor.set_throttle_input(0.0)
        yield 1
        c.comp.exit_vehicle()
        yield 3
        c.log('exit_%s' % name)


def drift(c):
    """The same hard turn with and without handbrake: the slip angle must open up with it."""
    start = None
    for handbrake in (False, True):
        c.comp.respawn()
        yield 8
        car = find_vehicle(c, 'CAR')
        if start is None:
            start = car.get_actor_transform()
        else:  # same parking spot, same run-up
            car.set_actor_transform(start, False, True)
        c.input()
        c.comp.enter_vehicle(car)
        yield 2
        motor = car.get_component_by_class(unreal.ChaosWheeledVehicleMovementComponent)
        motor.set_handbrake_input(False)
        for _ in range(5):
            motor.set_throttle_input(1.0)
            yield 0.5
        entry = motor.get_forward_speed()
        c.input(jump=handbrake)
        motor.set_steering_input(1.0)
        motor.set_handbrake_input(handbrake)
        slip = 0.0
        for _ in range(8):
            motor.set_throttle_input(1.0)
            yield 0.15
            v = car.get_velocity()
            if v.length() > 250:
                slip = max(slip, math.degrees(math.acos(max(-1.0, min(1.0, v.normal().dot(car.get_actor_forward_vector()))))))
        unreal.log('PLAYTEST drift handbrake=%s entry=%.0f slip_deg=%.0f up=%.2f' % (handbrake, entry, slip, car.get_actor_up_vector().z))
        motor.set_steering_input(0.0)
        motor.set_handbrake_input(False)
        motor.set_throttle_input(0.0)
        c.input()
        yield 2
        c.comp.exit_vehicle()
        yield 2


def run(names):
    scenarios = [globals_[n] for n in names]

    def sequence():
        context = Ctx()
        for scenario in scenarios:
            try:
                yield from scenario(context)
            except Exception as error:  # one broken scenario must not hide the others
                unreal.log_error('PLAYTEST %s failed: %r' % (scenario.__name__, error))
        unreal.PlanetInput.clear_simulation()
        unreal.log('PLAYTEST done')

    steps = sequence()
    wait = [0.0]

    def tick(dt):
        if not game():
            unreal.unregister_slate_post_tick_callback(handle)
            return
        wait[0] -= dt
        if wait[0] > 0:
            return
        try:
            wait[0] = next(steps)
        except StopIteration:
            unreal.unregister_slate_post_tick_callback(handle)

    handle = unreal.register_slate_post_tick_callback(tick)


globals_ = {f.__name__: f for f in (slide, swim, climb, space, tour, vehicles, drift, gait)}
run(getattr(builtins, 'playtest_only', None) or ['gait', 'slide', 'tour', 'swim', 'climb', 'vehicles', 'drift', 'space'])
