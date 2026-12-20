"""M_PlanetClouds: the engine's cloud material, with its pattern tied to the planet. The world is brought back around the player every
few kilometres (AProceduralPlanet::OriginShift): the engine's own material reads world positions, and every cloud leapt by as much.
Run with -run=pythonscript -AllowCommandletRendering (editor closed)."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer/'
assets = unreal.EditorAssetLibrary
library = unreal.MaterialEditingLibrary
for name in ('MI_PlanetClouds', 'M_PlanetClouds'):
    if assets.does_asset_exist(FOLDER + name):
        assets.delete_asset(FOLDER + name)
# Without a window the registry does not know the engine's folders: the asset is loaded, then copied as an object.
source = unreal.load_asset('/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud')
assert source
master = unreal.AssetToolsHelpers.get_asset_tools().duplicate_asset('M_PlanetClouds', FOLDER.rstrip('/'), source)
assert master
nodes = list(library.get_material_expressions(master))
print('CLOUDS nodes', len(nodes))


def reader(kind):
    """The node of this kind fed by a world position, and that position."""
    for node in nodes:
        if isinstance(node, kind):
            for source in library.get_inputs_for_material_expression(master, node):
                if source and source.get_class().get_name() == 'MaterialExpressionWorldPosition':
                    return node, source
    raise RuntimeError('no reader %s' % kind)


def less(position, other, y):
    """position - other."""
    home = library.create_material_expression(master, unreal.MaterialExpressionSubtract, -3300, y)
    assert library.connect_material_expressions(position, '', home, 'A')
    assert library.connect_material_expressions(other, '', home, 'B')
    return home


# The pattern: in the frame of the clouds (PlanetClouds in PlanetSky.h), a row and an offset for each axis.
divide, position = reader(unreal.MaterialExpressionDivide)
rows = []
for i, axis in enumerate('XYZ'):
    row = library.create_material_expression(master, unreal.MaterialExpressionVectorParameter, -4400, -1400 + 250 * i)
    row.set_editor_property('parameter_name', 'PlanetClouds' + axis)
    row.set_editor_property('default_value', unreal.LinearColor(*[1.0 if j == i else 0.0 for j in range(3)], 0.0))
    along = library.create_material_expression(master, unreal.MaterialExpressionDotProduct, -4100, -1400 + 250 * i)
    assert library.connect_material_expressions(position, '', along, 'A')
    assert library.connect_material_expressions(row, '', along, 'B')
    total = library.create_material_expression(master, unreal.MaterialExpressionAdd, -3900, -1400 + 250 * i)
    assert library.connect_material_expressions(along, '', total, 'A')
    assert library.connect_material_expressions(row, 'A', total, 'B')
    rows.append(total)
for i in (1, 2):
    pair = library.create_material_expression(master, unreal.MaterialExpressionAppendVector, -3700, -1400 + 250 * i)
    assert library.connect_material_expressions(rows[0], '', pair, 'A')
    assert library.connect_material_expressions(rows[i], '', pair, 'B')
    rows[0] = pair
assert library.connect_material_expressions(rows[0], '', divide, 'A')
# The clear ball of 500 m: about the eye, not about the origin of the world.
length, position = reader(unreal.MaterialExpressionLength)
eye = library.create_material_expression(master, unreal.MaterialExpressionCameraPositionWS, -3600, -700)
assert library.connect_material_expressions(less(position, eye, -700), '', length, '')
library.recompile_material(master)
assert assets.save_loaded_asset(master, False)
look = assets.duplicate_asset('/Game/ProceduralPlanet/Prototype/MI_Clouds_Planet_Test', FOLDER + 'MI_PlanetClouds')
library.set_material_instance_parent(look, master)
library.update_material_instance(look)
print('CLOUDS saved', assets.save_loaded_asset(look, False))
