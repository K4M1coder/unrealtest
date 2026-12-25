"""G28: does the rain and the snow stay in sight while one moves? Standing, running, driving a car, flying low; each time pictures, how many
drops are drawn and why the others are not. The sun is held still. ONLY=stand,run,drive,fly and SKY=1,2 (1 rain, 2 snow) keep some.
Run: sh Scripts/agent/rain_look.sh; pictures in Saved/Screenshots, figures in Saved/rain_<r>.json."""
import os, sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

V2, V3 = unreal.Vector2D, unreal.Vector


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    press = lambda x=0.0, y=0.0, jump=False, boost=False: unreal.PlanetInput.simulate(V2(x, y), jump, False, boost, False, False)
    yield 15.0
    rows = C.results['rows'] = []
    only = [k for k in os.environ.get('ONLY', '').split(',') if k]
    skies = [int(k) for k in os.environ.get('SKY', '1,2').split(',')]
    places = {1: os.environ.get('RAIN_AT', 'Grassland'), 2: 'Snow'}
    motes = lambda: next((c for c in pawn.get_components_by_class(unreal.InstancedStaticMeshComponent) if c.get_instance_count() == 1800), None)

    def note(name):
        eye = pc.get_editor_property('player_camera_manager').get_camera_location()
        m = motes()
        row = {'when': name, 'speed_ms': round(pc.get_controlled_pawn().get_velocity().length() / 100.0, 1)}
        if m:
            shown = 0
            near = 0
            for i in range(1800):
                t = m.get_instance_transform(i, True)
                if t.scale3d.x > 0.0:
                    shown += 1
                    near += (t.translation - eye).length() < 500.0
            row.update(visible=m.is_visible(), shown=shown, within_5m=near)
        rows.append(row)
        C.save()

    def film(name, count=3):
        note(name)
        for _ in range(count):
            run('HighResShot 1')
            yield 0.7
        note(name)

    for sky in skies:
        run('planet.Weather %d' % sky)
        home = planet.find_biome(places[sky])
        comp.teleport_to_direction(home.normal())
        yield 14.0
        kind = {1: 'rain', 2: 'snow'}[sky]
        if not only or 'stand' in only:
            yield from film(kind + ' stand')
        if not only or 'run' in only:
            press(1.0, 0.0, False, True)
            yield 3.0
            yield from film(kind + ' run')
            press()
            yield 1.0
        if not only or 'drive' in only:
            cars = [v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)]
            cars.sort(key=lambda v: (v.get_actor_location() - pawn.get_actor_location()).length())
            if cars and comp.enter_vehicle(cars[0]):
                yield 4.0
                press(1.0)
                yield 6.0
                yield from film(kind + ' drive')
                press()
                yield 1.0
                comp.exit_vehicle()
                yield 3.0
        if not only or 'fly' in only:
            craft = next((v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'HYBRID'), None)
            if craft and comp.enter_vehicle(craft):
                yield 4.0
                press(0.0, 0.0, True)
                yield 2.0
                press(1.0)
                yield 3.0
                yield from film(kind + ' fly')
                press()
                comp.exit_vehicle()
                yield 3.0
        unreal.PlanetInput.clear_simulation()
    run('quit')


C.start(scenario)
