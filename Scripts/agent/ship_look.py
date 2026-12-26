"""The jets of the ship and its trail (R118), seen from beside and from behind: hover, cruise, afterburner, then the afterburner at night.
Run: sh Scripts/agent/ship_look.sh -> pictures in Saved/Screenshots."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    comp = pc.get_controlled_pawn().get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    ship = next(v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'HYBRID')
    comp.enter_vehicle(ship)
    yield 2.0
    sim = unreal.PlanetInput.simulate
    run = lambda c: unreal.SystemLibrary.execute_console_command(w, c)
    # Any small actor of ours will carry the eye: a test block, hidden, with the camera of its view target.
    eye = unreal.PlanetInput.spawn_test_wall(w, ship.get_actor_location(), unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True)
    eye.set_actor_enable_collision(False)
    beside = [(-750.0, -850.0, 120.0)]

    def follow(dt):
        # One frame behind at 200 m/s is 3 m: aim where the ship will be.
        at = ship.get_actor_location() + ship.get_velocity() * dt
        f, r, u = ship.get_actor_forward_vector(), ship.get_actor_right_vector(), ship.get_actor_up_vector()
        x, y, z = beside[0]
        eye.set_actor_location_and_rotation(at + f * x + r * y + u * z, unreal.MathLibrary.find_look_at_rotation(f * x + r * y + u * z, f * -150.0 + u * 60.0), False, True)

    def shot(own=False):
        pc.set_view_target_with_blend(ship if own else eye, 0.0)


    C.hooks.append(follow)
    sim(V(0, 0), True, False, False, False, False); yield 5.0
    sim(V(0, 0), False, False, False, False, False); yield 1.5
    shot(); yield 0.7
    run('HighResShot 1'); yield 0.7
    sim(V(0, 0), False, False, False, False, True); yield 0.2
    sim(V(1, 0), False, False, False, False, False); yield 4.0
    run('HighResShot 1'); yield 0.7
    sim(V(1, 0), False, False, True, False, False); yield 3.0
    run('HighResShot 1'); yield 0.7
    shot(True); yield 1.5
    run('HighResShot 1'); yield 0.7
    beside[0] = (-1800.0, -1100.0, 500.0); shot(); yield 0.7
    run('HighResShot 1'); yield 0.7
    run('planet.Sun 0')
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=25.0, yaw=40.0), False)
    beside[0] = (-750.0, -850.0, 120.0); yield 4.0
    run('HighResShot 1'); yield 1.0
    fx = ship.get_components_by_class(unreal.PlanetVehicleFx)[0]
    C.results['fx'] = [fx.describe(), fx.get_alive()]
    C.results['speed'] = round(ship.get_velocity().length() / 100.0)
    C.results['burn'] = [round(b, 2) for b in ship.get_burn()]
    C.save()
    unreal.PlanetInput.clear_simulation()
    run('quit')


C.start(scenario)
