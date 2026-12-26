"""R144: the map at four widths and the goal it leaves in the world, filmed in the running game.
Run: sh Scripts/agent/map_look.sh; pictures in Saved/Screenshots, figures in Saved/map_<r>.json."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.Weather 0')

    def shots(wait=0.6):
        # With the interface, unlike HighResShot.
        run('shot showui')
        yield wait
    rows = C.results['map'] = {}
    for place in ('start', 'water:shore'):
        if place != 'start':
            comp.teleport_to_direction(planet.find_biome(place).normal())
            yield 14.0
        for width in (628.0, 60.0, 6.0, 1.0):
            comp.show_map(True, width)
            yield 6.0
            yield from shots()
        comp.show_map(False)
        yield 0.5
    # A goal two kilometres off, looked at.
    here = pawn.get_actor_location() - planet.get_actor_location()
    ahead = pawn.get_actor_forward_vector()
    goal = here + ahead * 200000.0
    local = planet.get_actor_transform().inverse_transform_direction(goal).normal()
    comp.mark_place(local, 'essai')
    yield 1.0
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(here, goal))
    yield 1.5
    yield from shots()
    comp.show_map(True, 6.0)
    yield 5.0
    yield from shots()
    comp.show_map(False)
    rows['done'] = True
    C.save()
    run('quit')


C.start(scenario)
