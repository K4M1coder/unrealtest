"""Observe the swash zone from the dry shore and sample the water in planet space."""
import math
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C


def scenario():
    yield 18.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    comp = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    comp.teleport_to_direction(planet.find_biome('water:shore').normal())
    yield 15.0
    here = pawn.get_actor_location()
    sites = []
    for i in range(32):
        angle = math.pi * i / 16
        heading = unreal.Vector(math.cos(angle), math.sin(angle), 0)
        for metres in (3, 6, 12, 24, 48, 96, 192, 384):
            point = here + heading * (metres * 100)
            if planet.water_level_at(point) <= 1:
                sites.append((-planet.ground_at(point), metres, angle, planet.direction_at(point)))
    probes = []
    for depth in (50, 150, 300, 600, 1100):
        d, m, angle, direction = min(sites, key=lambda s: abs(s[0] - depth) + 0.1 * s[1])
        probes.append(dict(depth_cm=d, distance_m=m, heights_cm=[], direction=direction))
    yaw = math.degrees(min(sites, key=lambda s: abs(s[0] - 150) + s[1])[2])
    pc.set_control_rotation(unreal.Rotator(roll=0, pitch=-14, yaw=yaw))
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0, pitch=-50, yaw=40), False)
    yield 4.0
    for i in range(80):
        for probe in probes:
            p = planet.surface_point(probe['direction'], 0)
            flow = planet.current_at(p)
            probe['speed_cm_s'] = round(flow.length(), 2)
            probe['radial_cm_s'] = round(flow.dot((p - planet.get_actor_location()).normal()), 4)
            probe['heights_cm'].append(round(planet.sea_height_at(p), 2))
        if i in (0, 20, 40, 60):
            unreal.SystemLibrary.execute_console_command(w, 'Shot')
        yield 0.12
    for probe in probes:
        del probe['direction']
    C.results.update(radius_cm=planet.get_editor_property('radius'), probes=probes)
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
