"""What moves and what glows in the ship's cockpit (docs/specs/cockpit.md): throttle, pedals, buttons, the miniature of the ship and the
two materials of the hologram. Places as in PlanetFleet::Fit and PlanetCockpit. Run with UnrealEditor-Cmd -run=pythonscript."""
import sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer')
from craft_kit import *

part = Builder()
part.tube(METAL, (34, -27, 70), (34, -27, 88), 1.3)
part.tube(DARK, (34, -32, 91), (34, -22, 91), 2.3)
part.ball(DARK, (34, -32, 91), 2.3)
part.ball(DARK, (34, -22, 91), 2.3)
part.ball(ORANGE, (32.2, -23.5, 92.4), 0.9)       # afterburner thumb switch
part.save('SM_Throttle', pivot=(34, -27, 68))

part = Builder()
part.tube(METAL, (84, 0, 68), (84, 0, 60), 0.9)
part.box(METAL, (82.5, 0, 57), (2, 9, 12), bevel=0.8, pitch=-30.0)
for z in (53.5, 57, 60.5):
    part.box(DARK, (81.4 + (57 - z) * 0.55, 0, z), (1, 8, 1.2), bevel=0.3, pitch=-30.0)
part.save('SM_Pedal', pivot=(84, 0, 68))

# Lies flat with its face at the origin.
part = Builder()
part.box(DARK, (0, 0, -1.2), (6.0, 8.6, 2.4), bevel=0.5)
part.save('SM_CockpitButton')

# 5 cm of ship: hull, wings, two engines.
part = Builder()
part.loft(BODY, [oval(x, 0, 0, a, c, 2.4, 16) for x, a, c in ((-2.6, 0.45, 0.25), (-1.0, 0.75, 0.4), (0.8, 0.6, 0.36), (2.6, 0.1, 0.06))])
for s in (-1.0, 1.0):
    part.box(BODY, (-0.6, 1.2 * s, 0.05), (1.1, 1.6, 0.1), bevel=0.03)
    part.tube(BODY, (-1.0, 2.0 * s, 0.05), (0.3, 2.0 * s, 0.05), 0.38, sides=12)
    part.box(BODY, (-2.2, 0.5 * s, 0.6), (0.8, 0.08, 0.9), bevel=0.02)
part.save('SM_HoloShip')


def material(name):
    path = FOLDER + '/' + name
    if EAL.does_asset_exist(path):
        made = unreal.load_asset(path)
        MEL.delete_all_material_expressions(made)
    else:
        made = TOOLS.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    made.set_editor_property('two_sided', True)
    made.set_editor_property('use_translucency_vertex_fog', False)
    # Without it the figures leave ghosts behind them when the ship is fast.
    made.set_editor_property('output_translucent_velocity', True)

    def node(cls, x, y, **props):
        expression = MEL.create_material_expression(made, cls, x, y)
        for key, value in props.items():
            expression.set_editor_property(key, value)
        return expression
    return made, node


def custom(node, code, sources, x, y, kind):
    pins = []
    for name, _, _ in sources:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    made = node(unreal.MaterialExpressionCustom, x, y, inputs=pins, code=code, output_type=kind)
    for name, source, output in sources:
        assert MEL.connect_material_expressions(source, output, made, name), name
    return made


def finish(made, node, colour, opacity):
    """The same on the picture by day and by night: the exposure is taken back out."""
    even = node(unreal.MaterialExpressionEyeAdaptationInverse, -150, 0)
    pins = [str(n) for n in MEL.get_material_expression_input_names(even)]
    assert MEL.connect_material_expressions(colour, '', even, pins[0])
    one = node(unreal.MaterialExpressionConstant, -350, 120, r=1.0)
    assert MEL.connect_material_expressions(one, '', even, pins[1])
    MEL.connect_material_property(even, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(opacity, '', unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(made)
    assert EAL.save_loaded_asset(made, only_if_is_dirty=False), 'save failed'


F1, F3, F4 = (getattr(unreal.CustomMaterialOutputType, 'CMOT_FLOAT%d' % n) for n in (1, 3, 4))
made, node = material('M_Hologram')
local = node(unreal.MaterialExpressionTransformPosition, -900, 0, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
             transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
assert MEL.connect_material_expressions(node(unreal.MaterialExpressionWorldPosition, -1150, 0), '', local, '')
paint_node = node(unreal.MaterialExpressionVertexColor, -900, 150)
scalar = lambda name, value, y: node(unreal.MaterialExpressionScalarParameter, -900, y, parameter_name=name, default_value=value)
sources = [('At', local, ''), ('Paint', paint_node, ''), ('Alpha', paint_node, 'A'),
           ('Grid', node(unreal.MaterialExpressionTextureCoordinate, -900, 300), ''),
           ('Focus', node(unreal.MaterialExpressionVectorParameter, -900, 400, parameter_name='Focus', default_value=unreal.LinearColor(0, 0, 0, 0)), ''),
           ('Edge', scalar('Edge', 1.0e6, 600), ''), ('Solid', scalar('Solid', 0.0, 700), ''),
           ('Time', node(unreal.MaterialExpressionTime, -900, 800), '')]
LINES = '''
float2 w = max(fwidth(Grid), 1e-5);
float2 near = abs(frac(Grid + 0.5) - 0.5) / w;          // pixels to the nearest line
float grid = Solid > 0.5 ? 0.0 : saturate(1.4 - min(near.x, near.y));
'''
colour = custom(node, LINES + '''
float sweep = 0.93 + 0.07 * sin(At.z * 9.0 - Time * 5.0);
return (Paint + grid * float3(0.12, 0.45, 0.5)) * sweep;
''', sources, -500, 0, F3)
opacity = custom(node, LINES + '''
float far = length(At.xy - Focus.xy);
return saturate(max(Alpha, grid * 0.85)) * (1.0 - smoothstep(Edge * 0.96, Edge, far));
''', sources, -500, 300, F1)
finish(made, node, colour, opacity)

made, node = material('M_HologramText')
made.set_editor_property('enable_responsive_aa', True)   # figures that change left the old ones behind them
font = node(unreal.MaterialExpressionFontSampleParameter, -900, 0, parameter_name='Font')
font.set_editor_property('font', unreal.load_asset('/Engine/EngineFonts/RobotoDistanceField'))
font.set_editor_property('font_texture_page', 0)
paint_node = node(unreal.MaterialExpressionVertexColor, -900, 300)
opacity = custom(node, '''
float edge = max(fwidth(Ink) * 0.7, 0.02);
return smoothstep(0.5 - edge, 0.5 + edge, Ink);
''', [('Ink', font, 'A')], -500, 300, F1)
colour = custom(node, 'return Paint;', [('Paint', paint_node, '')], -500, 0, F3)
finish(made, node, colour, opacity)

made, node = material('M_CockpitGlass')
made.set_editor_property('output_translucent_velocity', False)
MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -300, 0, r=0.0), '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -300, 120, r=0.04), '', unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(made)
assert EAL.save_loaded_asset(made, only_if_is_dirty=False), 'save failed'
unreal.log('COCKPIT done')
