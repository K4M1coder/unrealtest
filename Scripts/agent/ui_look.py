"""The menu, the help and the HUD as the player sees them (E1, E6, E14): pictures with the interface in Saved/Screenshots.
Run: sh Scripts/agent/ui_look.sh"""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 12.0
    run('Shot showui'); yield 2.0
    run('planet.MenuPlay'); yield 8.0
    run('Shot showui'); yield 2.0
    run('planet.Fps 0'); yield 1.0
    run('Shot showui'); yield 2.0
    run('planet.Fps 1'); yield 1.0
    sim = lambda x=0.0, y=0.0, jump=False, down=False, boost=False: unreal.PlanetInput.simulate(
        unreal.Vector2D(x, y), jump, down, boost, False, False)
    # On foot, long after the start: the help must have gone by itself.
    yield 12.0
    forward = lambda dt: pawn.add_movement_input(pawn.get_actor_forward_vector(), 1.0)
    C.hooks.append(forward); yield 3.0
    run('Shot showui'); yield 1.0
    C.hooks.remove(forward)
    car = next((v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft)
                and v.get_editor_property('kind').name == 'HELICOPTER'), None)
    if car:
        comp.enter_vehicle(car); yield 4.0
        run('Shot showui'); yield 2.0
        comp.exit_vehicle(); yield 2.0
    road = next((v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)), None)
    if road:
        comp.enter_vehicle(road); yield 1.0
        drive = road.get_component_by_class(unreal.ChaosWheeledVehicleMovementComponent)
        for _ in range(16):
            drive.set_handbrake_input(False)
            drive.set_throttle_input(1.0)
            yield 0.25
        run('Shot showui'); yield 1.0
        drive.set_throttle_input(0.0)
        comp.exit_vehicle(); yield 2.0
    # Swimming, then under until the air runs low.
    comp.teleport_to_direction(planet.find_biome('water:warmsea').normal()); yield 15.0
    run('Shot showui'); yield 1.0
    sim(down=True); yield 4.0
    run('Shot showui')
    for _ in range(240):
        sim(down=planet.altitude_at(pawn.get_actor_location()) > -900.0)
        if comp.get_breath() < 0.2:
            break
        yield 0.5
    unreal.log('UI_LOOK breath %.2f under %s' % (comp.get_breath(), comp.is_underwater()))
    run('Shot showui'); yield 1.0
    unreal.PlanetInput.clear_simulation()
    # In orbit: floating with the thrusters on, then falling back and braking.
    edge = max(0.0, min(885000.0, 0.015 * planet.get_editor_property('radius')) - 20000.0) + 60000.0
    comp.lift_to(edge + 40000.0); yield 4.0
    unreal.log('UI_LOOK breath in the suit %.2f' % comp.get_breath())
    sim(1.0, 0.0, boost=True); yield 2.0
    run('Shot showui'); yield 1.0
    unreal.PlanetInput.clear_simulation(); yield 4.0
    run('Shot showui'); yield 1.0
    comp.lift_to(edge - 15000.0); yield 5.0
    sim(jump=True); yield 1.0
    run('Shot showui'); yield 1.0
    unreal.PlanetInput.clear_simulation()
    run('quit')


C.start(scenario)
