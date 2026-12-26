"""The open sea and its rogue waves (R154): the swell by three heights of eye in ordinary weather then in a storm, then a giant called with
planet.Giant, filmed from the side, from the front and by a drifting body; at last the cost of an image.
Run: sh Scripts/agent/giants_look.sh -> pictures in Saved/Screenshots, Saved/giants_10000000.json. PARTS (calm,storm,giant,cost), HEIGHT (m),
VIEWS (side,front,body, or a craft: BOAT,SUBMARINE,HYBRID; CREW=0 leaves it empty)."""
import math, os, statistics, sys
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
    parts = os.environ.get('PARTS', 'calm,storm,giant,cost').split(',')
    run('planet.Weather 0')
    comp.teleport_to_direction(planet.find_biome(os.environ.get('PLACE', 'Trench')).normal()); yield 12.0
    p = pawn.get_actor_location()
    eye = unreal.PlanetInput.spawn_test_wall(w, p, unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    C.hide_body(pawn, True)
    M = unreal.MathLibrary

    def look(at, target):
        eye.set_actor_location_and_rotation(at, M.find_look_at_rotation(at, target), False, True)
        if pc.get_view_target() != eye:
            pc.set_view_target_with_blend(eye, 0.0)

    def shot():
        run('HighResShot 1')
        return 1.2

    def ride(up_m, yaw, seconds):
        # The eye rides the water, as in a boat.
        left = seconds
        while left > 0.0:
            here = pawn.get_actor_location()
            level = here.z - planet.altitude_at(here) + planet.sea_height_at(here)
            at = unreal.Vector(here.x, here.y, level + up_m * 100.0)
            look(at, at + unreal.Vector(math.cos(math.radians(yaw)) * 1000.0, math.sin(math.radians(yaw)) * 1000.0, -60.0 - up_m * 2.0))
            left -= unreal.GameplayStatics.get_world_delta_seconds(w)
            yield 0.0

    def swell(name):
        # Crest to trough at the body over half a minute, and what the images cost.
        for up_m, yaw in ((2.5, 30.0), (12.0, 120.0), (60.0, 210.0)):
            yield from ride(up_m, yaw, 4.0)
            yield shot()
        seen, left, first = [], 30.0, len(C.frames)
        while left > 0.0:
            seen.append(planet.sea_height_at(pawn.get_actor_location())); left -= unreal.GameplayStatics.get_world_delta_seconds(w)
            yield 0.0
        C.results[name] = dict(hs_cm=round(4 * statistics.pstdev(seen)), top=round(max(seen)), low=round(min(seen)), ms=round(1000 * statistics.median(f[1] for f in C.frames[first:]), 2))
        C.save()

    if 'calm' in parts:
        yield from swell('calm')
    if 'storm' in parts:
        run('planet.Weather 4'); yield 200.0
        yield from swell('storm')
    if 'giant' in parts:
        giants = pawn.get_component_by_class(unreal.PlanetGiants)
        run('planet.Weather %s' % os.environ.get('WEATHER', '0'))
        for view in os.environ.get('VIEWS', 'side,front,body').split(','):
            craft = {v.get_editor_property('kind').name: v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft)}.get(view)
            if craft:
                # Afloat, engine idle: does the hull stay with the water?
                comp.exit_vehicle(); yield 4.0
                here = pawn.get_actor_location()
                level = here.z - planet.altitude_at(here) + planet.sea_height_at(here)
                craft.set_actor_location(unreal.Vector(here.x + 900.0, here.y, level + 60.0), False, True)
                craft.park(); yield 1.0
                if os.environ.get('CREW', '1') == '1':
                    comp.enter_vehicle(craft)
                yield 8.0
            if view == 'body' or craft:
                pc.set_view_target_with_blend(craft or pawn, 0.0); yield 1.0
            run('planet.Giant %s' % os.environ.get('HEIGHT', '15'))
            left, next_shot, k, track = 26.0, 6.0, 0, []
            began = unreal.GameplayStatics.get_time_seconds(w)
            while left > 0.0:
                state, crest, way = giants.get_state(), giants.get_crest(), giants.get_way()
                since = unreal.GameplayStatics.get_time_seconds(w) - began
                if state.x > 1.0:
                    side = unreal.Vector(-way.y, way.x, 0.0)
                    foot = crest - unreal.Vector(0, 0, state.x)
                    if view == 'side':
                        look(foot + side * 9000.0 + way * 4500.0 + unreal.Vector(0, 0, 900.0), foot + side * 1500.0 + unreal.Vector(0, 0, 500.0))
                    elif view == 'front':
                        look(foot + way * 11000.0 + side * 2500.0 + unreal.Vector(0, 0, 700.0), foot + unreal.Vector(0, 0, 500.0))
                    elif craft:
                        here = craft.get_actor_location()
                        look(here + side * 1800.0 + way * 1500.0 + unreal.Vector(0, 0, 500.0), here)
                    else:
                        here = pawn.get_actor_location()
                        level = here.z - planet.altitude_at(here) + planet.sea_height_at(here)
                        look(unreal.Vector(here.x, here.y, level + 180.0), crest)
                    here = (craft or pawn).get_actor_location()
                    track.append([round(since, 2), round(state.x), round(state.y, 2), round(state.w, 2), round(planet.sea_height_at(here)), round(planet.altitude_at(here))])
                left -= unreal.GameplayStatics.get_world_delta_seconds(w)
                if since > next_shot and k < 9:
                    run('HighResShot 1'); next_shot += 1.6 if k > 1 else 2.0; k += 1
                yield 0.0
            C.results['giant_' + view] = track[::20]
            C.results['giant_ms_' + view] = max((t[3] for t in track), default=0)
            C.save()
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
