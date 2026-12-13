# Start Play In Editor. Usage: sh Scripts/agent/ue.sh Scripts/agent/pie_start.py
import unreal
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_begin_play()
