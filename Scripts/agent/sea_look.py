"""Sea floor survey (B6, G11): pictures just above the bed at several depths of a warm, a temperate and a cold sea,
with the depth and the temperature of each. Run: DAYLIGHT=1 sh Scripts/agent/sea_look.sh; pictures in
Saved/Screenshots, numbers in Saved/sea_<r>.json. SITES=warmsea,coldsea ; DEPTHS=5,12,30 (metres)."""
import math, os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C

SITES = (os.environ.get('SITES') or 'warmsea,coldsea').split(',')
DEPTHS = [float(d) for d in (os.environ.get('DEPTHS') or '5,12,30').split(',')]


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 20.0
    shots = []
    for site in SITES:
        home = planet.find_biome('water:' + site).normal()
        comp.teleport_to_direction(home)
        yield 6.0
        for depth in DEPTHS:
            # The nearest place around with that much water.
            here, best, found = pawn.get_actor_location(), 1.0e9, None
            for ring in range(1, 60):
                for k in range(16):
                    a = k * math.pi / 8.0 + ring * 0.3
                    q = here + unreal.Vector(math.cos(a), math.sin(a), 0.0) * (ring * ring * 220.0)
                    off = abs(-planet.ground_at(q) / 100.0 - depth)
                    if off < best - 0.3 * depth * 0.1:
                        best, found = off, planet.direction_at(q)
                if best < depth * 0.1:
                    break
            comp.teleport_to_direction(found)
            yield 12.0
            if os.environ.get('DAYLIGHT'):
                for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
                    sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-60.0, yaw=40.0), False)
                yield 2.0
            p = pawn.get_actor_location()
            planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE']
            cam = min(planes, key=lambda v: (v.get_actor_location() - p).length())
            arm = cam.get_components_by_class(unreal.SpringArmComponent)[0]
            for prop, value in (('target_arm_length', 0.0), ('do_collision_test', False), ('enable_camera_lag', False),
                                ('enable_camera_rotation_lag', False), ('socket_offset', unreal.Vector(0, 0, 0)), ('target_offset', unreal.Vector(0, 0, 0))):
                arm.set_editor_property(prop, value)
            arm.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, True)
            cam.set_actor_hidden_in_game(True)
            pc.set_view_target_with_blend(cam, 0.0)
            for turn in (0.0, 140.0):
                for step in range(4):
                    floor = p + unreal.Vector(0.0, 0.0, planet.ground_at(p) - planet.altitude_at(p))
                    rot = unreal.Rotator(roll=0.0, pitch=-14.0, yaw=turn)
                    cam.set_actor_location_and_rotation(floor + unreal.Vector(0.0, 0.0, 190.0), rot, False, True)
                    arm.set_world_rotation(rot, False, True)
                    yield 0.5
                unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
                yield 1.5
            shots.append({'site': site, 'depth_m': round(-planet.ground_at(p) / 100.0, 1), 'water_c': round(planet.temperature_at(p), 1), 'plants': planet.get_instance_count() if hasattr(planet, 'get_instance_count') else None})
            pc.set_view_target_with_blend(pawn, 0.0)
            C.results['shots'] = shots
            C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
