"""Camera displacement beyond pawn travel, excluding teleports and setup frames."""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C


def scenario():
    yield 18.0
    world = C.world()
    pc = unreal.GameplayStatics.get_player_controller(world, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.ProceduralPlanet)[0]
    camera = unreal.GameplayStatics.get_player_camera_manager(world, 0)
    C.results.update(radius_cm=planet.get_editor_property('radius'), runs={})
    previous = None
    run = None

    def begin(name):
        nonlocal run, previous
        previous = None
        run = dict(frames=0, peak_cm=0, states=[])
        C.results['runs'][name] = run

    def tick(dt):
        nonlocal previous
        if run is None:
            return
        eye, pos = camera.get_camera_location(), pawn.get_actor_location()
        state = [comp.get_editor_property('action').name, comp.is_underwater()]
        if not run['states'] or state != run['states'][-1][1:]:
            run['states'].append([run['frames'], *state])
        if previous:
            jump = (eye - previous[0]).length() - (pos - previous[1]).length()
            if jump > run['peak_cm']:
                run.update(peak_cm=round(jump, 3), peak_frame=run['frames'])
        run['frames'] += 1
        previous = eye, pos

    def controls(x=0, jump=False, down=False):
        unreal.PlanetInput.simulate(unreal.Vector2D(x, 0), jump, down, False, False, False)

    C.hooks.append(tick)
    controls()
    base = pawn.get_actor_location()
    wall = unreal.PlanetInput.spawn_test_wall(world, base + unreal.Vector(0, 130, 100),
                                              unreal.Rotator(), unreal.Vector(4, 0.6, 7))
    planet.add_rider(wall)
    pawn.set_actor_rotation(unreal.Rotator(yaw=90), False)
    pc.set_control_rotation(unreal.Rotator(yaw=90))
    yield 2.0
    begin('wall')
    pawn.jump()
    controls(1, True)
    for _ in range(14):
        pawn.add_movement_input(unreal.Vector(0, 1, 0), 1.0)
        yield 0.05
    yield 4.0
    controls(down=True)
    yield 1.0
    controls()
    yield 1.0
    run = None
    C.save()
    wall.destroy_actor()
    comp.respawn()
    yield 3.0
    # Approach the threshold in free flight. Leave the setup teleport outside the interval.
    boundary = max(0, min(885000, 0.015 * C.results['radius_cm']) - 20000) + 60000
    comp.lift_to(boundary - 300)
    yield 0.4
    begin('space')
    pawn.launch_character(unreal.Vector(0, 0, 1500), True, True)
    yield 3.0
    run = None
    C.save()
    comp.lift_to(max(0, planet.ground_at(pawn.get_actor_location())) + 1800)
    controls(jump=True)
    yield 0.4
    begin('landing')
    yield 5.0
    controls()
    run = None
    C.save()
    comp.teleport_to_direction(planet.find_biome('water:warmsea').normal())
    # Start above water, with enough air time to let the teleport settle before measuring entry.
    comp.lift_to(1200)
    yield 0.4
    begin('swim')
    yield 4.0
    controls(0.5, down=True)
    yield 3.0
    controls(jump=True)
    yield 5.0
    controls()
    yield 2.0
    run = None
    C.save()
    unreal.SystemLibrary.execute_console_command(world, 'quit')


C.start(scenario)

