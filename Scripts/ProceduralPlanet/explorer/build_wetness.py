"""Water and snow on the vegetation and the rocks (docs/specs/humidite.md).

Takes every base material used by the species of the planet in the open map and lays the planet's water
and settled snow over its own colour and roughness. MPC_PlanetWind gives what the weather adds; each
vegetation component gives, in custom primitive data 8, the water its place holds. Re-runnable.
Run build_materials.py first (it adds the collection parameters), with play stopped.
"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary
TAG = 'PlanetWetness'
PLACE_SLOT = 8

SNOW = open(unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer/snow.hlsl', encoding='utf-8').read()
WATER = SNOW + 'float water = Forced >= 0.0 ? saturate(Forced) : saturate(Place + Soak);\n' + '''
// What the sea wets at its edge (T292): SeaLine holds its height in the world, half the curve of the planet, the reach of the crests, on or off.
float3 seaAt = LWCToFloat(GetWorldPosition(Parameters));
float3 seaRel = GetTranslatedWorldPosition(Parameters) - ResolvedView.TranslatedWorldCameraOrigin;
float seaOver = seaAt.z + dot(seaRel.xy, seaRel.xy) * SeaLine.y - SeaLine.x;
float seaTop = max(SeaLine.z, 1.0) * (0.7 + 0.6 * SnowLaw.Value(At / 38.0));
float sea = SeaLine.w * (1.0 - smoothstep(0.6, 1.0, seaOver / seaTop)) * smoothstep(-25.0, 0.0, seaOver);
water = max(water, 0.95 * sea);
// Patterns stick to the plant or the rock (At, its own axes, wind left out): in those of the world they jumped each time the world is laid again under the player (D207).
float pixel = GetScreenPosition(Parameters).w * 2.0 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w;
'''

COLOUR = WATER + """
float3 colour = Original.rgb;
float parched = 1.0 - smoothstep(0.02, 0.1, water);
if (Place > 1.5) return Original.rgb * (1.0 - 0.4 * sea);   // under the sea (ProceduralPlanet.cpp): neither wet nor snowed on
colour = lerp(colour, dot(colour, float3(0.3, 0.59, 0.11)) * float3(1.7, 1.3, 0.65), parched * 0.8);
colour *= 1.0 - saturate((water - 0.2) / 0.65) * 0.4;
// Snow rests on what faces the sky; blades and leaf cards keep a dusting.
float depth;
float cover = SnowLaw.MaskAt(SnowCover, Normal.z, At, pixel, depth);
// Blades, leaf cards and thin branches catch a share on every face.
cover = max(cover, SnowCover * 0.35 * saturate(1.0 - abs(Normal.z)) * smoothstep(0.1, 0.6, SnowCover));
return lerp(colour, float3(0.74, 0.76, 0.80), cover);
"""

ROUGHNESS = WATER + """
if (Place > 1.5) return lerp(Original, min(Original, 0.35), sea);
float rough = lerp(Original, min(Original, 0.42), smoothstep(0.4, 0.85, water));
float depth;
return lerp(rough, 0.6, SnowLaw.MaskAt(SnowCover, Normal.z, At, pixel, depth));
"""


def node(material, cls, x, y, **props):
    expression = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def inputs(material, row):
    """The nodes every weathering expression of a material reads."""
    x, y = 900, 1600 + row * 800
    mpc = unreal.load_asset(FOLDER + '/MPC_PlanetWind')
    wired = {'Normal': node(material, unreal.MaterialExpressionVertexNormalWS, x, y)}
    for index, (pin, name) in enumerate((('Soak', 'FoliageSoak'), ('SnowCover', 'SnowCover'), ('Forced', 'WaterForced'))):
        wired[pin] = node(material, unreal.MaterialExpressionCollectionParameter, x, y + 100 + index * 90,
                          collection=mpc, parameter_name=name)
    wired['Place'] = node(material, unreal.MaterialExpressionScalarParameter, x, y + 400, parameter_name='PlaceWater',
                          default_value=0.1, use_custom_primitive_data=True, primitive_data_index=PLACE_SLOT)
    return wired


def weathered(material, code, kind, source, output, row):
    """A custom node applying code over source; returns it."""
    result = node(material, unreal.MaterialExpressionCustom, 1300, 1600 + row * 800, code=code, desc=TAG,
                  output_type=kind)
    wired = inputs(material, row)
    pins = []
    for name in ['Original'] + list(wired):
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    result.set_editor_property('inputs', pins)
    assert MEL.connect_material_expressions(source, output, result, 'Original'), material.get_name()
    for name, expression in wired.items():
        assert MEL.connect_material_expressions(expression, '', result, name), (material.get_name(), name)
    sea_line(material, result, row)
    return result


def sea_line(material, result, row):
    late_pin(material, result, 'SeaLine', lambda: node(material, unreal.MaterialExpressionCollectionParameter, 900, 2150 + row * 800,
                                                       collection=unreal.load_asset(FOLDER + '/MPC_PlanetWind'), parameter_name='SeaLine'))
    late_pin(material, result, 'At', lambda: node(material, unreal.MaterialExpressionLocalPosition, 900, 2250 + row * 800,
                                                  included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS))


def late_pin(material, result, name, source):
    """One more pin, for the nodes laid before it was needed as for the new ones."""
    pins = list(result.get_editor_property('inputs'))
    if name in [str(p.get_editor_property('input_name')) for p in pins]:
        return
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    result.set_editor_property('inputs', pins + [pin])
    assert MEL.connect_material_expressions(source(), '', result, name), (material.get_name(), name)
    wired = MEL.get_inputs_for_material_expression(material, result)
    assert len(wired) == len(pins) + 1 and all(wired), (material.get_name(), 'a pin came loose')


def ours(expression):
    return expression and isinstance(expression, unreal.MaterialExpressionCustom) \
        and expression.get_editor_property('desc') == TAG


def constant(material, value, row):
    return node(material, unreal.MaterialExpressionConstant, 700, 1500 + row * 800, r=value)


FLOAT3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
FLOAT1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1


def direct(material):
    """A material with its own base colour and roughness pins."""
    wanted = [(unreal.MaterialProperty.MP_BASE_COLOR, COLOUR, FLOAT3, None),
              (unreal.MaterialProperty.MP_ROUGHNESS, ROUGHNESS, FLOAT1, 0.6),
              (unreal.MaterialProperty.MP_SUBSURFACE_COLOR, COLOUR, FLOAT3, None)]
    for row, (pin, code, kind, fallback) in enumerate(wanted):
        source = MEL.get_material_property_input_node(material, pin)
        output = str(MEL.get_material_property_input_node_output_name(material, pin)) if source else ''
        if ours(source):
            source.set_editor_property('code', code)
            sea_line(material, source, row)
            continue
        if not source:
            if fallback is None:
                continue
            source, output = constant(material, fallback, row), ''
        result = weathered(material, code, kind, source, output, row)
        assert MEL.connect_material_property(result, '', pin), material.get_name()


def layered(material):
    """A material that carries all its attributes in one wire: break it, weather it, make it again."""
    pin = unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES
    layer = MEL.get_material_property_input_node(material, pin)
    if layer.get_editor_property('desc') == TAG:
        for expression in unreal.ObjectIterator(unreal.MaterialExpressionCustom):
            if expression.get_outer() == material and ours(expression):
                is_colour = 'colour' in expression.get_editor_property('code')
                expression.set_editor_property('code', COLOUR if is_colour else ROUGHNESS)
                sea_line(material, expression, 0)
        return
    output = str(MEL.get_material_property_input_node_output_name(material, pin))
    split = node(material, unreal.MaterialExpressionBreakMaterialAttributes, 1100, 1400)
    assert MEL.connect_material_expressions(layer, output, split, ''), material.get_name()
    joined = node(material, unreal.MaterialExpressionMakeMaterialAttributes, 1800, 1400, desc=TAG)
    changed = {'BaseColor': (COLOUR, FLOAT3), 'SubsurfaceColor': (COLOUR, FLOAT3), 'Roughness': (ROUGHNESS, FLOAT1)}
    names = [str(n) for n in MEL.get_material_expression_input_names(joined)]
    for row, name in enumerate(names):
        if name in changed:
            code, kind = changed[name]
            result = weathered(material, code, kind, split, name, row % 3)
            assert MEL.connect_material_expressions(result, '', joined, name), (material.get_name(), name)
        elif not MEL.connect_material_expressions(split, name, joined, name):
            unreal.log_warning('WETNESS %s: attribute %s not carried over' % (material.get_name(), name))
    assert MEL.connect_material_property(joined, '', pin), material.get_name()


def main():
    assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), 'stop play first'
    mpc = unreal.load_asset(FOLDER + '/MPC_PlanetWind')
    vectors = list(mpc.get_editor_property('vector_parameters'))
    if 'SeaLine' not in [str(p.get_editor_property('parameter_name')) for p in vectors]:
        line = unreal.CollectionVectorParameter()
        line.set_editor_property('parameter_name', 'SeaLine')
        line.set_editor_property('default_value', unreal.LinearColor(0, 0, 1, 0))
        mpc.set_editor_property('vector_parameters', vectors + [line])
        assert unreal.EditorAssetLibrary.save_loaded_asset(mpc, False), 'collection not saved'
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    if not any(isinstance(a, unreal.ProceduralPlanet) for a in actors):
        # From the command line no map is open.
        assert unreal.EditorLoadingAndSavingUtils.load_map('/Game/ProceduralPlanet/PlanetExplorer'), 'map'
        actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    planet = next(a for a in actors if isinstance(a, unreal.ProceduralPlanet))
    masters = set()
    for species in planet.get_editor_property('species'):
        mesh = species.get_editor_property('mesh')
        for slot in mesh.static_materials if mesh else []:
            if slot.material_interface:
                masters.add(slot.material_interface.get_base_material().get_path_name())
    for path in sorted(masters):
        material = unreal.load_asset(path)
        (layered if material.get_editor_property('use_material_attributes') else direct)(material)
        MEL.recompile_material(material)
        assert unreal.EditorAssetLibrary.save_loaded_asset(material, False), 'not saved: ' + path
        unreal.log('WETNESS laid over ' + material.get_name())
    print('weathered materials', len(masters))


main()
