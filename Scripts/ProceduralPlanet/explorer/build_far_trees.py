"""Trees of the Nordic pack that keep their leaves far away (B9): the cards that stood for clumps of leaves, seen as balls in rows, are taken
out of the mesh, and Nanite turns the leaves into voxels instead of thinning them. ONLY=Birch_A,Pine_A keeps some.
Run with -run=pythonscript (editor closed)."""
import os
import unreal

TREES = ['Birch_A', 'Aspen_A', 'Rowan_A', 'Pine_A', 'Pine_B', 'Pine_C', 'Pine_D', 'Spruce_A', 'Spruce_B', 'Spruce_C']
save = unreal.EditorAssetLibrary.save_loaded_asset
copier = unreal.GeometryScript_AssetUtils
# The leaf mask fades in the small mips, so that a tree 130 m away stood bare: it thickens with the distance, up to the voxels.
MASK = 'if (S < 0) return A * (1.0 + 5.0 * saturate((D - 6000.0) / 8000.0)); return A * saturate((D - S) / max(E - S, 1.0));'
only = [n for n in os.environ.get('ONLY', '').split(',') if n]

for name in ('M_NF_Foliage', 'M_NF_Bark'):
    master = unreal.load_asset('/Game/NordicForest/Materials/Master/' + name)
    library = unreal.MaterialEditingLibrary
    node = library.get_material_property_input_node(master, unreal.MaterialProperty.MP_OPACITY_MASK)
    fades = [e for e in (library.get_inputs_for_material_expression(master, node) if node else [])
             if isinstance(e, unreal.MaterialExpressionCustom) and 'return A * saturate((D - S)' in e.get_editor_property('code')]
    stale = [e for e in fades if e.get_editor_property('code') != MASK]
    for e in stale:
        e.set_editor_property('code', MASK)
    if stale or not master.get_editor_property('used_with_voxels'):
        master.set_editor_property('used_with_voxels', True)
        unreal.MaterialEditingLibrary.recompile_material(master)
        print('TREE', name, save(master, False))

for name in only or TREES:
    tree = unreal.load_asset('/Game/NordicForest/Meshes/SM_' + name)
    far = [i for i, slot in enumerate(tree.static_materials) if slot.material_interface.get_name().endswith('_Far')]
    mesh = unreal.DynamicMesh()
    lod = unreal.GeometryScriptMeshReadLOD(unreal.GeometryScriptLODType.SOURCE_MODEL, 0)
    copier.copy_mesh_from_static_mesh(tree, mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), lod)
    before = mesh.get_triangle_count()
    for i in far:
        mesh.delete_triangles_by_material_id(i)
    settings = tree.get_editor_property('nanite_settings')
    settings.set_editor_property('shape_preservation', unreal.NaniteShapePreservation.VOXELIZE)
    tree.set_editor_property('nanite_settings', settings)
    options = unreal.GeometryScriptCopyMeshToAssetOptions()
    options.set_editor_property('enable_recompute_normals', False)
    options.set_editor_property('enable_recompute_tangents', False)
    options.set_editor_property('replace_materials', False)
    copier.copy_mesh_to_static_mesh(mesh, tree, options, unreal.GeometryScriptMeshWriteLOD(False, 0))
    print('TREE', name, far, before, '->', mesh.get_triangle_count(), save(tree, False))
