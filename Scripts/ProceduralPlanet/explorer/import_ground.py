"""Imports the ground pictures of pack_ground.py into /Game/ProceduralPlanet/Explorer/Ground. Run in the editor, then build_terrain.py.
A picture older than its asset is left alone."""
import glob, os
import unreal

SOURCE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_intermediate_dir()) + 'ground/'
FOLDER = '/Game/ProceduralPlanet/Explorer/Ground'

for path in sorted(glob.glob(SOURCE + '*.png')):
    path = path.replace('\\', '/')
    name = path.rsplit('/', 1)[1][:-4]
    asset = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + FOLDER[len('/Game/'):] + '/%s.uasset' % name
    if os.path.exists(asset) and os.path.getmtime(asset) > os.path.getmtime(path):
        continue
    task = unreal.AssetImportTask()
    task.filename, task.destination_path = path, FOLDER
    task.automated, task.replace_existing, task.save = True, True, False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(FOLDER + '/' + name)
    is_normal = name.endswith('_N')
    texture.set_editor_property('srgb', not is_normal)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP if is_normal else unreal.TextureCompressionSettings.TC_BC7)
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP if is_normal else unreal.TextureGroup.TEXTUREGROUP_WORLD)
    texture.set_editor_property('virtual_texture_streaming', False)
    assert unreal.EditorAssetLibrary.save_loaded_asset(texture, False), name
    unreal.log('GROUND %s %dx%d' % (name, texture.blueprint_get_size_x(), texture.blueprint_get_size_y()))
