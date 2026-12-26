"""Do the trees sway, how far, at what cost (T240): frame times in two woods, then two pictures a second apart, the last two of a poplar.
Run: REACH=15000 sh Scripts/agent/tree_wind.sh -> Saved/treewind_<reach>_10000000.json, pictures in Saved/Screenshots."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.TreeWind ' + os.environ.get('REACH', '15000'))
    yield 12.0
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    for name in os.environ.get('PLACES', 'Forest,MountainForest,Grassland').split(','):
        comp.teleport_to_direction(planet.find_biome(name).normal()); yield 20.0
        dts = []
        end = 8.0
        while end > 0.0:
            dt = unreal.GameplayStatics.get_world_delta_seconds(w); dts.append(dt * 1000.0); end -= dt
            yield 0.0
        dts.sort()
        C.results[name] = {'frames': len(dts), 'median_ms': round(dts[len(dts) // 2], 2), 'p95_ms': round(dts[int(len(dts) * .95)], 2)}
        C.save()
        for _ in range(2):
            run('HighResShot 1'); yield 1.0
    # The poplars stand far apart on the plains: go and look at the nearest one.
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    here, best = pawn.get_actor_location(), None
    for c in planet.get_components_by_class(unreal.InstancedStaticMeshComponent):
        mesh = c.get_editor_property('static_mesh')
        if not mesh or 'Poplar' not in mesh.get_name():
            continue
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, True)
            t = t[1] if isinstance(t, tuple) else t
            d = (t.translation - here).length()
            if best is None or d < best[0]:
                best = (d, t.translation)
    C.results['poplar_m'] = best and round(best[0] / 100.0, 1)
    C.save()
    if best:
        at = best[1] + unreal.Vector(0, 0, 900.0)
        side = (here - best[1]); side.z = 0.0
        eye_at = at + side.normal() * 2200.0
        eye = unreal.PlanetInput.spawn_test_wall(w, eye_at, unreal.MathLibrary.find_look_at_rotation(eye_at, at), unreal.Vector(0.01, 0.01, 0.01))
        eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
        pc.set_view_target_with_blend(eye, 0.0); yield 8.0
        for _ in range(2):
            run('HighResShot 1'); yield 1.0
    run('quit')


C.start(scenario)
