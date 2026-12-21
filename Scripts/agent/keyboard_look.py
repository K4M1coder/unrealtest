"""Exercise printed movement keys through PlayerController on foot and in a Chaos car."""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C


def scenario():
    yield 20.0
    world = C.world()
    pc = unreal.GameplayStatics.get_player_controller(world, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.ProceduralPlanet)[0]
    C.results.update(radius_cm=planet.get_editor_property('radius'), tests=[])

    def send(command):
        unreal.SystemLibrary.execute_console_command(world, 'planet.TestKeyboard ' + command)

    for mode in ('foot', 'car'):
        if mode == 'car':
            cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
            car = min(cars, key=lambda v: (v.get_actor_location() - pawn.get_actor_location()).length())
            # Move only the test character into reach. Let the printed key select and enter the car.
            side = car.get_actor_location() + car.get_actor_right_vector() * 230
            side.z += planet.ground_at(side) - planet.altitude_at(side) + 110
            pawn.set_actor_location(side, False, True)
            yield 1.5
            send('press E')
            yield 0.15
            send('release E')
            yield 2.0
            C.results['entered_by_key'] = pc.get_controlled_pawn() == car
            if not C.results['entered_by_key']:
                raise RuntimeError('E did not enter the nearest Chaos car')
            drive = car.get_component_by_class(unreal.ChaosWheeledVehicleMovementComponent)
        for layout, keys in [(0, 'ZQ'), (2, 'WA'), (1, 'ZQ')]:
            send('layout %d' % layout)
            yield 0.6
            for index, key in enumerate(keys):
                send('press ' + key)
                yield 0.55
                if mode == 'foot':
                    velocity = pawn.get_velocity()
                    axes = unreal.MathLibrary.get_forward_vector(pc.get_control_rotation()), unreal.MathLibrary.get_right_vector(pc.get_control_rotation())
                    value = velocity.dot(axes[index]) * (-1 if index else 1)
                    passed = value > 50
                else:
                    value = -drive.get_steering_input() if index else drive.get_throttle_input()
                    passed = value > 0.4
                send('release ' + key)
                C.results['tests'].append(dict(mode=mode, layout=layout, key=key, value=value, passed=passed))
                C.save()
                yield 0.6
    send('layout 0')
    yield 0.6
    send('press E')
    yield 0.15
    send('release E')
    yield 1.5
    C.results['exited_by_key'] = pc.get_controlled_pawn() == pawn
    if not C.results['exited_by_key']:
        raise RuntimeError('E did not return control to the character')
    C.results['passed'] = all(t['passed'] for t in C.results['tests'])
    C.save()
    unreal.SystemLibrary.execute_console_command(world, 'quit')


C.start(scenario)
