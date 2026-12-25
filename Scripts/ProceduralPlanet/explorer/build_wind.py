"""One wind for the whole planet: plugs it into the vegetation masters of the three foliage packs.

The masters keep their own look and their own behaviour elsewhere: the planet wind only takes over
while MPC_PlanetWind.Enabled is 1, which UPlanetCharacterComponent sets during play. Re-runnable.
"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary
TAG = 'PlanetWind'
MW = '/Game/MWCommon/_Legacy2/Materials/MASTER/'
# Master -> how its world position offset is reached.
ROOT_MASTERS = [
    '/Game/Meadow_Environment_Set/Environment/Foliage/Materials/M_Grass_Material',
    '/Game/Meadow_Environment_Set/Environment/Foliage/Materials/M_Bush',
    # The poplars: left out, they stood still beside swaying oaks (T240).
    '/Game/Meadow_Environment_Set/Environment/Foliage/Materials/M_leaves',
    '/Game/Meadow_Environment_Set/Environment/Foliage/Materials/M_Bark',
    '/Game/Meadow_Environment_Set/Environment/Foliage/Materials/M_Cross',
]
SWITCH_MASTERS = [
    '/Game/NordicForest/Materials/Master/M_NF_Foliage',
    '/Game/NordicForest/Materials/Master/M_NF_Bark',
]
LAYER_MASTERS = [MW + 'MTL_MW_Foliage_Winter_MASTER', MW + 'MTL_MW_General_Winter_MASTER']
# Masters of trunks, bark and dead wood.
WOOD = ['M_Bark', 'M_NF_Bark', 'MTL_MW_General_Winter_MASTER']
# Rigid things that share a plant master.
RIGID = ['MI_Deadwood', 'MI_Trunks', 'MI_Log_End', 'MI_Wood_End', 'MI_Wood_Split', 'MTL_BF_RockLarge_A', 'MTL_BF_DebrisStump_A', 'MTL_BF_DebrisStump_B',
         'MTL_BF_DebrisFallenTree_A', 'MTL_BF_DebrisOldBark', 'MTL_BF_DebrisTrunk_A']

CODE = """
// Rel: vertex - plant base. Away: plant base - walker. Both in world space, Z up.
float2 dir = Direction.xy;
float2 side = float2(-dir.y, dir.x);
float2 base = (Away + Walker).xy;
float H = max(Top.z, 10.0);
float h = max(Rel.z, 0.0);
float k = saturate(h / H);
// Gusts: fronts travelling downwind across the field.
float along = dot(base, dir) - Travel;
float across = dot(base, side);
float gust = 0.6 + 0.28 * sin(along * 0.0042 + sin(across * 0.0017) * 2.0) + 0.12 * sin(along * 0.013 + across * 0.009);
float phase = frac(dot(base, float2(0.0137, 0.0079))) * 6.2832;
// Bending grows with height and with the size of the plant; trunks stay almost still at the foot.
float reach = min(H * 0.2, 35.0) * k * k;
float sway = 1.0 + 0.35 * sin(Time * (H < 200.0 ? 2.6 : 1.1) + phase);
float2 xy = dir * reach * Strength * gust * sway;
// Leaves and blade tips flutter.
float3 p = (Rel + Away + Walker) * 0.06;
float leaf = saturate((k - 0.25) * 2.0);
float3 flutter = float3(sin(Time * 9.0 + p.x + p.z), sin(Time * 11.0 + p.y + p.z), sin(Time * 13.0 + p.x + p.y))
    * 1.4 * Strength * gust * leaf * Flutter;   // wood never does: it would look as if seen through water (T273)
// Plants give way to the walker and the vehicles, and swing back behind them (FPlanetParting, docs/specs/vegetation-ecartee.md).
// Low ones lean from the foot; of bushes and trees only what is beside the stem and at the height of the body moves.
float4 parts[@COUNT@] = { @LIST@ };
float3 foot = Away + Walker;
float2 lean = 0, aside = 0;
float press = 0;
for (int i = 0; i < @COUNT@; ++i)
{
    if (parts[i].w <= 0.0) continue;
    float R = floor(parts[i].w), down = (frac(parts[i].w) - 0.5) / 0.45;
    if (H < 170.0)
    {
        float3 d = foot - parts[i].xyz;
        float l = length(d.xy);
        float w = saturate(1.0 - l / R) * down * (abs(d.z) < 100.0 + R * 0.5 ? 1.0 : 0.0);
        lean += d.xy / max(l, 1.0) * w;
        press = max(press, w);
    }
    else
    {
        float3 v = foot + Rel - parts[i].xyz;
        float l = length(v.xy);
        float height = saturate((v.z + 60.0) / 40.0) * saturate((150.0 + R - v.z) / 60.0);
        aside += v.xy / max(l, 1.0) * saturate(1.0 - l / R) * down * height;
    }
}
lean /= max(length(lean), 1.0);
aside /= max(length(aside), 1.0);
float beside = max(length(Rel.xy) - (H < 450.0 ? 6.0 : 60.0), 0.0);
float2 push = lean * min(h, 60.0) * 0.8 + aside * min(beside * 0.8, 55.0);
float drop = press * h * 0.35 + dot(xy, xy) / max(2.0 * h, 10.0);
float3 moved = float3(xy + push, -drop) + flutter;
return lerp(Original, moved, Enabled * Sway);
"""
PART_COUNT = 12   # FPlanetParting::Count
PARTS = ['Part%d' % i for i in range(PART_COUNT)]
CODE = CODE.replace('@COUNT@', str(PART_COUNT)).replace('@LIST@', ', '.join(PARTS))


def save(asset):
    # The editor refuses to save during play and only says so in the log.
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, False), 'not saved: ' + asset.get_path_name()


def collection():
    path = FOLDER + '/MPC_PlanetWind'
    mpc = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else \
        unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            'MPC_PlanetWind', FOLDER, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    if not mpc.get_editor_property('scalar_parameters'):
        scalars = []
        for name, value in (('Enabled', 0.0), ('Strength', 1.0), ('Travel', 0.0), ('Radius', 90.0)):
            p = unreal.CollectionScalarParameter()
            p.set_editor_property('parameter_name', name)
            p.set_editor_property('default_value', value)
            scalars.append(p)
        vectors = []
        for name, value in (('Direction', unreal.LinearColor(1, 0, 0, 0)), ('Walker', unreal.LinearColor(0, 0, -1e7, 0))):
            p = unreal.CollectionVectorParameter()
            p.set_editor_property('parameter_name', name)
            p.set_editor_property('default_value', value)
            vectors.append(p)
        mpc.set_editor_property('scalar_parameters', scalars)
        mpc.set_editor_property('vector_parameters', vectors)
        save(mpc)
    vectors = list(mpc.get_editor_property('vector_parameters'))
    known = [str(p.get_editor_property('parameter_name')) for p in vectors]
    for name in [n for n in PARTS if n not in known]:
        p = unreal.CollectionVectorParameter()
        p.set_editor_property('parameter_name', name)
        p.set_editor_property('default_value', unreal.LinearColor(0, 0, 0, 0))
        vectors.append(p)
    if len(vectors) > len(known):
        mpc.set_editor_property('vector_parameters', vectors)
        save(mpc)
    return mpc


def node(material, cls, x, y, **props):
    expression = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def wind_node(material, mpc):
    """The custom node with every input wired, except Original."""
    x, y = 400, 1200
    names = ['Original', 'Rel', 'Away', 'Walker', 'Direction', 'Top', 'Time', 'Travel', 'Strength', 'Enabled', 'Sway', 'Flutter'] + PARTS
    custom = node(material, unreal.MaterialExpressionCustom, x + 900, y, code=CODE, desc=TAG,
                  output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for name in names:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    custom.set_editor_property('inputs', pins)

    def param(name, row):
        return node(material, unreal.MaterialExpressionCollectionParameter, x, y + row * 90,
                    collection=mpc, parameter_name=name)

    world = node(material, unreal.MaterialExpressionWorldPosition, x, y - 360,
                 world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    zero = node(material, unreal.MaterialExpressionConstant3Vector, x - 200, y - 240)
    pivot = node(material, unreal.MaterialExpressionTransformPosition, x, y - 240,
                 transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE,
                 transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    MEL.connect_material_expressions(zero, '', pivot, '')
    walker = param('Walker', 0)
    walker_xyz = node(material, unreal.MaterialExpressionComponentMask, x + 200, y, r=True, g=True, b=True)
    MEL.connect_material_expressions(walker, '', walker_xyz, '')
    rel = node(material, unreal.MaterialExpressionSubtract, x + 400, y - 360)
    MEL.connect_material_expressions(world, '', rel, 'A')
    MEL.connect_material_expressions(pivot, '', rel, 'B')
    away = node(material, unreal.MaterialExpressionSubtract, x + 400, y - 240)
    MEL.connect_material_expressions(pivot, '', away, 'A')
    MEL.connect_material_expressions(walker_xyz, '', away, 'B')
    bounds = node(material, unreal.MaterialExpressionPreSkinnedLocalBounds, x, y - 120)
    sway = node(material, unreal.MaterialExpressionScalarParameter, x, y + 700,
                parameter_name='PlanetSway', default_value=1.0)
    wood = material.get_name() in WOOD
    flutter = node(material, unreal.MaterialExpressionScalarParameter, x, y + 620,
                   parameter_name='PlanetFlutter', default_value=0.0 if wood else 1.0)
    sources = {'Rel': (rel, ''), 'Away': (away, ''), 'Walker': (walker_xyz, ''), 'Direction': (param('Direction', 1), ''),
               'Top': (bounds, 'Max'), 'Time': (node(material, unreal.MaterialExpressionTime, x, y + 800), ''),
               'Travel': (param('Travel', 2), ''), 'Strength': (param('Strength', 3), ''),
               'Enabled': (param('Enabled', 5), ''), 'Sway': (sway, ''), 'Flutter': (flutter, '')}
    sources.update({name: (param(name, 12 + i), '') for i, name in enumerate(PARTS)})
    for name, (source, output) in sources.items():
        assert MEL.connect_material_expressions(source, output, custom, name), (material.get_name(), name)
    return custom


def existing(material, source):
    """The wind node already plugged behind source, if any."""
    return source and isinstance(source, unreal.MaterialExpressionCustom) and source.get_editor_property('desc') == TAG


def plug(material, mpc, source, output, connect):
    """Puts the wind between source and its consumer; connect(node) wires the consumer."""
    if existing(material, source):
        if set(PARTS + ['Flutter']) <= {str(n) for n in MEL.get_material_expression_input_names(source)}:
            source.set_editor_property('code', CODE)
            return
        # An older node, with fewer inputs: a new one takes its place, on what it was plugged on. The old one stays there
        # unplugged, which costs nothing: deleting it stopped the editor (!IsRooted, 2026-12-24).
        old = source
        source = list(MEL.get_inputs_for_material_expression(material, old))[0]
        output = str(MEL.get_input_node_output_name_for_material_expression(old, source)) if source else ''
    if not source:
        source, output = node(material, unreal.MaterialExpressionConstant3Vector, 900, 1100), ''
    custom = wind_node(material, mpc)
    assert MEL.connect_material_expressions(source, output, custom, 'Original'), material.get_name()
    assert connect(custom), material.get_name()


def finish(material):
    MEL.recompile_material(material)
    save(material)
    unreal.log('WIND plugged into ' + material.get_name())


def input_of(material, expression, name):
    names = [str(n) for n in MEL.get_material_expression_input_names(expression)]
    return MEL.get_inputs_for_material_expression(material, expression)[names.index(name)], names


def main():
    assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), 'stop play first'
    mpc = collection()
    wpo = unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET
    for path in ROOT_MASTERS:
        m = unreal.load_asset(path)
        source = MEL.get_material_property_input_node(m, wpo)
        output = str(MEL.get_material_property_input_node_output_name(m, wpo)) if source else ''
        plug(m, mpc, source, output, lambda c, m=m: MEL.connect_material_property(c, '', wpo))
        finish(m)
    for path in SWITCH_MASTERS:
        # Inside the pack's own "Wind" switch, so that instances without wind stay still.
        m = unreal.load_asset(path)
        switch = MEL.get_material_property_input_node(m, wpo)
        source, names = input_of(m, switch, 'True')
        output = str(MEL.get_input_node_output_name_for_material_expression(switch, source)) if source else ''
        plug(m, mpc, source, output, lambda c, s=switch: MEL.connect_material_expressions(c, '', s, 'True'))
        finish(m)
    for path in LAYER_MASTERS:
        m = unreal.load_asset(path)
        layer = MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)
        source, names = input_of(m, layer, 'WorldPositionOffset')
        output = str(MEL.get_input_node_output_name_for_material_expression(layer, source)) if source else ''
        plug(m, mpc, source, output, lambda c, t=layer: MEL.connect_material_expressions(c, '', t, 'WorldPositionOffset'))
        finish(m)

    rock = unreal.load_asset('/Game/NordicForest/Materials/Master/M_NF_Rock')
    if not rock.get_editor_property('used_with_instanced_static_meshes'):
        rock.set_editor_property('used_with_instanced_static_meshes', True)
        finish(rock)

    for name in RIGID:
        found = [a for a in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path('/Game', True)
                 if str(a.asset_name) == name]
        for data in found:
            mi = data.get_asset()
            MEL.set_material_instance_scalar_parameter_value(mi, 'PlanetSway', 0.0)
            save(mi)
            unreal.log('WIND rigid ' + str(data.package_name))


main()
