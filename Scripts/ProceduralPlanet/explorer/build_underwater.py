"""Creates M_PlanetUnderwater, the full-screen pass seen while the camera is under water."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
NAME = 'M_PlanetUnderwater'
MEL = unreal.MaterialEditingLibrary

# Lengths in centimetres. A ray that climbs leaves the water at the surface: what is past it (sky, shore)
# is only dimmed over the wet part of the way. What is lit under water got less light the deeper it lies.
CODE = r'''
// The waves gather the sun into a net of bright lines (caustics). Two nets of other sizes, crossed: no tile shows.
struct FSunNet
{
    float Web(float2 uv, float t, int turns)
    {
        float2 p = frac(uv) * 6.28318530718 - 250.0, i = p;
        float c = 1.0;
        for (int n = 0; n < turns; ++n)
        {
            float s = t * (1.0 - 3.5 / float(n + 1));
            i = p + float2(cos(s - i.x) + sin(s + i.y), sin(s - i.y) + cos(s + i.x));
            c += 1.0 / length(float2(p.x / (sin(i.x + s) / 0.005), p.y / (cos(i.y + s) / 0.005)));
        }
        c = 1.17 - pow(c / float(turns), 1.4);
        return saturate(pow(abs(c), 8.0));
    }
    float Net(float2 at, float t)
    {
        float a = Web(at / 330.0, t, 5);
        float b = Web(float2(0.8 * at.x - 0.6 * at.y, 0.6 * at.x + 0.8 * at.y) / 510.0 + 0.37, t * 0.8 + 7.0, 5);
        return lerp(min(a, b), 0.5 * (a + b), 0.4);
    }
};
FSunNet Net;
// The direction comes from the view and the length is capped: a pixel of sky has no position to speak of.
float dist = min(length(World - Eye), 1e7);
float rise = dot(-Toward, Up);
float depth = max(CameraDepth, 0.0);
float wet = rise > 0.001 ? min(dist, depth / rise) : dist;
float3 extinction = max(Absorption + Scattering, 1e-6);
float3 through = exp(-extinction * wet);
float below = max(depth - rise * wet, 0.0);
float3 lit = exp(-Absorption * below);
// The water sends back a few percent of the sun it receives, as a dull surface of that colour would.
float3 body = Scattering / extinction * exp(-Absorption * depth) * (Sunlight * 0.15 / 3.14159);
[branch] if (Caustics > 0.01)
{
    // The sun bends as it enters; its net slides sideways with the depth.
    float3 sun = float3(Sun.xy / 1.33, 0.0);
    sun.z = sqrt(max(1.0 - dot(sun.xy, sun.xy), 0.1));
    float2 lean = sun.xy / sun.z;
    float2 way = -Toward.xy;
    float t = Time * 0.75;
    // On what lies in the water: sharpest from one to a few metres down, gone in the deep, on faces turned to the sun.
    float focus = smoothstep(10.0, 110.0, below) * exp(-below / 1300.0) * exp(-wet / 3000.0) * step(dist, wet + 1.0);
    [branch] if (focus > 0.01)
    {
        float facing = saturate(dot(normalize(Normal.xyz), sun) * 1.4);
        float net = Net.Net(EyeAt.xy + way * wet + lean * below, t);
        lit *= 1.0 + Caustics * focus * facing * (net * 4.0 - 0.6);
    }
    // In the water itself: shafts of light, brightest towards the sun.
    float reach = min(wet, 2400.0);
    float start = InterleavedGradientNoise(Parameters.SvPosition.xy, View.StateFrameIndexMod8);
    float shafts = 0.0, weight = 0.0;
    for (int k = 0; k < 20; ++k)
    {
        float s = (k + start) / 20.0 * reach;
        float under = max(depth - rise * s, 0.0);
        float w = exp(-under / 1500.0 - extinction.g * s);
        shafts += w * Net.Web((EyeAt.xy + way * s + lean * under) / 640.0, t * 0.5, 3);
        weight += w;
    }
    shafts /= max(weight, 1e-4);
    float towards = pow(saturate(dot(-Toward, sun) * 0.5 + 0.5), 3.0);
    body *= max(1.0 + Caustics * exp(-depth / 2000.0) * (0.25 + 1.75 * towards) * (shafts * 4.0 - 0.8), 0.35);
}
float3 seen = Scene.rgb;
// Snell's window: a ray that climbs within 48.6 degrees of the vertical leaves the water and bends towards the horizon, so
// the whole sky fits in a disc overhead. Past it the surface is a mirror of the sea below. The surface is told by its
// shading model (single layer water), so a hull or a rock near it keeps its look.
[branch] if (rise > 0.0 && abs(Model.r - 10.0) < 0.5)
{
    float3 n = normalize(Normal.xyz);
    n *= dot(n, Up) < 0.0 ? -1.0 : 1.0;
    float3 bent = 1.333 * (-Toward + n * dot(Toward, n));
    float out2 = dot(bent, bent);
    float window = 1.0 - smoothstep(0.82, 1.0, out2);
    float3 mirror = seen * 0.35 + Scattering / extinction * exp(-Absorption * depth) * (Sunlight * 0.15 / 3.14159);
    float3 leaving = bent + n * sqrt(max(1.0 - out2, 0.0));
    float high = saturate(dot(leaving, Up));
    float3 sky = Sunlight * lerp(float3(0.075, 0.088, 0.1), float3(0.018, 0.036, 0.07), sqrt(high));
    float glare = saturate(dot(leaving, normalize(Sun.xyz)));
    sky += Sunlight * Caustics * (1.5 * pow(glare, 900.0) + 0.12 * pow(glare, 24.0));
    seen = lerp(mirror, sky, window);
}
return seen * lit * through + body * (1.0 - through);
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
    'Sun': (vector('Sun', (0, 0, 1, 0), 850), ''),
    'EyeAt': (vector('EyeAt', (0, 0, 0, 0), 1050), ''),
    'Caustics': (scalar('Caustics', 0.0, 1250), ''),
    'Time': (node(unreal.MaterialExpressionTime, -700, 1350), ''),
    'Normal': (node(unreal.MaterialExpressionSceneTexture, -700, 1450,
                    scene_texture_id=unreal.SceneTextureId.PPI_WORLD_NORMAL), 'Color'),
    'Model': (node(unreal.MaterialExpressionSceneTexture, -700, 1600,
                   scene_texture_id=unreal.SceneTextureId.PPI_SHADING_MODEL_ID), 'Color'),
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
