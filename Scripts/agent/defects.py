"""A7 (T035): hunt for flagrant defects in the standalone game. At the start and in a forest: plants and vehicles
floating over or buried in the ground (their base against the ground of the planet's shape), tiles alive, and
pictures. Run: sh Scripts/agent/defects.sh; result Saved/defects_<radius>.json, pictures in Saved/Screenshots."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

PER_COMPONENT = 25
FLOAT_CM = 60.0      # a base this far over the ground reads as floating
BURIED_CM = -400.0   # plants sink by design (up to 40 cm times their scale); deeper is buried


def instance_location(comp, i):
    got = comp.get_instance_transform(i, True)
    t = got[1] if isinstance(got, tuple) else got
    return t.translation if t else None


def survey(planet, pawn):
    near = pawn.get_actor_location()
    floating, buried, checked, worst = [], [], 0, 0.0
    for comp in planet.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent):
        n = comp.get_instance_count()
        if n <= 0:
            continue
        step = max(1, n // PER_COMPONENT)
        for i in range(0, n, step):
            p = instance_location(comp, i)
            if p is None:
                continue
            gap = planet.altitude_at(p) - planet.ground_at(p)
            checked += 1
            far_m = round((p - near).length() / 100.0)
            mesh = comp.get_editor_property('static_mesh')
            name = mesh.get_name() if mesh else '?'
            if gap > FLOAT_CM:
                floating.append({'mesh': name, 'gap_cm': round(gap), 'distance_m': far_m})
            elif gap < BURIED_CM:
                buried.append({'mesh': name, 'gap_cm': round(gap), 'distance_m': far_m})
            worst = max(worst, gap)
    vehicles = []
    for v in planet.get_vehicle_pawns():
        if v:
            p = v.get_actor_location()
            vehicles.append({'name': v.get_class().get_name(), 'gap_cm': round(planet.altitude_at(p) - planet.ground_at(p)),
                             'distance_m': round((p - near).length() / 100.0)})
    pawn_gap = round(planet.altitude_at(near) - planet.ground_at(near))
    return {'plants_checked': checked, 'floating': len(floating), 'buried': len(buried), 'worst_float_cm': round(worst),
            'floating_examples': floating[:12], 'buried_examples': buried[:12], 'vehicles': vehicles,
            'character_gap_cm': pawn_gap, 'tiles': planet.get_tile_count(), 'plants': planet.get_instance_count()}


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 25.0
    C.results['start'] = survey(planet, pawn)
    unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    C.save()
    yield 2.0
    for name in ('Forest', 'Beach', 'Rock'):
        d = planet.find_biome(name)
        if d.length() < 0.5:
            continue
        comp.teleport_to_direction(d.normal())
        yield 25.0
        C.results[name.lower()] = survey(planet, pawn)
        unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
        C.save()
        yield 2.0
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
