"""M_PlanetHighClouds: the middle sheet (altocumulus) and the high one (cirrus), two spheres laid by UPlanetHighClouds (docs/specs/nuages.md).
Run with -run=pythonscript -AllowCommandletRendering (editor closed)."""
from pathlib import Path
import runpy
import unreal

graph = runpy.run_path(str(Path(__file__).with_name('build_terrain.py')), run_name='helpers')
new_material, node, custom, FOLDER, MEL = (graph[k] for k in ('new_material', 'node', 'custom', 'FOLDER', 'MEL'))

SHEET = r'''
struct FSheetNoise
{
    uint3 Hash(uint3 v)
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    // Perlin noise, about -0.7 to 0.7, standard deviation 0.25.
    float At(float3 q)
    {
        int3 c = int3(floor(q));
        float3 f = frac(q);
        float3 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
        float sum = 0;
        for (int k = 0; k < 8; ++k)
        {
            int3 o = int3(k & 1, (k >> 1) & 1, (k >> 2) & 1);
            float3 g = float3(Hash(asuint(c + o))) / 2147483647.5 - 1.0;
            float3 w = lerp(1.0 - u, u, float3(o));
            sum += dot(g, f - float3(o)) * (w.x * w.y * w.z);
        }
        return sum;
    }
};
FSheetNoise Noise;
Alpha = 0;
if (max(CoverHere, CoverUsual) <= 0.001) return 0;
float3 up = normalize(P);
float3 at = up * SheetRadius;
float dist = length(Camera);
float3 look = Camera / max(dist, 1.0);
// What a pixel covers on the sheet: an octave finer than that is left out.
float footprint = max(length(ddx(at)), length(ddy(at)));
#define KEEP(cell) saturate(((cell) / max(footprint, 1.0) - 1.5) / 3.0)

float cover = lerp(CoverHere, CoverUsual, smoothstep(2.5e6, 6.0e6, length(up - Viewer) * SheetRadius));
// Systems some forty kilometres wide, seen from space, broken into fields of a few kilometres, seen from the ground.
float3 q = at + (High > 0.5 ? float3(2300.0, -1500.0, 900.0) : float3(-700.0, 1100.0, 500.0)) * Time;
float field = 0.8 * Noise.At(q / 4.0e6 + High * 17.0) + 0.6 * Noise.At(q / 9.0e5 + High * 31.0) + 0.35 * Noise.At(q / 3.5e5 + High * 43.0);
float presence = smoothstep(0.0, 0.5, field + (cover - 0.5) * 1.5 + 0.2);
if (presence <= 0.001) return 0;

float body = 0, shade = 0;
if (High > 0.5)
{
    // Cirrus: fibres combed by the wind along D, bent by slow eddies.
    const float3 D = normalize(float3(0.62, 0.35, 0.70));
    float3 bend = float3(Noise.At(q / 9.0e5 + 3.1), Noise.At(q / 9.0e5 + 11.7), Noise.At(q / 9.0e5 + 23.9));
    float3 c = q + bend * 2.4e5;
    c -= D * dot(c, D) * 0.94;
    float n = 0, amp = 0.9, cell = 1.1e5;
    for (int i = 0; i < 6; ++i)
    {
        float keep = KEEP(cell);
        if (keep > 0.0) n += amp * keep * Noise.At(c / cell + i * 7.3);
        amp *= 0.74; cell *= 0.47;
    }
    body = presence * smoothstep(-0.3, 1.0, n + (presence - 0.5) * 0.4);
    body *= body * 0.55;
}
else
{
    // Altocumulus: rolls and cells, thicker and joined where the cover is high.
    float3 c = q + float3(Noise.At(q / 3.0e5 + 5.3), Noise.At(q / 3.0e5 + 13.1), Noise.At(q / 3.0e5 + 29.7)) * 9.0e4;
    float n = 0, lit = 0, amp = 1.0, cell = 4.2e4;
    for (int i = 0; i < 5; ++i)
    {
        float keep = KEEP(cell);
        if (keep > 0.0)
        {
            n += amp * keep * Noise.At(c / cell + i * 5.9);
            // The same clouds a little towards the sun: what stands there takes the light.
            if (i < 3) lit += amp * keep * Noise.At((c + PlanetSun * 9.0e3) / cell + i * 5.9);
        }
        amp *= 0.6; cell *= 0.42;
    }
    // No plateau: the heart of a cell stays rounded, so that light and shade keep playing on it.
    float open = lerp(0.3, -0.75, saturate(cover * presence));
    body = presence * pow(saturate((n - open) / 1.5), 1.3) * 3.2;
    shade = presence * pow(saturate((lit - open) / 1.5), 1.3) * 3.2;
}
// Seen aslant one looks through more of it.
float slant = max(abs(dot(look, WorldUp)), High > 0.5 ? 0.35 : 0.14);
Alpha = 1.0 - exp(-body / slant);
// Flying through: the sheet has a thickness, it does not cut the view like a pane of glass.
Alpha *= smoothstep(6000.0, 60000.0, dist);

// Each light: what comes straight through the edges towards the eye, what the cloud scatters around.
float3 sum = SkyLight * 1.1;
float3 lightDirs[2] = { SunDir, MoonDir };
float3 lights[2] = { SunLight, MoonLight };
for (int l = 0; l < 2; ++l)
{
    // Up there the sun sets later: the sea horizon lies some ten degrees lower.
    float rise = dot(WorldUp, lightDirs[l]);
    float day = smoothstep(-0.19, 0.0, rise);
    // Low, its light has crossed all the air there is: gold, then red, then nothing.
    float3 warm = l == 0 ? exp(-float3(0.25, 0.95, 2.1) * (1.0 - smoothstep(-0.1, 0.22, rise))) : 1.0;
    float ahead = dot(look, lightDirs[l]);
    float g = 0.72;
    float lobe = (1.0 - g * g) / pow(max(1.0 + g * g - 2.0 * g * ahead, 0.001), 1.5);   // 1 on average
    float thin = exp(-body * 1.2);
    // From below a thick cell is grey, from above it is white.
    float over = saturate(-dot(look, WorldUp) * 4.0 + 0.5);
    float body_light = lerp(exp(-0.7 * body) * 0.65 + 0.3, 0.95, over) * lerp(1.0, exp(-0.8 * shade), 0.6);
    sum += lights[l] * warm * (day * day) / 3.14159 * (body_light + 0.22 * min(lobe, 9.0) * thin);
}
return sum;
'''

material = new_material('M_PlanetHighClouds')
for name, value in (('shading_model', unreal.MaterialShadingModel.MSM_UNLIT), ('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT),
                    ('two_sided', True), ('compute_fog_per_pixel', True), ('apply_cloud_fogging', True)):
    try:
        material.set_editor_property(name, value)
    except Exception as why:
        unreal.log_warning('HIGHCLOUDS %s: %s' % (name, why))
        raise
place = node(material, unreal.MaterialExpressionLocalPosition, -1500, -300)
world = node(material, unreal.MaterialExpressionWorldPosition, -1500, 400)
eye = node(material, unreal.MaterialExpressionCameraPositionWS, -1500, 520)
camera = node(material, unreal.MaterialExpressionSubtract, -1200, 400)
MEL.connect_material_expressions(world, '', camera, 'A')
MEL.connect_material_expressions(eye, '', camera, 'B')


def scalar(name, default, y):
    return node(material, unreal.MaterialExpressionScalarParameter, -1200, y, parameter_name=name, default_value=default)


sun = node(material, unreal.MaterialExpressionSkyAtmosphereLightDirection, -1500, 700)
planet_sun = node(material, unreal.MaterialExpressionTransform, -1200, 700,
                  transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                  transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
assert MEL.connect_material_expressions(sun, '', planet_sun, '')
viewer = node(material, unreal.MaterialExpressionVectorParameter, -1200, 1500, parameter_name='Viewer', default_value=unreal.LinearColor(0, 0, 1, 0))
sources = {
    'P': place, 'Camera': camera, 'WorldUp': node(material, unreal.MaterialExpressionVertexNormalWS, -1200, 560),
    'Time': node(material, unreal.MaterialExpressionTime, -1200, 620),
    'SunDir': sun, 'PlanetSun': planet_sun, 'SunLight': node(material, unreal.MaterialExpressionSkyAtmosphereLightIlluminance, -1200, 800),
    'MoonDir': node(material, unreal.MaterialExpressionSkyAtmosphereLightDirection, -1200, 880, light_index=1),
    'MoonLight': node(material, unreal.MaterialExpressionSkyAtmosphereLightIlluminance, -1200, 960, light_index=1),
    'SkyLight': node(material, unreal.MaterialExpressionSkyAtmosphereDistantLightScatteredLuminance, -1200, 1040),
    'High': scalar('High', 0.0, 1120), 'SheetRadius': scalar('SheetRadius', 1.015e7, 1200),
    'CoverHere': scalar('CoverHere', 0.4, 1280), 'CoverUsual': scalar('CoverUsual', 0.4, 1360), 'Viewer': viewer,
}
shader = custom(material, SHEET, list(sources), [('Alpha', unreal.CustomMaterialOutputType.CMOT_FLOAT1)], -600, 0)
for pin, source in sources.items():
    assert MEL.connect_material_expressions(source, '', shader, pin), pin
assert MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
assert MEL.connect_material_property(shader, 'Alpha', unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(material)
print('HIGHCLOUDS saved', unreal.EditorAssetLibrary.save_loaded_asset(material, False))
