"""Settled snow holds on what moves (D207): each machine turns by 0, 25 and 70 degrees and rolls by 12, the eye turning with it, so the snow must
stay where it is on the bodywork; then the walker strides, eight pictures in a row. Then a car at the wheel, the cost of the film,
trees and rocks before and after the world is laid again under the player, an animal. PARTS picks some. Run: sh Scripts/agent/snow_hold.sh; pictures in Saved/Screenshots, list in Saved/hold_10000000.json."""
import math, os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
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

    parts = os.environ.get('PARTS', 'turn,walk,cars,cost,plants,herd').split(',')
    fleet = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft)] if 'turn' in parts else []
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
    left = 7.0 if 'walk' in parts else 0.0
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
    pc.set_view_target_with_blend(pawn, 0.0)
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    if 'cars' in parts:
        # A car of Epic at the wheel, the eye bolted to it.
        car = next((v for v in planet.get_vehicle_pawns() if v and not isinstance(v, unreal.PlanetCraft)), None)
        if car:
            comp.enter_vehicle(car); yield 2.0
            wheels = car.get_component_by_class(unreal.ChaosWheeledVehicleMovementComponent)
            for i in range(-1, 5):
                left = 1.3
                while left > 0.0:
                    left -= unreal.GameplayStatics.get_world_delta_seconds(w)
                    wheels.set_throttle_input(0.55 if i >= 0 else 0.0); wheels.set_steering_input(0.0 if i < 0 else 0.7 if i % 2 else -0.7)
                    here = car.get_actor_transform()
                    at = here.transform_location(unreal.Vector(-330.0, 290.0, 330.0))
                    eye.set_actor_location_and_rotation(at, ML.make_rot_from_xz(here.transform_location(unreal.Vector(0, 0, 60.0)) - at, car.get_actor_up_vector()), False, True)
                    pc.set_view_target_with_blend(eye, 0.0)
                    yield 0.0
                snap('drive %d, %d cm/s' % (i, car.get_velocity().length())); yield 0.0
            wheels.set_throttle_input(0.0); comp.exit_vehicle(); yield 3.0
    if 'cost' in parts:
        # The parked fleet and the walker in view, with the film and without.
        pc.set_view_target_with_blend(pawn, 0.0)
        for label, cover in (('snow', '0.6'), ('bare', '0'), ('snow again', '0.6')):
            run('planet.SnowCover ' + cover); yield 6.0
            first = len(C.frames); yield 12.0
            C.results['ms ' + label] = round(1000 * statistics.median(f[1] for f in C.frames[first:]), 2)
            C.save()
    if 'plants' in parts:
        # Trees and rocks: the same view before and after the world is laid again under the player, further each time.
        comp.teleport_to_direction(planet.find_biome(os.environ.get('PLACE', 'MountainForest')).normal()); yield 20.0
        p = pawn.get_actor_location()
        for turn in (0.0, 120.0):
            way = unreal.Vector(math.cos(math.radians(turn)), math.sin(math.radians(turn)), 0.0)
            at = p + way * 300.0 + unreal.Vector(0, 0, 120.0)
            pose = unreal.Transform(at, ML.make_rot_from_x(way + unreal.Vector(0, 0, -0.12)), unreal.Vector(1, 1, 1))
            local = ML.make_relative_transform(pose, planet.get_actor_transform())
            for away in (0.0, 30000.0, 90000.0):
                if away:
                    planet.recenter(pawn.get_actor_location() + unreal.Vector(away, 0.4 * away, 0.0)); yield 4.0
                world = ML.compose_transforms(local, planet.get_actor_transform())
                eye.set_actor_location_and_rotation(world.translation, world.rotation.rotator(), False, True)
                pc.set_view_target_with_blend(eye, 0.0); yield 3.0
                snap('plants %d after %d m, origin at %s' % (turn, away / 100.0, [round(v) for v in planet.get_actor_location().to_tuple()])); yield 1.5
            C.save()
            pc.set_view_target_with_blend(pawn, 0.0); yield 2.0
            p = pawn.get_actor_location()
    if 'herd' in parts:
        for place, species in (('Snow', 'Reindeer'), ('Glacier', 'Mammoth')):
            comp.teleport_to_direction(planet.find_biome(place).normal()); yield 25.0
            fauna = planet.get_editor_property('fauna')
            p = pawn.get_actor_location()
            a = fauna.nearest_animal(p, species)
            C.results['near ' + species] = [fauna.get_species_shown(), round((a - p).length()) if a.length() > 1.0 else None]
            C.save()
            if a.length() < 1.0:
                continue
            comp.teleport_to_direction(planet.direction_at(a + unreal.Vector(2500.0, 0.0, 0.0))); yield 12.0
            a = fauna.nearest_animal(pawn.get_actor_location(), species)
            if a.length() < 1.0:
                continue
            for i in range(4):
                left = 0.8
                while left > 0.0:
                    left -= unreal.GameplayStatics.get_world_delta_seconds(w)
                    a = fauna.nearest_animal(a, species)
                    reach = fauna.size_of(species) * 1.1
                    middle = a + unreal.Vector(0, 0, 0.25 * fauna.size_of(species))
                    at = middle + unreal.Vector(reach, reach * 0.7, reach * 0.6)
                    eye.set_actor_location_and_rotation(at, ML.find_look_at_rotation(at, middle), False, True)
                    pc.set_view_target_with_blend(eye, 0.0)
                    yield 0.0
                snap('%s %d' % (species, i)); yield 0.0
            C.save()
            pc.set_view_target_with_blend(pawn, 0.0)
    C.results['done'] = True
    C.save()
    run('quit')


C.start(scenario)
