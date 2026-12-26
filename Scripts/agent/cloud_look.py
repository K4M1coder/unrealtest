"""T191: pictures of the cloud layer from fixed cameras (under it looking up, over it looking down) for several
settings of the planet.Cloud* variables. Run: sh Scripts/agent/cloud_look.sh; pictures in Saved/Screenshots."""
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

LOOKS = [('128', '0.02', '0.3,0.7,1,2')]
VIEWS = [(30000.0, 12.0), (110000.0, 0.0), (180000.0, -12.0), (15000000.0, -60.0)]   # cm above the ground under the camera, pitch


def scenario():
    yield 3.0
    w = C.world()
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    pawn = pc.get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 15.0
    base = pawn.get_actor_location()
    up = (base - planet.get_actor_location()).normal()
    fwd = pawn.get_actor_forward_vector()
    fwd = (fwd - up * fwd.dot(up)).normal()
    # The parked plane carries the camera: it does not simulate, so it stays where it is put.
    cam = next(v for v in planet.get_vehicle_pawns() if isinstance(v, unreal.PlanetCraft) and v.get_editor_property('kind').name == 'PLANE')
    boom = cam.get_components_by_class(unreal.SpringArmComponent)[0]
    names = []
    for scale, density, kind in LOOKS:
        for cmd in ('planet.CloudScale ' + scale, 'planet.CloudDensity ' + density, 'planet.CloudType ' + kind):
            unreal.SystemLibrary.execute_console_command(w, cmd)
        for height, pitch in VIEWS:
            rot = unreal.MathLibrary.make_rot_from_xz(fwd, up)
            rot = unreal.Rotator(roll=rot.roll, pitch=rot.pitch + pitch, yaw=rot.yaw)
            cam.set_actor_location_and_rotation(base + up * height, rot, False, True)
            boom.set_world_rotation(rot, False, True)
            pc.set_view_target_with_blend(cam, 0.0)
            yield 4.0
            unreal.SystemLibrary.execute_console_command(w, 'HighResShot 1')
            names.append('%s|%s|%s|%d' % (scale, density, kind, height / 100))
            yield 1.5
    C.results['shots'] = names
    C.save()
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
