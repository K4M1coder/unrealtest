"""The ship must stay in the picture all the way up to space and back (R116): where it is on the screen, every frame.
0,0 is the middle, 1 the edge. Run: sh Scripts/agent/climb_look.sh -> Saved/climb_10000000.json, pictures in Saved/Screenshots."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    ship = next(v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'HYBRID')
    comp.enter_vehicle(ship)
    yield 3.0
    sim = unreal.PlanetInput.simulate
    height = lambda: planet.altitude_at(ship.get_actor_location()) / 100.0
    log = []

    def watch(dt):
        size = pc.get_viewport_size()
        at = pc.project_world_location_to_screen(ship.get_actor_location(), False)
        if isinstance(at, tuple):
            at = at[-1]
        x = y = 9.0     # behind the eye
        if at is not None:
            x, y = at.x / size[0] * 2.0 - 1.0, at.y / size[1] * 2.0 - 1.0
        log.append((round(height()), round(x, 2), round(y, 2), round(ship.get_velocity().length() / 100.0), ship.is_cosmic()))

    def note(name):
        worst = max(log, key=lambda s: max(abs(s[1]), abs(s[2])))
        out = [s for s in log if max(abs(s[1]), abs(s[2])) > 0.85]
        C.results[name] = {'frames': len(log), 'out_of_picture': len(out), 'from_to_m': [out[0][0], out[-1][0]] if out else None,
                           'worst': worst, 'reached_m': round(height()), 'every_40th': log[::max(1, len(log) // 40)]}
        C.save()
        del log[:]

    shoot = lambda: unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    sim(V(0, 0), False, False, False, False, True); yield 0.2
    C.hooks.append(watch)
    sim(V(0, 0), True, False, False, False, False)
    marks = [150, 600, 1200, 1700]
    for _ in range(1200):
        if marks and height() > marks[0]:
            marks.pop(0); shoot()
        if ship.is_cosmic():
            break
        yield 0.1
    yield 2.0
    shoot()
    note('up')
    sim(V(0.65, 0), False, False, False, False, False); yield 12.0
    note('space')
    sim(V(0, 0), False, False, False, False, False)
    unreal.PlanetInput.simulate_turn(0.0, -1.0, 0.0)
    yield 8.0
    note('nose_down')
    unreal.PlanetInput.clear_simulation()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
