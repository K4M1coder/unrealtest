"""Screenshots of the running game, one per biome or per weather.

Start the editor and Play In Editor first (start_editor.sh, then pie_start.py), and hold the editor
(coord.py claim editor).

    python Scripts/agent/visit.py biomes Desert Marsh Glacier
    python Scripts/agent/visit.py weather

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


def shot(name):
    console('HighResShot 960x540 filename=%s' % name)
    time.sleep(3)


def main(argv):
    if len(argv) >= 2 and argv[0] == 'biomes':
        for name in argv[1:]:
            ue("""c = unreal.GameplayStatics.get_player_character(w, 0)
p = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.ProceduralPlanet)[0]
d = p.find_biome('%s')
c.set_actor_location(p.surface_point(d, 200.0), False, True)
""" % name)
            time.sleep(12)
            shot('biome_' + name)
    elif argv == ['weather']:
        for value, name in enumerate(WEATHERS):
            console('planet.Weather %d' % value)
            time.sleep(10)
            shot('weather_' + name)
        console('planet.Weather -1')
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main(sys.argv[1:])
