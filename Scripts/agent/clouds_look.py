"""The three storeys of clouds (T242): from the ground in three weathers, between the storeys, from above and from space, then their cost.
Run: sh Scripts/agent/clouds_look.sh -> pictures in Saved/Screenshots, Saved/clouds_10000000.json."""
import csv, glob, math, os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C


def scenario():
    yield 12.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    comp.teleport_to_direction(planet.find_biome(os.environ.get('PLACE', 'Grassland')).normal()); yield 12.0
    p = pawn.get_actor_location()
    eye = unreal.PlanetInput.spawn_test_wall(w, p, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    C.hide_body(pawn, True)
    pc.set_view_target_with_blend(eye, 0.0)

    def view(up_m, pitch, yaw, wait=5.0):
        eye.set_actor_location_and_rotation(p + unreal.Vector(0, 0, up_m * 100.0), unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw), False, True)
        return wait

    def shot():
        run('HighResShot 1')
        return 1.5

    only = [v for v in os.environ.get('VIEWS', '').split(',') if v]
    wanted = lambda name: not only or name in only
    # Weather of the place forced: clear, then the cover of the sheets from little to much.
    run('planet.Weather 0')
    if wanted('ground'):
        yield view(3.0, 28.0, 0.0, 14.0); yield shot()
        yield view(3.0, 28.0, 180.0); yield shot()
        yield view(3.0, 75.0, 90.0); yield shot()
        for middle, high in ((0.8, 0.0), (0.0, 0.7)):
            run('planet.CloudsMiddle %g' % middle); run('planet.CloudsHigh %g' % high)
            yield view(3.0, 28.0, 0.0, 3.0); yield shot()
        run('planet.CloudsMiddle -1'); run('planet.CloudsHigh -1')
    if wanted('through'):
        run('planet.CloudsMiddle 0.6')
        for up_m, pitch in ((1380.0, 12.0), (1500.0, 0.0), (1560.0, 5.0), (1720.0, -14.0), (2600.0, -30.0), (6500.0, -45.0)):
            yield view(up_m, pitch, 40.0); yield shot()
        run('planet.CloudsMiddle -1')
    if wanted('shade'):
        # The shadow of the middle storey on the ground: without, with.
        run('planet.CloudsMiddle 0.6'); run('planet.CloudsHigh 0')
        for shadow in (0, 1):
            run('planet.CloudsShadow %d' % shadow)
            yield view(1200.0, -40.0, 40.0, 7.0); yield shot()
        run('planet.CloudsMiddle -1'); run('planet.CloudsHigh -1')
    if wanted('air'):
        for up_m, pitch in ((1420.0, 5.0), (1500.0, 0.0), (1650.0, -12.0), (1900.0, -15.0)):
            yield view(up_m, pitch, 0.0); yield shot()
    if wanted('weather'):
        run('planet.Weather 1')
        yield view(3.0, 28.0, 0.0, 25.0); yield shot()
        for extra in [v for v in os.environ.get('TRY', '').split('|') if v]:
            for text in extra.split(','):
                run(text)
            yield 3.0
            yield shot()
            dts, left = [], 4.0
            while left > 0.0:
                dt = unreal.GameplayStatics.get_world_delta_seconds(w); dts.append(dt * 1000.0); left -= dt
                yield 0.0
            C.results[extra] = round(sorted(dts)[len(dts) // 2], 2)
            C.save()
        run('planet.Weather 0')
        yield 25.0
    if 'try' in only:
        # The same views under several settings: TRY="cmd,cmd|cmd", AT="metres:pitch,...". Milliseconds an image, a picture each.
        run('planet.CloudsMiddle 0.6')
        for at in os.environ.get('AT', '1380:12,1720:-14,60000:-70').split(','):
            up_m, pitch = (float(v) for v in at.split(':'))
            yield view(up_m, pitch, 40.0, 7.0)
            for extra in [v for v in os.environ.get('TRY', '').split('|') if v]:
                for text in extra.split(','):
                    run(text)
                yield 2.5
                dts, left = [], 2.5
                while left > 0.0:
                    dt = unreal.GameplayStatics.get_world_delta_seconds(w); dts.append(dt * 1000.0); left -= dt
                    yield 0.0
                C.results['%s %s' % (at, extra)] = round(sorted(dts)[len(dts) // 2], 2)
                C.save()
                yield shot()
        run('planet.CloudsMiddle -1')
    if wanted('dusk'):
        # Where the sun is 3 degrees up, then where it has been down for 5: on land.
        sun = next(v for v in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight)
                   if v.get_component_by_class(unreal.DirectionalLightComponent).get_editor_property('forward_shading_priority') == 1)
        for degrees in (8.0, 2.0, -5.0):
            toward = unreal.MathLibrary.inverse_transform_direction(planet.get_actor_transform(), sun.get_actor_forward_vector() * -1.0)
            a = toward.cross(unreal.Vector(0.3, 0.5, 0.8)).normal(); b = toward.cross(a)
            e = math.radians(degrees)
            places = [toward * math.sin(e) + (a * math.cos(k * 0.2618) + b * math.sin(k * 0.2618)) * math.cos(e) for k in range(24)]
            height = lambda d: planet.ground_at(unreal.MathLibrary.transform_location(planet.get_actor_transform(), d * C.RADIUS))
            place = min((d for d in places if height(d) > 500.0), key=height)
            pc.set_view_target_with_blend(pawn, 0.0)
            comp.teleport_to_direction(place); yield 12.0
            p = pawn.get_actor_location()
            pc.set_view_target_with_blend(eye, 0.0)
            f = sun.get_actor_forward_vector()
            yield view(45.0, 14.0, math.degrees(math.atan2(-f.y, -f.x)), 8.0); yield shot()
    if wanted('space'):
        yield view(9000.0, -45.0, 0.0, 8.0); yield shot()
        yield view(60000.0, -70.0, 0.0, 10.0); yield shot()
        yield view(400000.0, -88.0, 0.0, 8.0); yield shot()
    if wanted('cost'):
        yield view(float(os.environ.get('COST_AT', '3')), float(os.environ.get('COST_PITCH', '28')), 0.0, 8.0)
        # In turn, so that nothing else drifts between them; read in the profiler's own table.
        folder = os.path.join(unreal.Paths.project_saved_dir(), 'Profiling', 'CSV', '*.csv')
        states = {'all': ('planet.CloudsMiddle 0.6', 'planet.CloudsHigh 0.6', 'r.VolumetricCloud.SampleMinCount 32'),
                  'no_upper': ('planet.CloudsMiddle 0', 'planet.CloudsHigh 0', 'r.VolumetricCloud.SampleMinCount 32'),
                  'few_samples': ('planet.CloudsMiddle 0.6', 'planet.CloudsHigh 0.6', 'r.VolumetricCloud.SampleMinCount 2')}
        if os.environ.get('TRY') and only:
            states = {text: text.split(',') for text in os.environ['TRY'].split('|')}
        before = set(glob.glob(folder))
        run('csvprofile start')
        base, spans = len(C.frames), []
        for _ in range(4):
            for name, texts in states.items():
                for text in texts:
                    run(text)
                yield 0.8
                first = len(C.frames) - base
                yield 1.8
                spans.append((name, first, len(C.frames) - base))
        run('csvprofile stop')
        size = -1
        for _ in range(20):
            yield 1.0
            made = set(glob.glob(folder)) - before
            now = os.path.getsize(next(iter(made))) if made else -1
            if now > 0 and now == size:
                break
            size = now
        with open(next(iter(made)), encoding='utf-8-sig', errors='replace') as stream:
            rows = [row for row in csv.DictReader(stream) if (row.get('FrameTime') or '').replace('.', '', 1).isdigit()]
        for key in ['FrameTime', 'GPUTime'] + [k for k in rows[0] if k and k.startswith('GPU/') and ('loud' in k or 'ransluc' in k)]:
            C.results[key] = {name: round(statistics.median(statistics.median(float(r[key] or 0) for r in rows[a + 8:b - 8]) for n, a, b in spans if n == name), 3)
                              for name in states}
        C.save()
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
