"""PCG_SiteCamp et PCG_SiteRuins : ce qui traîne autour d'un camp et de ruines (B7, E7). Graphe : grille, sol de la planète
(nœud Planet Ground du projet), filtre de densité, élagage, orientation au hasard, pose des maillages. À lancer dans l'éditeur :
sh Scripts/agent/ue.sh Scripts/ProceduralPlanet/explorer/build_site_graphs.py"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEADOW = '/Game/Meadow_Environment_Set/Environment/'
WOOD, PLANTS, ROCKS = MEADOW + 'Fence/Meshes/Fence_Construction_Set/', MEADOW + 'Foliage/Meshes/', '/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/'
GRAPHS = {
    'PCG_SiteCamp': (1500.0, 150.0, 0.62, (0.28, 0.5), (
        (WOOD + 'SM_half_log', 4), (WOOD + 'SM_wood_log_03', 2), (PLANTS + 'SM_Tree_Stump_01', 2), (PLANTS + 'SM_Tree_Stump_02', 2), (PLANTS + 'SM_Tree_Stump_03', 1),
        (PLANTS + 'SM_mushroom_01', 4), (PLANTS + 'SM_mushroom_02', 3), (ROCKS + 'Pebbles_01/S_Pebbles_01_mud', 5))),
    'PCG_SiteRuins': (1800.0, 150.0, 0.5, (0.12, 0.45), (
        (ROCKS + 'Rock_02/S_Rock_02', 6), (ROCKS + 'Slab_02/S_Cliff_Slab_02', 1), (ROCKS + 'Pebbles_01/S_Pebbles_01_mud', 3))),
}


def node(graph, cls, x, **props):
    made = graph.add_node_of_type(cls)
    n, settings = made if isinstance(made, tuple) else (made, made.get_settings())
    n.set_node_position(x, 0)
    for key, value in props.items():
        settings.set_editor_property(key, value)
    return n, settings


for name, (reach, cell, keep, scale, meshes) in GRAPHS.items():
    path = FOLDER + '/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        graph = unreal.load_asset(path)
        for old in list(graph.get_editor_property('nodes')):
            graph.remove_node(old)
    else:
        graph = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.PCGGraph, unreal.PCGGraphFactory())
    grid, _ = node(graph, unreal.PCGCreatePointsGridSettings, 0, grid_extents=unreal.Vector(reach, reach, 50.0), cell_size=unreal.Vector(cell, cell, 100.0),
                   coordinate_space=unreal.PCGCoordinateSpace.LOCAL_COMPONENT)
    ground, _ = node(graph, unreal.PCGPlanetGroundSettings, 250, jitter=cell * 0.45)
    dense, _ = node(graph, unreal.PCGDensityFilterSettings, 500, lower_bound=keep, upper_bound=1.0)
    turn, _ = node(graph, unreal.PCGTransformPointsSettings, 750, rotation_min=unreal.Rotator(roll=-6.0, pitch=-6.0, yaw=0.0), rotation_max=unreal.Rotator(roll=6.0, pitch=6.0, yaw=360.0),
                   scale_min=unreal.Vector(scale[0], scale[0], scale[0]), scale_max=unreal.Vector(scale[1], scale[1], scale[1]), uniform_scale=True)
    spawn, spawner = node(graph, unreal.PCGStaticMeshSpawnerSettings, 1000)
    spawner.set_mesh_selector_type(unreal.PCGMeshSelectorWeighted)
    entries = []
    for mesh, weight in meshes:
        assert unreal.EditorAssetLibrary.does_asset_exist(mesh), mesh
        e = unreal.PCGMeshSelectorWeightedEntry()
        d = e.get_editor_property('descriptor')
        d.set_editor_property('static_mesh', unreal.load_asset(mesh))
        d.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
        d.set_editor_property('instance_end_cull_distance', 15000)
        e.set_editor_property('descriptor', d)
        e.set_editor_property('weight', weight)
        entries.append(e)
    spawner.get_editor_property('mesh_selector_parameters').set_editor_property('mesh_entries', entries)
    for a, b in ((grid, ground), (ground, dense), (dense, turn), (turn, spawn)):
        graph.add_edge(a, 'Out', b, 'In')
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    print(name, len(graph.get_editor_property('nodes')), 'noeuds')
