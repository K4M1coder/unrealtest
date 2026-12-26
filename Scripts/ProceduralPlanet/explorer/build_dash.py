"""T290: the face of the instruments, M_Dash. Paint under glass by day, lit from behind at night; the picture comes from PlanetDashView.
Run: UnrealEditor-Cmd UnrealMCPTest.uproject -run=pythonscript -script=.../build_dash.py -AllowCommandletRendering"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL, EAL = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
P = unreal.MaterialProperty
path = FOLDER + '/M_Dash'
made = unreal.load_asset(path) if EAL.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_Dash', FOLDER, unreal.Material, unreal.MaterialFactoryNew())
MEL.delete_all_material_expressions(made)
made.set_editor_property('two_sided', True)


def node(kind, x, y, **values):
    expression = MEL.create_material_expression(made, kind, x, y)
    for key, value in values.items():
        expression.set_editor_property(key, value)
    return expression


def link(a, out, b, pin):
    assert MEL.connect_material_expressions(a, out, b, pin), pin


picture = node(unreal.MaterialExpressionTextureSampleParameter2D, -900, 0, parameter_name='Picture')
picture.set_editor_property('texture', unreal.load_asset('/Engine/EngineResources/DefaultTexture'))
assert MEL.connect_material_property(picture, 'RGB', P.MP_BASE_COLOR)
# The lamps behind the dials: enough to read at night, nothing next to the sun.
glow = node(unreal.MaterialExpressionScalarParameter, -900, 300, parameter_name='Glow', default_value=0.22)
lit = node(unreal.MaterialExpressionMultiply, -600, 200)
link(picture, 'RGB', lit, 'A')
link(glow, '', lit, 'B')
even = node(unreal.MaterialExpressionEyeAdaptationInverse, -350, 200)
pins = [str(n) for n in MEL.get_material_expression_input_names(even)]
link(lit, '', even, pins[0])
link(node(unreal.MaterialExpressionConstant, -600, 350, r=1.0), '', even, pins[1])
assert MEL.connect_material_property(even, '', P.MP_EMISSIVE_COLOR)
assert MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -300, 400, r=0.42), '', P.MP_ROUGHNESS)
assert MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -300, 480, r=0.4), '', P.MP_SPECULAR)
MEL.recompile_material(made)
assert EAL.save_loaded_asset(made, only_if_is_dirty=False), 'save failed'
unreal.log('DASH done')
