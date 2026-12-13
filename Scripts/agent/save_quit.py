# Close the editor without a save prompt. Only the project's own map and content are saved:
# anything else left dirty (Planet_3km, third-party packs) is dropped on purpose.
# Usage (after pie_stop.py): sh Scripts/agent/ue.sh Scripts/agent/save_quit.py
import unreal
EL = unreal.EditorLoadingAndSavingUtils
mine = [p for p in list(EL.get_dirty_map_packages()) + list(EL.get_dirty_content_packages())
        if p.get_name().startswith('/Game/ProceduralPlanet/Explorer')
        or p.get_name() == '/Game/ProceduralPlanet/PlanetExplorer']
if mine:
    EL.save_packages(mine, True)
unreal.SystemLibrary.quit_editor()
