"""C19: the parachute. From 900 m up: fall, open, stow in mid-fall, open again, turn, flare, land; pictures and figures.
Run: sh Scripts/agent/chute_look.sh; pictures in Saved/Screenshots, figures in Saved/chute_<r>.json."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V2 = unreal.Vector2D


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    press = lambda x=0.0, y=0.0: unreal.PlanetInput.simulate(V2(x, y), False, False, False, False, False)
    rows = C.results['rows'] = []
    top = lambda: (planet.altitude_at(pawn.get_actor_location()) - planet.ground_at(pawn.get_actor_location())) / 100.0

    def note(name):
        c = comp.get_parachute()
        v = pawn.get_velocity()
        rows.append({'when': name, 'over_m': round(top(), 1), 'open': round(c.x, 2), 'sink_ms': round(c.y, 1), 'load': round(c.z, 2),
                     'body_ms': round(v.length() / 100.0, 1), 'down_ms': round(-v.z / 100.0, 1), 'help': comp.get_strip_text()[:120]})
        C.save()

    def film(name, count=1, gap=0.4):
        for _ in range(count):
            note(name)
            run('HighResShot 1')
            yield gap

    run('planet.Weather 0')
    comp.teleport_to_direction(planet.find_biome('Grassland').normal())
    yield 18.0
    comp.lift_to(planet.ground_at(pawn.get_actor_location()) + 75000.0)
    yield 5.0
    yield from film('fall', 2)
    rows.append({'opened': comp.toggle_parachute()})
    yield 0.25
    yield from film('opening', 4, 0.25)
    yield 3.0
    yield from film('glide', 2)
    rows.append({'stowed': comp.toggle_parachute()})
    yield 1.5
    yield from film('stowed', 2)
    yield 2.0
    rows.append({'again': comp.toggle_parachute()})
    yield 3.0
    press(0.0, 1.0)
    yield 2.0
    yield from film('turn', 2)
    press(1.0, 0.0)
    yield 3.0
    yield from film('dive', 1)
    press()
    end = 170.0
    while top() > 60.0 and end > 0.0:
        end -= 0.25
        yield 0.25
    yield from film('low', 1)
    while top() > 9.0 and end > 0.0:
        end -= 0.05
        yield 0.05
    press(-1.0, 0.0)
    yield 0.6
    yield from film('flare', 3, 0.3)
    yield 1.5
    press()
    yield from film('down', 3, 1.0)
    # Beside the ground it must refuse, and in space.
    rows.append({'refused_on_ground': not comp.toggle_parachute()})
    C.save()
    run('quit')


C.start(scenario)
