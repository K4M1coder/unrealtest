"""M_PlasmaJet: the jet of the ship's outlets (docs/specs/effets-vehicules.md, R118), a small volume marched inside the engine's
cylinder (radius 50, height 100, the outlet at Z -50). Seen from behind, which is how one flies, a painted cone would show nothing.
Parameters: Power 0..1, After 0..1 (afterburner), Slim (length over radius).
Run: UnrealEditor-Cmd -run=pythonscript -script=.../build_jet.py"""
import unreal

FOLDER, NAME = '/Game/ProceduralPlanet/Explorer', 'M_PlasmaJet'
MEL = unreal.MaterialEditingLibrary
path = FOLDER + '/' + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    material = unreal.load_asset(path)
    MEL.delete_all_material_expressions(material)
else:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)


def node(cls, x, y, **props):
    expression = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def local(source, y):
    """World place in the frame of the cylinder: radius 1, Z 0 at the outlet, 1 at the tip."""
    turn = node(unreal.MaterialExpressionTransformPosition, -900, y,
                transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
                transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    assert MEL.connect_material_expressions(source, '', turn, '')
    return turn


CODE = r'''
float3 at = At / 50.0, eye = Eye / 50.0;
at.z = at.z * 0.5 + 0.5;
eye.z = eye.z * 0.5 + 0.5;
float3 d = at - eye;                       // 1 along the ray is this pixel
// The ray against the cylinder.
float a = max(dot(d.xy, d.xy), 1e-7), b = dot(eye.xy, d.xy), c = dot(eye.xy, eye.xy) - 1.0;
float h = b * b - a * c;
if (h <= 0.0) return 0;
h = sqrt(h);
float t0 = (-b - h) / a, t1 = (-b + h) / a;
float dz = abs(d.z) < 1e-6 ? 1e-6 : d.z;
float z0 = -eye.z / dz, z1 = (1.0 - eye.z) / dz;
t0 = max(max(t0, min(z0, z1)), 0.0);
t1 = min(min(t1, max(z0, z1)), Scene / max(Pixel, 1.0));   // what stands in the jet hides the rest of it
if (t1 <= t0) return 0;
const int Steps = 18;
float dt = (t1 - t0) / Steps;
float unit = length(float3(d.xy, d.z * Slim)) * dt;        // length of a step, in radii
float jitter = frac(52.9829189 * frac(dot(Screen, float2(0.06711056, 0.00583715))));
float3 sum = 0;
for (int i = 0; i < Steps; i++)
{
	float3 p = eye + d * (t0 + dt * (i + jitter));
	float z = saturate(p.z), r = length(p.xy);
	// Out of the outlet at its width, a little wider, then drawn to a point.
	float wide = (0.62 + 0.25 * smoothstep(0.0, 0.18, z)) * pow(1.0 - z, 0.55) + 0.02;
	float body = exp(-3.0 * r * r / (wide * wide));
	float core = exp(-14.0 * r * r / (wide * wide)) * (1.0 - z);
	// Torn by the flow, more towards the tip.
	float q = z * Slim;
	float tear = sin(q * 5.0 - Time * 71.0 + p.x * 6.0) * sin(q * 7.3 - Time * 97.0 + p.y * 7.0);
	body *= saturate(1.0 + tear * (0.15 + 0.6 * z)) * pow(1.0 - z, 1.4);
	// The bright knots of a jet pushed past its pressure.
	float knot = pow(0.5 + 0.5 * cos(q * 4.2), 6.0) * exp(-9.0 * r * r / (wide * wide)) * saturate(1.0 - z * 1.3) * After;
	float3 edge = lerp(float3(0.05, 0.22, 1.0), float3(0.42, 0.16, 1.0), saturate(z * 1.4));
	edge = lerp(edge, float3(1.0, 0.32, 0.12), After * smoothstep(0.35, 1.0, z) * 0.8);
	sum += (edge * body * 0.9 + float3(0.55, 0.8, 1.0) * core * 1.6 + float3(0.95, 0.85, 1.0) * knot * 2.4) * unit;
}
float flicker = 0.94 + 0.06 * sin(Time * 113.0);
return sum * flicker * (0.15 + 0.85 * Power) * (1.0 + 0.8 * After) * Shine;
'''
place = node(unreal.MaterialExpressionWorldPosition, -1200, 0)
camera = node(unreal.MaterialExpressionCameraPositionWS, -1200, 150)
shine = node(unreal.MaterialExpressionScalarParameter, -900, 700, parameter_name='Shine', default_value=1.0)
sources = [('At', local(place, 0), ''), ('Eye', local(camera, 150), ''),
           ('Scene', node(unreal.MaterialExpressionSceneDepth, -900, 300), ''), ('Pixel', node(unreal.MaterialExpressionPixelDepth, -900, 380), ''),
           ('Power', node(unreal.MaterialExpressionScalarParameter, -900, 460, parameter_name='Power', default_value=1.0), ''),
           ('After', node(unreal.MaterialExpressionScalarParameter, -900, 540, parameter_name='After', default_value=0.0), ''),
           ('Slim', node(unreal.MaterialExpressionScalarParameter, -900, 620, parameter_name='Slim', default_value=8.0), ''),
           ('Shine', shine, ''), ('Time', node(unreal.MaterialExpressionTime, -900, 780), '')]
pins = []
for name in [s[0] for s in sources] + ['Screen']:
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    pins.append(pin)
jet = node(unreal.MaterialExpressionCustom, -500, 200, inputs=pins, code=CODE, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
for name, source, output in sources:
    assert MEL.connect_material_expressions(source, output, jet, name), name
screen = node(unreal.MaterialExpressionPixelPosition if hasattr(unreal, 'MaterialExpressionPixelPosition') else unreal.MaterialExpressionScreenPosition, -900, 860)
if hasattr(unreal, 'MaterialExpressionPixelPosition'):
    assert MEL.connect_material_expressions(screen, '', jet, 'Screen')
else:
    assert MEL.connect_material_expressions(screen, 'PixelPosition', jet, 'Screen')
# As bright on the screen at noon as at night, nearly: it is hotter than either.
even = node(unreal.MaterialExpressionEyeAdaptationInverse, -250, 200)
PINS = [str(n) for n in MEL.get_material_expression_input_names(even)]
unreal.log('JET pins %s' % PINS)
assert MEL.connect_material_expressions(jet, '', even, PINS[0])
alpha = node(unreal.MaterialExpressionConstant, -450, 420, r=0.9)
assert MEL.connect_material_expressions(alpha, '', even, PINS[1])
gain = node(unreal.MaterialExpressionMultiply, -80, 200, const_b=2.2)
assert MEL.connect_material_expressions(even, '', gain, 'A')
MEL.connect_material_property(gain, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(material)
assert unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False), 'save failed'
unreal.log('JET material saved')
