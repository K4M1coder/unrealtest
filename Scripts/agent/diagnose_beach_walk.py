"""Probe four independent world-space directions at one biome lookup point.

Each direction starts with a fresh teleport to the same point. Results distinguish
the all-directions-stuck case from an obstacle in the previous forward direction.
Run with AgentMode and bounded timeouts; PERF_NAME selects a fresh output file.
PROBE_BIOME selects the biome (default Beach).
"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals()
                else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

BIOME = os.environ.get('PROBE_BIOME', 'Beach')


def scenario():
    yield 3.0
    w = C.world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    planet.set_editor_property('radius', C.RADIUS)
    C.results.update({'biome_lookup': BIOME,
                      'method': 'same biome lookup point; four separate 8 s world-axis inputs', 'directions': {}})
    yield 12.0
    direction = planet.find_biome(BIOME)
    if direction.length() < 0.5:
        raise RuntimeError(BIOME + ' lookup returned no direction')
    moving = [None]

    def drive(dt):
        if moving[0] is not None:
            pawn.add_movement_input(moving[0], 1.0, False)

    C.hooks.append(drive)
    for label, vector in (('+X', unreal.Vector(1, 0, 0)), ('-X', unreal.Vector(-1, 0, 0)),
                          ('+Y', unreal.Vector(0, 1, 0)), ('-Y', unreal.Vector(0, -1, 0))):
        comp.teleport_to_direction(direction.normal())
        yield 10.0
        start = pawn.get_actor_location()
        movement = pawn.get_component_by_class(unreal.CharacterMovementComponent)
        if not movement:
            raise RuntimeError('character movement component not found')
        mode = str(movement.get_editor_property('movement_mode'))
        moving[0] = vector
        yield 8.0
        moving[0] = None
        end = pawn.get_actor_location()
        row = {'net_m': round((end - start).length() / 100.0, 2),
               'start_xyz_cm': [round(start.x, 1), round(start.y, 1), round(start.z, 1)],
               'end_xyz_cm': [round(end.x, 1), round(end.y, 1), round(end.z, 1)],
               'movement_mode_start': mode, 'movement_mode_end': str(movement.get_editor_property('movement_mode')),
               'ground_gap_cm': round(planet.altitude_at(end) - planet.ground_at(end), 1)}
        C.results['directions'][label] = row
        C.save()
        unreal.log('BEACH_DIRECTION ' + label + ' ' + str(row))
    C.results['complete'] = True
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
