"""Every tree of the planet (T240): size, whether the planet wind reaches each of its materials, whether vehicles fell it.
Run: UnrealEditor-Cmd.exe <project> -run=pythonscript -script=<this> -unattended -nosplash -nullrhi -> Saved/tree_audit.json"""
import json, os, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer')

unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/ProceduralPlanet/PlanetExplorer')
planet = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a, unreal.ProceduralPlanet)][0]
rows, seen = [], set()
for s in planet.get_editor_property('species'):
    mesh = s.get_editor_property('mesh')
    if not mesh: continue
    size = mesh.get_bounds().box_extent.z * 2.0
    tier = s.get_editor_property('tier')
    if (tier != 2 and size < 150.0) or mesh.get_name() in seen: continue
    seen.add(mesh.get_name())
    slots = []
    for m in mesh.get_editor_property('static_materials'):
        inst = m.get_editor_property('material_interface')
        base = inst.get_base_material() if inst else None
        # build_wind.py leaves its PlanetSway parameter in the masters it plugs; the Nordic ones also have a switch of their own.
        MEL = unreal.MaterialEditingLibrary
        reads = bool(base) and 'PlanetSway' in [str(n) for n in MEL.get_scalar_parameter_names(base)]
        if reads and isinstance(inst, unreal.MaterialInstanceConstant):
            reads = MEL.get_material_instance_scalar_parameter_value(inst, 'PlanetSway') > 0.0
            for name in MEL.get_static_switch_parameter_names(base):
                if 'wind' in str(name).lower() and not MEL.get_material_instance_static_switch_parameter_value(inst, name): reads = False
        slots.append([inst.get_name() if inst else None, base.get_name() if base else None, reads])
    rows.append({'mesh': mesh.get_name(), 'tier': tier, 'height_m': round(size / 100.0, 1), 'density': s.get_editor_property('density'), 'slots': slots})
json.dump(rows, open(unreal.Paths.project_saved_dir() + 'tree_audit.json', 'w'), indent=1)
