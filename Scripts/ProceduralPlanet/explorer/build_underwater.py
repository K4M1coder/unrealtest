"""Creates M_PlanetUnderwater, the full-screen pass seen while the camera is under water."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
NAME = 'M_PlanetUnderwater'
MEL = unreal.MaterialEditingLibrary

# Lengths in centimetres. A ray that climbs leaves the water at the surface: what is past it (sky, shore)
# is only dimmed over the wet part of the way. What is lit under water got less light the deeper it lies.
CODE = r'''
// The direction comes from the view and the length is capped: a pixel of sky has no position to speak of.
float dist = min(length(World - Eye), 1e7);
float rise = dot(-Toward, Up);
float depth = max(CameraDepth, 0.0);
float wet = rise > 0.001 ? min(dist, depth / rise) : dist;
float3 extinction = max(Absorption + Scattering, 1e-6);
float3 through = exp(-extinction * wet);
float3 lit = exp(-Absorption * max(depth - rise * wet, 0.0));
// The water sends back a few percent of the sun it receives, as a dull surface of that colour would.
float3 body = Scattering / extinction * exp(-Absorption * depth) * (Sunlight * 0.15 / 3.14159);
return Scene.rgb * lit * through + body * (1.0 - through);
'''

path = FOLDER + '/' + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    material = unreal.load_asset(path)
    MEL.delete_all_material_expressions(material)
else:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property('material_domain', unreal.MaterialDomain.MD_POST_PROCESS)
material.set_editor_property('blendable_location', unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_DOF)


def node(cls, x, y, **props):
    expression = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def vector(name, default, y):
    return node(unreal.MaterialExpressionVectorParameter, -700, y, parameter_name=name,
                default_value=unreal.LinearColor(*default))


def scalar(name, default, y):
    return node(unreal.MaterialExpressionScalarParameter, -700, y, parameter_name=name, default_value=default)


inputs = {
    'Scene': (node(unreal.MaterialExpressionSceneTexture, -700, -300,
                   scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0), 'Color'),
    'World': (node(unreal.MaterialExpressionWorldPosition, -700, -150), ''),
    'Eye': (node(unreal.MaterialExpressionCameraPositionWS, -700, -50), ''),
    'Toward': (node(unreal.MaterialExpressionCameraVectorWS, -700, 0), ''),
    'Up': (vector('Up', (0, 0, 1, 0), 50), ''),
    'Absorption': (vector('Absorption', (0.0045, 0.0009, 0.0006, 0), 250), ''),
    'Scattering': (vector('Scattering', (0.00006, 0.00016, 0.0002, 0), 450), ''),
    'CameraDepth': (scalar('CameraDepth', 100.0, 650), ''),
    'Sunlight': (scalar('Sunlight', 8.0, 750), ''),
}
pins = []
for name in inputs:
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    pins.append(pin)
shader = node(unreal.MaterialExpressionCustom, -300, 0, code=CODE, inputs=pins,
              output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
for name, (source, output) in inputs.items():
    assert MEL.connect_material_expressions(source, output, shader, name), name + ' not connected'
assert MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(material)
assert unreal.EditorAssetLibrary.save_loaded_asset(material, False), NAME + ' not saved'
unreal.log('MATERIAL %s built' % NAME)
