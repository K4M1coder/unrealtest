"""Screenshots of the running game, one per biome or per weather.

Start the editor and Play In Editor first (start_editor.sh, then pie_start.py), and hold the editor
(coord.py claim editor).

    python Scripts/agent/visit.py biomes Desert Marsh Glacier
    python Scripts/agent/visit.py waters       # sea, river, lake, marsh: from above and from below
    python Scripts/agent/visit.py weather
    python Scripts/agent/visit.py water       # forced states of the surfaces, parched to waterlogged, then snow

Pictures land in Saved/Screenshots as biome_<name> or weather_<name>.
"""
import pathlib
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[2]
STEP = ROOT / 'Intermediate' / 'visit_step.py'
HEAD = """import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
"""
WEATHERS = ['Clear', 'Rain', 'Snow', 'Fog']  # index = value of planet.Weather


def ue(code):
    STEP.write_text(HEAD + code, encoding='utf-8')
    run = subprocess.run(['sh', 'Scripts/agent/ue.sh', STEP.as_posix()], cwd=ROOT, capture_output=True, text=True)
    if run.returncode or 'FAILED' in run.stdout:
        sys.exit(run.stdout + run.stderr)


def console(command):
    ue("unreal.SystemLibrary.execute_console_command(w, '%s')\n" % command)


def noon():
    """Put the sun over the viewer: a place visited on the night side would give black pictures."""
    ue("""for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.DirectionalLight):
    source = a.get_component_by_class(unreal.DirectionalLightComponent)
    if source.get_editor_property('atmosphere_sun_light'):
        sun = source.get_editor_property('atmosphere_sun_light_index') == 0
        a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50 if sun else 50, yaw=35 if sun else 215), False)
""")


def settle():
    """After a jump: the planet turns under the player (and its sun with it), then the ground streams in."""
    time.sleep(9)
    noon()
    time.sleep(5)


def shot(name):
    console('HighResShot 960x540 filename=%s' % name)
    time.sleep(3)


def main(argv):
    if len(argv) >= 2 and argv[0] == 'biomes':
        for name in argv[1:]:
            ue("""c = unreal.GameplayStatics.get_player_character(w, 0)
p = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
d = p.find_biome('%s')
if d.length() < 0.5: raise RuntimeError('not found on this planet')
c.set_actor_location(p.surface_point(d, 200.0), False, True)
""" % name)
            settle()
            shot('biome_' + name)
    elif argv == ['waters']:
        for name in ('sea', 'river', 'lake', 'marsh'):
            ue("""c = unreal.GameplayStatics.get_player_character(w, 0)
p = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
d = p.find_biome('water:%s')
if d.length() < 0.5: raise RuntimeError('no such water on this planet')
c.set_actor_location(p.surface_point(d, 100.0), False, True)
""" % name)
            settle()
            for view, pitch in (('above', -28.0), ('below', 45.0)):
                ue("""c = unreal.GameplayStatics.get_player_character(w, 0)
c.get_controller().set_control_rotation(unreal.Rotator(roll=0.0, pitch=%s, yaw=0.0))
""" % pitch)
                time.sleep(4)
                shot('%s_%s' % (view, name))
    elif argv == ['weather']:
        for value, name in enumerate(WEATHERS):
            console('planet.Weather %d' % value)
            time.sleep(10)
            shot('weather_' + name)
        console('planet.Weather -1')
    elif argv == ['water']:
        noon()
        for name, water, snow in (('parched', 0.0, 0), ('dry', 0.1, 0), ('humid', 0.5, 0), ('soaked', 0.8, 0),
                                  ('waterlogged', 1.0, 0), ('snowed', 0.1, 1)):
            console('planet.Water %s' % water)
            console('planet.SnowCover %s' % snow)
            time.sleep(8)
            shot('water_' + name)
        console('planet.Water -1')
        console('planet.SnowCover -1')
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main(sys.argv[1:])
