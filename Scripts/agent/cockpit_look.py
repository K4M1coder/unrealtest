"""The cockpit of the ship (docs/specs/cockpit.md): parked, a hand on a button, hover, a banked turn, high up, at night, between worlds;
then what the hologram costs, on and off in turn. Run: sh Scripts/agent/cockpit_look.sh -> pictures in Saved/Screenshots, Saved/cockpit_*.json."""
import sys, time
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V = unreal.Vector2D
FLIGHT, COURSE, LIGHTS, HOLO, RANGE, EXIT = range(6)


def median(values):
    values = sorted(values)
    return round(values[len(values) // 2] * 1000.0, 2) if values else None


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    comp = pc.get_controlled_pawn().get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    space = planet.get_editor_property('systems')
    hybrid = lambda: next((v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'HYBRID'), None)
    for _ in range(60):   # the fleet comes once the ground is there
        if hybrid(): break
        yield 1.0
    ship = hybrid()
    run = lambda c: unreal.SystemLibrary.execute_console_command(w, c)
    sim, turn = unreal.PlanetInput.simulate, unreal.PlanetInput.simulate_turn
    suns = [a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight)]
    told = C.results.setdefault('steps', {})

    def shot(name):
        cockpit = ship.get_cockpit()
        told[name] = [round(v, 3) for v in cockpit.describe()] + [round(ship.get_velocity().length() / 100.0), cockpit.get_aimed()]
        C.save()
        run('HighResShot 1')

    run('planet.Sun 0')
    comp.enter_vehicle(ship); yield 3.0
    ship.set_inside(True); yield 3.0
    shot('parked'); yield 1.0
    comp.push_button(LIGHTS); yield 0.22
    shot('hand'); yield 1.5
    sim(V(0, 0), True, False, False, False, False); yield 6.0
    sim(V(0, 0), False, False, False, False, False); yield 2.0
    shot('hover'); yield 1.0
    # Six axes keep the attitude they are given: start well above the ground, and level out by hand after the turn.
    def lift(metres):
        ship.set_actor_location_and_rotation(ship.get_actor_location() + unreal.Vector(0, 0, metres * 100.0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=ship.get_actor_rotation().yaw), False, True)
    lift(800.0); yield 3.0
    comp.push_button(FLIGHT); yield 1.0
    sim(V(1, 0), False, False, False, False, False); turn(0.35, 0.05, 0.25); yield 2.5
    shot('turn'); yield 0.5
    turn(0.0, 0.0, 0.0); lift(0.0); yield 3.0
    shot('cruise'); yield 0.7
    comp.push_button(RANGE); yield 2.5
    shot('wider'); yield 0.7
    # Cost: the same flight, the hologram out and back three times.
    cost = {True: [], False: []}
    for lap in range(6):
        on = lap % 2 == 0
        if ship.get_cockpit().has_hologram() != on: comp.push_button(HOLO)
        yield 1.5
        start = time.perf_counter()
        yield 3.0
        cost[on].append(median([d for t, d in C.frames if t > start]))
    C.results['frame_ms'] = {'with': cost[True], 'without': cost[False]}
    C.save()
    if not ship.get_cockpit().has_hologram(): comp.push_button(HOLO)
    lift(0.0)
    for sun in suns: sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=25.0, yaw=40.0), False)
    yield 6.0
    shot('night'); yield 1.0
    ship.set_actor_location(ship.get_actor_location() + unreal.Vector(0, 0, 6.0e6), False, True); yield 6.0
    sim(V(0, 0), False, False, False, False, False)
    shot('space'); yield 1.0
    near = min((b for b in range(space.get_body_count()) if b != space.get_reference()), key=lambda b: (space.get_body_centre(b) - ship.get_actor_location()).length())
    ship.set_course(near); yield 8.0
    shot('course'); yield 1.0
    run('Shot showui'); yield 2.0   # the ring round the goal is drawn over the picture
    unreal.PlanetInput.clear_simulation()
    run('quit')


C.start(scenario)
