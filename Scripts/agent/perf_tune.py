"""Cost of each quality setting where the frame is the heaviest (E2): one place, one setting at a time, median of 6 s.
Run: sh Scripts/agent/perf_tune.sh [biome]   Settings: TUNE='name=value;name=value|...' (groups apart by |)."""
import os, statistics, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/agent')
import perf_common as C

BIOME = os.environ.get('BIOME', 'Forest')
DEFAULT = '|'.join([
    'r.ScreenPercentage=75', 'r.ScreenPercentage=66.7', 'r.Shadow.Virtual.ResolutionLodBiasDirectional=1.5',
    'r.Shadow.Virtual.SMRT.RayCountDirectional=0', 'r.Lumen.DiffuseIndirect.Allow=0', 'r.Lumen.Reflections.Allow=0',
    'r.Lumen.HardwareRayTracing=0', 'r.Lumen.ScreenProbeGather.DownsampleFactor=32', 'r.VolumetricCloud=0',
    'r.Nanite.MaxPixelsPerEdge=2', 'r.HairStrands.Enable=0', 'r.AntiAliasingMethod=2', 'r.Tonemapper.Quality=0',
    'r.SkyLight.RealTimeReflectionCapture=0', 'r.DistanceFieldAO=0', 'r.VolumetricFog=0', 'r.MotionBlurQuality=0',
    'r.RayTracing.Enable=0', 'r.Shadow.Virtual.Cache.StaticSeparate=1', 'r.LocalExposure.VisualizeDebugMode=0'])


def scenario():
    yield 3.0
    w = C.world()
    run = lambda text: unreal.SystemLibrary.execute_console_command(w, text)
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    comp = pawn.get_components_by_class(unreal.PlanetCharacterComponent)[0]
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    yield 15.0
    comp.teleport_to_direction(planet.find_biome(BIOME).normal())
    run('planet.Sun 0')
    run('planet.Weather %s' % os.environ.get('WEATHER', '0'))   # left free, a shower in the middle passes for the cost of a setting
    for sun in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-55.0, yaw=40.0), False)
    yield float(os.environ.get('WAIT', '25'))   # the governor of the plants needs a minute to settle
    rows = C.results['rows'] = {}

    def median():
        first = len(C.frames)
        return first

    def note(name, first):
        dts = sorted(f[1] for f in C.frames[first:])
        rows[name] = [round(1000 * statistics.median(dts), 2), round(1000 * dts[int(len(dts) * .99)], 1)]
        unreal.log('TUNE %s %s' % (name, rows[name]))
        C.save()

    C.results['plants'] = planet.get_instance_count()
    first = len(C.frames); yield 8.0; note('base', first)
    for group in filter(None, os.environ.get('TUNE', DEFAULT).split('|')):
        pairs = [p.split('=') for p in group.split(';') if p]
        old = [(n, unreal.SystemLibrary.get_console_variable_string_value(n)) for n, _ in pairs]
        for n, v in pairs:
            run('%s %s' % (n, v))
        yield 3.0
        first = len(C.frames); yield 6.0; note(group, first)
        for n, v in old:
            run('%s %s' % (n, v))
        yield 2.0
    # What each kind of plant costs: hide it, measure, show it again. 'wpo' holds every plant still.
    groups = {}
    for part in planet.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent):
        mesh = part.get_editor_property('static_mesh')
        if mesh:
            groups.setdefault(mesh.get_name(), []).append(part)
    import re
    for rule in filter(None, os.environ.get('HIDE', '').split(';')):
        parts = [part for name, found in groups.items() if re.search(rule, name) for part in found]
        for part in parts:
            part.set_visibility(False)
        yield 2.0
        first = len(C.frames); yield 5.0; note('hide /%s/ (%d)' % (rule, sum(part.get_instance_count() for part in parts)), first)
        for part in parts:
            part.set_visibility(True)
        yield 1.5
    # Leaf cards drawn whole beyond a distance (cm): a picture of each.
    for distance in filter(None, os.environ.get('SOLID', '').split(',')):
        for found in groups.values():
            for part in found:
                part.set_editor_property('nanite_pixel_programmable_distance', float(distance))
        yield 6.0
        first = len(C.frames); yield 6.0; note('leaves whole beyond %s cm' % distance, first)
        run('HighResShot 1')
        yield 2.0
    # Reach of the detailed trees (cm), whole leaves kept as last set above.
    for reach in filter(None, os.environ.get('TREES', '').split(',')):
        radii = list(planet.get_editor_property('tier_radius'))
        radii[2] = float(reach)
        planet.set_editor_property('tier_radius', radii)
        comp.teleport_to_direction(planet.find_biome('Desert').normal())
        yield 8.0
        comp.teleport_to_direction(planet.find_biome(BIOME).normal())
        yield 14.0
        for part in planet.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent):
            part.set_editor_property('nanite_pixel_programmable_distance', 3000.0)
        yield 5.0
        first = len(C.frames); yield 6.0; note('trees to %s cm, %d plants' % (reach, planet.get_instance_count()), first)
        run('HighResShot 1')
        yield 2.0
    for group in filter(None, os.environ.get('SUM', '').split('|')):   # cumulative: never put back
        for n, v in [p.split('=') for p in group.split(';') if p]:
            run('%s %s' % (n, v))
        yield 3.0
        first = len(C.frames); yield 6.0; note('+ ' + group, first)
        run('HighResShot 1')
        yield 2.0
    if os.environ.get('PLANTS'):
        for name, parts in sorted(groups.items()):
            count = sum(part.get_instance_count() for part in parts)
            for part in parts:
                part.set_visibility(False)
            yield 1.5
            first = len(C.frames); yield 4.0; note('hide %s (%d, %d parts)' % (name, count, len(parts)), first)
            for part in parts:
                part.set_visibility(True)
            yield 1.0
        for distance in (1, 1200, 2500):
            for parts in groups.values():
                for part in parts:
                    part.set_world_position_offset_disable_distance(distance)
            yield 3.0
            first = len(C.frames); yield 5.0; note('wind to %d cm' % distance, first)
    first = len(C.frames); yield 6.0; note('base again', first)
    run('stat namedevents')
    run('csvprofile start')
    yield 5.0
    run('csvprofile stop')
    yield 3.0
    run('quit')


C.start(scenario)
