"""T234: height of the cliff rock. In the editor: exports the normal map, integrates it with height_from_normals.py
(its Python has no Pillow: run that step with the system one), then imports Intermediate/T_PlanetCliffHeight.png.

1. -script="import_cliff_height.py export"    2. python height_from_normals.py Intermediate/cliffn.png Intermediate/T_PlanetCliffHeight.png
3. -script="import_cliff_height.py"           4. build_terrain.py"""
import sys
import unreal

HERE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_intermediate_dir())
if 'export' in sys.argv:
    task = unreal.AssetExportTask()
    task.object = unreal.load_asset('/Game/Brushify/Materials/Landscape/Textures/Cliffs/T_CliffSurface_N')
    task.filename, task.exporter = HERE + '/cliffn.png', unreal.TextureExporterPNG()
    task.automated, task.prompt, task.replace_identical = True, False, True
    assert unreal.Exporter.run_asset_export_task(task)
else:
    task = unreal.AssetImportTask()
    task.filename, task.destination_path = HERE + '/T_PlanetCliffHeight.png', '/Game/ProceduralPlanet/Explorer'
    task.automated, task.replace_existing, task.save = True, True, False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset('/Game/ProceduralPlanet/Explorer/T_PlanetCliffHeight')
    texture.set_editor_property('srgb', False)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_GRAYSCALE)
    assert unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
    unreal.log('HEIGHT imported %dx%d' % (texture.blueprint_get_size_x(), texture.blueprint_get_size_y()))
