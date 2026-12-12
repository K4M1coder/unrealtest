"""Measures the sea and the flight in a standalone game, one CSV profile each, then quits.
Run: see docs/PERF.md (the game is started with -ExecCmds="py .../perf_scenes.py")."""
import unreal

WARMUP, MEASURE = 15.0, 15.0


def world():
    for w in unreal.ObjectIterator(unreal.World):
        if unreal.GameplayStatics.get_player_controller(w, 0):
            return w


def cmd(w, text):
    unreal.SystemLibrary.execute_console_command(w, text)


def scenario():
    yield WARMUP
    w = world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    plane = next(v for v in planet.get_vehicle_pawns()
                 if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE')

    # Sea: swimming over deep water.
    water = None
    here = planet.direction_at(pawn.get_actor_location())
    side = here.cross(unreal.Vector(0.3, 0.5, 0.8)).normal()
    for ring in range(1, 400):
        d = (here + side * (ring * 0.008)).normal()
        if planet.get_height_at(d) < -1200:
            water = d
            break
    comp.teleport_to_direction(water)
    yield WARMUP
    unreal.log('PERF sea alt=%.0f' % planet.altitude_at(pawn.get_actor_location()))
    cmd(w, 'csvprofile start')
    yield MEASURE
    cmd(w, 'csvprofile stop')
    yield 3

    # Flight: full throttle take-off.
    comp.respawn()
    yield 8
    comp.enter_vehicle(plane)
    yield 2
    unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), False, False, True, False, False)
    yield 5
    unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), True, False, True, False, False)
    yield 6
    unreal.PlanetInput.simulate(unreal.Vector2D(1, 0), False, False, True, False, False)
    unreal.log('PERF flight alt=%.0f airborne=%s' % (planet.altitude_at(plane.get_actor_location()), plane.is_airborne()))
    cmd(w, 'csvprofile start')
    yield MEASURE
    unreal.log('PERF flight_end alt=%.0f' % planet.altitude_at(plane.get_actor_location()))
    cmd(w, 'csvprofile stop')
    yield 3
    cmd(w, 'quit')


steps = scenario()
wait = [0.0]


def tick(dt):
    wait[0] -= dt
    if wait[0] > 0 or not world():
        return
    try:
        wait[0] = next(steps)
    except StopIteration:
        unreal.unregister_slate_post_tick_callback(handle)


handle = unreal.register_slate_post_tick_callback(tick)
