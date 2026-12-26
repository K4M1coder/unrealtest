"""Probe the collision immediately ahead of a short +X walk at the Beach lookup point.

Run with AgentMode and bounded timeouts. Results describe the first blocking
capsule trace on the Pawn profile; a hit is evidence of geometry, not by itself
proof that the geometry caused the low speed in the earlier run.
"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals()
                else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def describe_hit(hit):
    if hit is None:
        return {'hit': False}
    values = hit.to_tuple()
    component = values[10]
    mesh = component.get_editor_property('static_mesh') if isinstance(component, unreal.StaticMeshComponent) else None
    return {'hit': True, 'values': [str(value) for value in values],
            'static_mesh': mesh.get_path_name() if mesh else None, 'export_text': hit.export_text()}


def scenario():
    yield 3.0
    w = C.world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    planet.set_editor_property('radius', C.RADIUS)
    yield 12.0
    direction = planet.find_biome('Beach')
    if direction.length() < 0.5:
        raise RuntimeError('Beach lookup returned no direction')
    comp.teleport_to_direction(direction.normal())
    yield 10.0
    moving = [True]

    def drive(dt):
        if moving[0]:
            pawn.add_movement_input(unreal.Vector(1, 0, 0), 1.0, False)

    C.hooks.append(drive)
    start = pawn.get_actor_location()
    yield 8.0
    moving[0] = False
    end = pawn.get_actor_location()
    traces = []
    for height in (0.0, 50.0, 100.0):
        origin = end + unreal.Vector(0, 0, height)
        hit = unreal.SystemLibrary.capsule_trace_single_by_profile(
            w, origin, origin + unreal.Vector(200, 0, 0), 25.0, 35.0, 'Pawn',
            False, [pawn], unreal.DrawDebugTrace.NONE, True)
        traces.append({'height_cm': height, 'hit': describe_hit(hit)})
    C.results.update({'method': 'Beach lookup, +X input for 8 s, Pawn profile capsule traces 2 m ahead',
                      'net_m': round((end - start).length() / 100.0, 2), 'traces': traces,
                      'complete': True})
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
