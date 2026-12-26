"""T026 (B9): forests beyond the near trees. Pictures from fixed cameras over forest land, with and without the far
trees, the count of far trees and the frame times. Run: sh Scripts/agent/far_look.sh; pictures in Saved/Screenshots."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

VIEWS = [(200.0, -2.0), (30000.0, -10.0), (100000.0, -18.0), (170000.0, -25.0)]   # cm above the ground, pitch
SHARES = [float(s) for s in os.environ.get("FAR_SHARES", "0,0.06").split(",")]


def working_set_mb():
    import ctypes
    class Counters(ctypes.Structure):
        _fields_ = [('cb', ctypes.c_ulong), ('faults', ctypes.c_ulong)] + [(n, ctypes.c_size_t) for n in (
            'peak_ws', 'ws', 'qpp', 'qp', 'qpnp', 'qnp', 'pagefile', 'peak_pagefile')]
    c = Counters()
    c.cb = ctypes.sizeof(c)
    ctypes.windll.psapi.GetProcessMemoryInfo(ctypes.windll.kernel32.GetCurrentProcess(), ctypes.byref(c), c.cb)
    return round(c.ws / 1048576.0)


def frame_stats(since):
    dts = sorted(dt * 1000.0 for t, dt in C.frames if t >= since)
    if not dts:
        return {}
    return {'frames': len(dts), 'median_ms': round(dts[len(dts) // 2], 1),
            'p99_ms': round(dts[min(len(dts) - 1, int(len(dts) * 0.99))], 1), 'max_ms': round(dts[-1], 1)}


def scenario():
    import time
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 12.0
    # Start in a forest: the far trees are what must show beyond the near ones.
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    forest = planet.find_biome('Forest')
    before = pawn.get_actor_location()
    if forest.length() > 0.5:
        comp.teleport_to_direction(forest.normal())
    C.results['forest_found'] = forest.length() > 0.5
    yield 15.0
    base = pawn.get_actor_location()
    C.results['moved_km'] = round((base - before).length() / 1e5, 2)
    up = (base - planet.get_actor_location()).normal()
    fwd = pawn.get_actor_forward_vector()
    fwd = (fwd - up * fwd.dot(up)).normal()
    fwd = fwd.rotate_angle_axis(float(os.environ.get('FAR_YAW', '0')), up)   # where the land is
    # The parked plane carries the camera: it does not simulate, so it stays where it is put.
    def plane():
        # A teleport brings new vehicles to the player: take the plane parked nearest to it.
        planes = [v for v in planet.get_vehicle_pawns() if v and isinstance(v, unreal.PlanetCraft)
                  and v.get_editor_property('kind').name == 'PLANE']
        return min(planes, key=lambda v: (v.get_actor_location() - base).length())
    shots = []
    for share in SHARES:
        planet.set_editor_property('far_tree_share', share)
        for height, pitch in VIEWS:
            cam = plane()
            cam.set_actor_hidden_in_game(True)
            boom = cam.get_components_by_class(unreal.SpringArmComponent)[0]
            rot = unreal.MathLibrary.make_rot_from_xz(fwd, up)
            rot = unreal.Rotator(roll=rot.roll, pitch=rot.pitch + pitch, yaw=rot.yaw)
            cam.set_actor_location_and_rotation(base + up * height, rot, False, True)
            boom.set_world_rotation(rot, False, True)
            pc.set_view_target_with_blend(cam, 0.0)
            since = time.perf_counter()
            yield 12.0   # the far cells stream in
            view = pc.player_camera_manager.get_camera_location()
            entry = {'share': share, 'height_m': height / 100, 'far_trees': planet.get_far_tree_count(),
                     'near_plants': planet.get_instance_count(), 'tiles': planet.get_tile_count(),
                     'view_altitude_m': round(planet.altitude_at(view) / 100.0, 1),
                     'view_on_camera': pc.get_view_target() == cam,
                     'detail_factor': round(planet.get_detail_factor(), 2), 'working_set_mb': working_set_mb()}
            entry.update(frame_stats(since + 4.0))
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            shots.append(entry)
            C.results['shots'] = shots
            C.save()
            yield 1.5
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
