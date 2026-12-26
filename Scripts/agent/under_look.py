"""Under the sea (T154, A6): in three waters, the bed from a diver's eye, straight along, up towards the sun, and almost
overhead (Snell's window).
SITES=water:warmsea picks the waters. Run: sh Scripts/agent/under_look.sh -> Saved/Screenshots, list in Saved/under_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

SITES = (os.environ.get('SITES') or 'water:warmsea,water:shore,water:coldsea').split(',')


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    run('planet.Weather 0'); run('planet.Sun 0'); run('DisableAllScreenMessages')
    eye = unreal.PlanetInput.spawn_test_wall(w, pawn.get_actor_location(), unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    # The player stays visible: the water pass and the drifting specks are parts of it and hide with it.
    C.results['shots'] = []
    for site in SITES:
        pc.set_view_target_with_blend(pawn, 0.0)
        comp.teleport_to_direction(planet.find_biome(site).normal()); yield 16.0
        for light in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
            sun = light.get_component_by_class(unreal.DirectionalLightComponent).get_editor_property('atmosphere_sun_light_index') == 0
            light.set_actor_rotation(unreal.Rotator(pitch=-50 if sun else 50, yaw=200 if sun else 20, roll=0), False)
        p = pawn.get_actor_location()
        # The nearest bed four to seven metres down.
        found = next((q for r in range(1200, 60000, 400) for a in range(0, 360, 30)
                      for q in [p + unreal.MathLibrary.rotate_angle_axis(unreal.Vector(r, 0, 0), a, unreal.Vector(0, 0, 1))]
                      if -700.0 < planet.ground_at(q) < -400.0), None)
        if not found:
            C.results['shots'].append([site, 'no bed at 4 to 7 m']); continue
        bed = found.z + planet.ground_at(found) - planet.altitude_at(found)
        for name, up, pitch in (('bed', 220.0, -28.0), ('along', 150.0, 0.0), ('sun', 150.0, 42.0), ('window', 150.0, 78.0)):
            eye.set_actor_location_and_rotation(unreal.Vector(found.x, found.y, bed + up), unreal.Rotator(roll=0.0, pitch=pitch, yaw=20.0), False, True)
            pc.set_view_target_with_blend(eye, 0.0); yield 7.0
            if os.environ.get('BARE'): run('planet.Caustics 0'); run('planet.Motes 0'); yield 0.5
            run('Shot'); yield 1.0
            C.results['shots'].append([site, name, round(planet.ground_at(found))])
        C.save()
    if os.environ.get('FILM'):   # the same bed and the window, 12 pictures 0.3 s apart, the diver swimming on
        for pitch in (-28.0, 60.0):
            for step in range(12):
                eye.set_actor_location_and_rotation(unreal.Vector(found.x + step * 25.0, found.y + step * 9.0, bed + 200.0),
                                                    unreal.Rotator(roll=0.0, pitch=pitch, yaw=20.0), False, True)
                if step == 0: yield 4.0
                run('Shot'); yield 0.3
    if os.environ.get('COST'):
        eye.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-28.0, yaw=20.0), False)
        for turn in range(4):
            for on in (0, 1):
                run('planet.Caustics %d' % on); yield 1.0
                base = len(C.frames); yield 3.0
                C.results.setdefault('cost', []).append([on, round(sorted(f[1] for f in C.frames[base:])[(len(C.frames) - base) // 2] * 1000, 3)])
        C.save()
    run('quit')


C.start(scenario)
