"""R141: what the driver of each machine sees, standing and at work. ONLY=BIKE,PLANE... keeps some.
Run: sh Scripts/agent/cabins_look.sh; pictures in Saved/Screenshots, in the order of Saved/cabins_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

V2 = unreal.Vector2D


def scenario():
    yield 15.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    comp = pc.get_controlled_pawn().get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda c: unreal.SystemLibrary.execute_console_command(w, c)
    run('planet.Weather 0')
    only = [k for k in os.environ.get('ONLY', '').split(',') if k]
    rows = C.results['cabins'] = []
    sim = unreal.PlanetInput.simulate
    # Epic's cars first: they are put away as soon as one is far from them.
    for car in sorted([v for v in planet.get_vehicle_pawns() if v], key=lambda v: isinstance(v, unreal.PlanetCraft)):
        if not unreal.SystemLibrary.is_valid(car):
            rows.append('put away')
            continue
        craft = isinstance(car, unreal.PlanetCraft)
        name = car.get_editor_property('kind').name if craft else car.get_class().get_name()
        if only and name not in only:
            continue
        comp.enter_vehicle(car)
        yield 2.5
        if craft:
            car.set_inside(True)
        else:
            # Epic's own two views: what their camera key does.
            cams = car.get_components_by_class(unreal.CameraComponent)
            for cam in cams:
                where = unreal.MathLibrary.inverse_transform_location(car.get_actor_transform(), cam.get_world_location())
                rows.append([name, cam.get_name(), cam.is_active(), round(where.x), round(where.y), round(where.z), round(cam.get_editor_property('field_of_view'))])
                cam.set_active('Front' in cam.get_name(), False)
        yield 2.0
        for move in ((0.0, 0.0), (0.6, 0.7)):
            sim(V2(*move), False, False, False, False, False)
            yield 1.6 if move[0] else 0.3
            rows.append([name, move[0], round(car.get_velocity().length() / 100.0, 1)])
            run('shot showui')
            yield 0.8
        sim(V2(0, 0), False, False, False, False, False)
        if craft:
            car.set_inside(False)
        comp.exit_vehicle()
        yield 1.5
        C.save()
    unreal.PlanetInput.clear_simulation()
    run('quit')


C.start(scenario)
