"""R142: the ship goes into the sea, runs under it, floats and leaves again, in both ways of flying; each frame is measured.
Run: sh Scripts/agent/ship_sea_look.sh; pictures in Saved/Screenshots, figures in Saved/ship_sea_<r>.json."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V2 = unreal.Vector2D


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    comp = pc.get_controlled_pawn().get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    ship = next(v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'HYBRID')
    sim = unreal.PlanetInput.simulate
    run = lambda c: unreal.SystemLibrary.execute_console_command(w, c)
    run('planet.Weather 0')
    # Deep sea: the nearest place with at least 60 m of water, in the frame of the planet, which turns under the player.
    way = planet.find_biome('water:shore').normal()
    side = way.cross(unreal.Vector(0.3, 0.5, 0.8)).normal(); other = way.cross(side)
    import math
    deep = lambda d: planet.get_ground_height(d) if hasattr(planet, 'get_ground_height') else planet.ground_at(unreal.MathLibrary.transform_location(planet.get_actor_transform(), d * planet.radius))
    best = None
    for far in (0.01, 0.02, 0.04, 0.08, 0.16, 0.3):
        for k in range(24):
            a = k * math.pi / 12.0
            d = (way + (side * math.cos(a) + other * math.sin(a)) * far).normal()
            if best is None or deep(d) < best[0]:
                best = (deep(d), d)
        if best[0] < -6000.0:
            break
    comp.teleport_to_direction(best[1])
    yield 12.0
    pawn = pc.get_controlled_pawn()
    ship.set_actor_location(pawn.get_actor_location() + unreal.Vector(0, 0, 2500.0), False, True)
    comp.enter_vehicle(ship)
    yield 1.0
    ship.set_actor_location(ship.get_actor_location() + unreal.Vector(0, 0, 1500.0), False, True)
    rows = C.results['ship'] = {'bottom_m': round(best[0] / 100.0), 'track': []}
    yield 5.0
    seen = dict(t=0.0, at=None, v=None, worst=0.0, cam=None, jump=0.0)

    def watch(dt):
        """The way of the ship from one frame to the next, and the camera against it: a cut shows as a jump."""
        at, v = ship.get_actor_location() - planet.get_actor_location(), ship.get_velocity()
        cam = pc.player_camera_manager.get_camera_location() - ship.get_actor_location()
        if seen['cam'] is not None and dt > 0:
            seen['jump'] = max(seen['jump'], (cam - seen['cam']).length())
        seen['cam'] = cam
        seen['t'] += dt
    C.hooks.append(watch)

    def note(name):
        v = ship.get_velocity()
        deep = planet.sea_height_at(ship.get_actor_location()) - planet.altitude_at(ship.get_actor_location()) if hasattr(planet, 'sea_height_at') else -((ship.get_actor_location() - planet.get_actor_location()).length() - planet.radius)
        rows['track'].append([name, round(deep / 100.0, 1), round(v.length() / 100.0, 1), round(ship.get_wet(), 2), round(seen['jump'])])
        seen['jump'] = 0.0

    def shot(name):
        note(name)
        run('HighResShot 1')
        yield 0.4
    none = V2(0, 0)
    yield from shot('air')
    # Straight down into it.
    sim(none, False, True, False, False, False)
    for _ in range(100):
        yield 0.05
        if ship.get_wet() > 0.02:
            break
    for i in range(4):
        yield from shot('entry%d' % i)
    yield 2.0
    yield from shot('under')
    sim(V2(1, 0), False, False, False, False, False)
    yield 5.0
    yield from shot('ahead')
    sim(V2(1, 0), False, False, True, False, False)
    yield 5.0
    yield from shot('boost')
    comp_view = ship.set_inside(True) if hasattr(ship, 'set_inside') else None
    yield 1.0
    yield from shot('cabin')
    if hasattr(ship, 'set_inside'):
        ship.set_inside(False)
    sim(none, False, False, False, False, False)
    yield 4.0
    note('held')
    # Up and out.
    sim(none, True, False, False, False, False)
    for _ in range(400):
        yield 0.05
        if ship.get_wet() < 0.9:
            break
    for i in range(3):
        yield from shot('exit%d' % i)
    yield 2.0
    # Down again, let go: it must float.
    sim(none, False, True, False, False, False)
    for _ in range(400):
        yield 0.05
        if ship.get_wet() > 0.3:
            break
    sim(none, False, False, False, False, False)
    yield 7.0
    yield from shot('afloat')
    # Six axes: a shallow dive at speed.
    sim(none, True, False, False, False, False)
    yield 4.0
    sim(none, False, False, False, False, True)
    yield 0.2
    sim(V2(1, 0), False, False, False, False, False)
    yield 4.0
    note('six fast')
    sim(V2(1, 0), False, True, False, False, False)
    for _ in range(400):
        yield 0.05
        if ship.get_wet() > 0.02:
            break
    for i in range(3):
        yield from shot('six entry%d' % i)
    yield 3.0
    yield from shot('six under')
    sim(V2(1, 0), True, False, False, False, False)
    for _ in range(600):
        yield 0.05
        if ship.get_wet() < 0.5:
            break
    yield from shot('six exit')
    yield 2.0
    note('six air')
    C.save()
    unreal.PlanetInput.clear_simulation()
    run('quit')


C.start(scenario)
