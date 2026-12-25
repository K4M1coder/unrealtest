"""Settled snow holds on what moves (D207): each machine turns by 0, 25 and 70 degrees and rolls by 12, the eye turning with it, so the snow must
stay where it is on the bodywork; then the walker strides, eight pictures in a row. Then trees and rocks before and after the world is laid
again under the player. Run: sh Scripts/agent/snow_hold.sh; pictures in Saved/Screenshots, list in Saved/hold_10000000.json."""
import math, os, sys
import unreal
sys.path.insert(0, 'H:/ue5.8/CodexMCPTest/Scripts/agent')
import perf_common as C


def scenario():
    yield 18.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    ML = unreal.MathLibrary
    run('planet.Weather 0'); run('DisableAllScreenMessages'); run('planet.SnowCover %s' % os.environ.get('COVER', '0.6'))
    yield 8.0
    eye = unreal.PlanetInput.spawn_test_wall(w, pawn.get_actor_location(), unreal.Rotator(), unreal.Vector(0.01, 0.01, 0.01))
    eye.set_actor_hidden_in_game(True); eye.set_actor_enable_collision(False)
    name = lambda v: v.get_editor_property('kind').name if isinstance(v, unreal.PlanetCraft) else v.get_class().get_name()
    C.results['shots'] = shots = []

    def snap(label):
        run('HighResShot 1'); shots.append(label)

    fleet = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft)]
    only = os.environ.get('ONLY', '')
    fleet = [v for v in fleet if not only or name(v) in only.split(',')]
    centre = pawn.get_actor_location() + unreal.Vector(0, 0, 1500.0)
    for v in fleet:
        kept = v.get_actor_transform()
        _, extent = v.get_actor_bounds(True)
        reach = max(extent.x, extent.y, extent.z) * 2.0 + 150.0
        for yaw, roll in ((0, 0), (25, 0), (70, 0), (70, 12)):
            # In the air, away from every shadow; the eye is fixed to the machine.
            stance = unreal.Rotator(roll=roll, pitch=0.0, yaw=yaw)
            v.set_actor_location_and_rotation(centre, stance, False, True)
            offset = ML.greater_greater_vector_rotator(unreal.Vector(-reach * 0.55, reach * 0.55, reach * 0.62), stance)
            aim = ML.make_rot_from_xz(offset * -1.0, ML.greater_greater_vector_rotator(unreal.Vector(0, 0, 1), stance))
            eye.set_actor_location_and_rotation(centre + offset, aim, False, True)
            pc.set_view_target_with_blend(eye, 0.0)
            yield 1.2
            snap('%s %d %d' % (name(v), yaw, roll)); yield 0.6
        v.set_actor_transform(kept, False, True)
        C.save()
    # The walker, seen from the side, the eye going along.
    steps = 0
    left = 7.0
    while left > 0.0:
        dt = unreal.GameplayStatics.get_world_delta_seconds(w)
        left -= dt
        pawn.add_movement_input(unreal.Vector(1, 0, 0), 1.0, True)
        p = pawn.get_actor_location()
        at = p + unreal.Vector(90.0, 210.0, 90.0)
        eye.set_actor_location_and_rotation(at, ML.find_look_at_rotation(at, p + unreal.Vector(0, 0, 25.0)), False, True)
        pc.set_view_target_with_blend(eye, 0.0)
        if left < 4.0 and steps < 8 and left < 4.0 - 0.45 * steps:
            snap('walk %d' % steps); steps += 1
        yield 0.0
    # Trees and rocks: the same view before and after the world turns under the player.
    pc.set_view_target_with_blend(pawn, 0.0)
    C.results['recentres'] = planet.get_editor_property('recenter_count') if hasattr(planet, 'recenter_count') else None
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
