"""Ragdoll and getting up (C11): falls on the flat, on a slope and after a journey; the body must come back on its capsule and the
camera behind it. Run: DAYLIGHT=1 sh Scripts/agent/fall_look.sh; pictures in Saved/Screenshots, figures in Saved/fall_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    mesh = pawn.get_editor_property('mesh')
    yield 15.0
    if os.environ.get('DAYLIGHT'):
        for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=40.0), False)
    C.results['rows'] = rows = []
    vec = lambda v: [round(v.x, 1), round(v.y, 1), round(v.z, 1)]

    def note(name):
        at = pawn.get_actor_location()
        eye = pc.get_editor_property('player_camera_manager').get_camera_location()
        rel = mesh.get_editor_property('relative_rotation')
        rows.append({'when': name, 'mesh_rel': vec(mesh.get_editor_property('relative_location')), 'mesh_turn': [round(rel.roll), round(rel.pitch), round(rel.yaw)],
                     'attached': mesh.get_attach_parent() is not None, 'hips': vec(mesh.get_socket_location('pelvis') - at), 'head': vec(mesh.get_socket_location('head') - at),
                     'eye': vec(eye - at), 'over_m': round((planet.altitude_at(at) - planet.ground_at(at)) / 100.0, 2), 'speed': round(pawn.get_velocity().length())})
        C.save()
    shot = lambda: unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
    note('standing')
    comp.toggle_ragdoll()
    yield 3.0
    note('down')
    shot(); yield 1.5
    comp.toggle_ragdoll()
    for t in (0.1, 0.5, 1.5):
        yield t
        note('up %.1f' % t)
    shot(); yield 1.5
    # On a slope: rolls away.
    d = planet.find_biome('Snow')
    if d.length() > 0.5:
        comp.teleport_to_direction(d.normal())
        yield 5.0
        comp.toggle_ragdoll()
        yield 6.0
        note('slope down')
        shot(); yield 1.5
        comp.toggle_ragdoll()
        yield 2.0
        note('slope up')
        shot(); yield 1.5
        comp.toggle_ragdoll()
        yield 4.0
        comp.teleport_to_direction(planet.find_biome('Glacier').normal())
        yield 5.0
        note('after a journey')
        shot(); yield 1.5
    start = pawn.get_actor_location()
    C.walking[0] = pawn
    yield 4.0
    C.walking[0] = None
    note('walked')
    C.results['walked_m'] = round((pawn.get_actor_location() - start).length() / 100.0, 1)
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
