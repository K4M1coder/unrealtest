"""T200: does a foot sweep ever return an invalid hit? Casts AUDIT_COUNT of them in each biome, on ground, rocks and trees.
Run: sh Scripts/agent/foot_audit.sh"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perf_common as C

SITES = ('Forest', 'Rock', 'Grassland', 'Beach', 'Volcanic', 'TropicalForest', 'Snow', 'Marsh', 'Desert')
BATCH = 20000


def scenario():
    yield 5.0
    w = C.world()
    pawn = unreal.GameplayStatics.get_player_controller(w, 0).get_controlled_pawn()
    planet = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
    body = pawn.get_component_by_class(unreal.PlanetCharacterComponent)
    count = int(os.environ.get('AUDIT_COUNT', '500000'))
    for site in SITES:
        body.teleport_to_direction(planet.find_biome(site).normal())
        yield 15.0
        bad = 0
        for _ in range(count // BATCH):
            bad += planet.audit_foot_sweeps(pawn.get_actor_location(), 4000.0, BATCH)
            yield 0.05
        unreal.log('AUDIT %s: %d sweeps, %d invalid' % (site, count, bad))
        C.results[site] = dict(sweeps=count, invalid=bad)
    C.save()
    unreal.log('AUDIT done')
    unreal.SystemLibrary.execute_console_command(w, 'quit')


C.start(scenario)
