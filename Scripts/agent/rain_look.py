"""G28: does the rain and the snow stay in sight while one moves? Standing, running, driving a car, flying low; each time pictures, the share
of drops asked for and the streak each draws. The sun is held still. ONLY=stand,run,drive,fly and SKY=1,2 (1 rain, 2 snow) keep some.
Run: sh Scripts/agent/rain_look.sh; pictures in Saved/Screenshots, figures in Saved/rain_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V2, V3 = unreal.Vector2D, unreal.Vector


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    press = lambda x=0.0, y=0.0, jump=False, boost=False: unreal.PlanetInput.simulate(V2(x, y), jump, False, boost, False, False)
    yield 15.0
    rows = C.results['rows'] = []
    only = [k for k in os.environ.get('ONLY', '').split(',') if k]
    skies = [int(k) for k in os.environ.get('SKY', '1,2').split(',')]
    places = {1: os.environ.get('RAIN_AT', 'Grassland'), 2: 'Snow'}

    def note(name):
        at = pc.get_controlled_pawn().get_actor_location()
        falling = pawn.get_component_by_class(unreal.PlanetFalling)
        shown = falling.get_shown() if falling else V2(0, 0)
        rows.append({'when': name, 'speed_ms': round(pc.get_controlled_pawn().get_velocity().length() / 100.0, 1), 'over_m': round((planet.altitude_at(at) - planet.ground_at(at)) / 100.0),
                     'amount': round(shown.x, 2), 'streak_cm': round(shown.y)})
        C.save()

    def film(name, count=3):
        note(name)
        for _ in range(count):
            run('HighResShot 1')
            yield 0.7
        note(name)

    for sky in skies:
        run('planet.Weather %d' % sky)
        home = planet.find_biome(places[sky])
        comp.teleport_to_direction(home.normal())
        yield 14.0
        kind = {1: 'rain', 2: 'snow'}[sky]
        if not only or 'stand' in only:
            yield from film(kind + ' stand')
        if not only or 'run' in only:
            C.walking[0] = pawn
            pawn.character_movement.set_editor_property('max_walk_speed', 700.0)
            yield 3.0
            yield from film(kind + ' run')
            C.walking[0] = None
            yield 1.0
        if not only or 'drive' in only:
            planet.move_cars(planet.direction_at(pawn.get_actor_location() + V3(1500, 0, 0)))
            yield 8.0
            # Made anew beside the player: the old ones are gone.
            cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
            unreal.log('RAIN cars: %d' % len(cars))
            cars.sort(key=lambda v: (v.get_actor_location() - pawn.get_actor_location()).length())
            if cars and comp.enter_vehicle(cars[0]):
                yield 4.0
                # The wheels of the car model take their throttle straight.
                wheels = cars[0].get_component_by_class(unreal.ChaosWheeledVehicleMovementComponent)
                for _ in range(60):
                    wheels.set_handbrake_input(False)
                    wheels.set_throttle_input(0.7)
                    yield 0.1
                yield from film(kind + ' drive')
                wheels.set_throttle_input(0.0)
                wheels.set_brake_input(1.0)
                yield 1.0
                comp.exit_vehicle()
                yield 3.0
        if not only or 'fly' in only:
            craft = next((v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'HYBRID'), None)
            if craft and comp.enter_vehicle(craft):
                yield 4.0
                press(0.0, 0.0, True)
                yield 3.0
                press(1.0)
                yield 3.0
                yield from film(kind + ' fly')
                press()
                comp.exit_vehicle()
                yield 3.0
        unreal.PlanetInput.clear_simulation()
    run('quit')


C.start(scenario)
