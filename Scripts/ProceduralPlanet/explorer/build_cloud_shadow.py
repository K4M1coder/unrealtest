"""The shadow of the middle and high clouds on the ground (docs/specs/nuages.md). The low clouds have the engine's own.
M_PlanetCloudMap draws how thick both sheets are over 40 km around the viewer into RT_PlanetCloudMap, once in a while (UPlanetHighClouds);
M_PlanetCloudShadow, a light function on the sun, reads it: reckoned for each pixel the same clouds cost 1.1 ms (T247).
Run with -run=pythonscript -AllowCommandletRendering (editor closed)."""
from pathlib import Path
import runpy
import unreal

graph = runpy.run_path(str(Path(__file__).with_name('build_terrain.py')), run_name='helpers')
new_material, node, custom, FOLDER, MEL = (graph[k] for k in ('new_material', 'node', 'custom', 'FOLDER', 'MEL'))
NOISE = Path(__file__).with_name('sheet_noise.hlsl').read_text(encoding='utf-8')

MAP = NOISE + r'''
FSheetNoise Noise;
float3 up = normalize(Anchor + (East * (UV.x * 2.0 - 1.0) + North * (UV.y * 2.0 - 1.0)) * HalfAngle);
float bodies[2];
[unroll] for (int k = 0; k < 2; ++k)
{
    float cover = k ? CoverHigh : CoverMiddle;
    float3 q = Noise.Carried(up * (k ? RadiusHigh : RadiusMiddle), k, BakeTime);
    float presence = cover > 0.001 ? Noise.Presence(q, k, cover) : 0.0;
    // What a point of the map can hold: its fibres are lost in the width of the sun, not in the volume that reads them too.
    bodies[k] = k && presence > 0.0 ? Noise.Fibres(q, presence, HalfAngle * RadiusHigh / 512.0) : 0.0;
    if (k == 0)
    {
        // The cells of the sheet, down to what a point of the map can hold.
        float blur = HalfAngle * RadiusMiddle / 512.0;
        float3 c = Noise.Bent(q);
        float n = 0, amp = 1.0, cell = 4.2e4;
        [unroll] for (int i = 0; i < 3; ++i)
        {
            n += amp * saturate((cell / blur - 1.0) / 2.0) * Noise.At(c / cell + i * 5.9);
            amp *= 0.6; cell *= 0.42;
        }
        float open = lerp(0.3, -0.75, saturate(cover * presence));
        bodies[0] = presence * pow(saturate((n - open) / 1.5), 1.3) * 3.2;
    }
}
return float3(bodies[0], bodies[1], 0.0);
'''

SHADOW = NOISE + r'''
FSheetNoise Noise;
float3 p = float3(dot(FromCentre, AxisX), dot(FromCentre, AxisY), dot(FromCentre, AxisZ));
float3 sun = float3(dot(SunDir, AxisX), dot(SunDir, AxisY), dot(SunDir, AxisZ));
float r = length(p), along = dot(p, sun);
// Low, the sun shines under the sheets and the shadows are longer than the clouds are far apart: nothing left to tell.
float strength = Strength * smoothstep(0.03, 0.15, along / r);
float left = 1.0;
[unroll] for (int k = 0; k < 2; ++k)
{
    float R = k ? RadiusHigh : RadiusMiddle;
    // Where the ray to the sun goes through the sheet, and where that place was when the map was drawn.
    float way = sqrt(max(along * along + (R - r) * (R + r), 0.0)) - along;
    float3 at = p + sun * way;
    float3 then = normalize(Noise.Carried(at, k, Time - BakeTime));
    float2 uv = float2(dot(then, East), dot(then, North)) / (max(dot(then, Anchor), 0.1) * HalfAngle);
    float2 side = abs(uv);
    float body = Map.SampleLevel(MapSampler, uv * 0.5 + 0.5, 0)[k];
    float through = exp(-0.8 * body / max(dot(at / R, sun), k ? 0.35 : 0.25));
    // Past the map, what scattered clouds take on average.
    through = lerp(through, 0.95, smoothstep(0.85, 1.0, max(side.x, side.y)));
    left *= r < R ? through : 1.0;
}
// Even a thick cell lets some light through.
return lerp(1.0, max(left, 0.22), strength);
'''


def world_from(material, name, y):
    world = node(material, unreal.MaterialExpressionWorldPosition, -1500, y)
    centre = node(material, unreal.MaterialExpressionDoubleVectorParameter, -1500, y + 120, parameter_name=name)
    out = node(material, unreal.MaterialExpressionSubtract, -1200, y)
    MEL.connect_material_expressions(world, '', out, 'A')
    MEL.connect_material_expressions(centre, '', out, 'B')
    return out


def build(name, code, sources, vectors, scalars, **props):
    material = new_material(name)
    for key, value in props.items():
        material.set_editor_property(key, value)
    pins = sources(material)
    for i, (key, value) in enumerate(vectors.items()):
        pins[key] = node(material, unreal.MaterialExpressionVectorParameter, -1200, 500 + 160 * i, parameter_name=key, default_value=unreal.LinearColor(*value, 0))
    for i, (key, value) in enumerate(scalars.items()):
        pins[key] = node(material, unreal.MaterialExpressionScalarParameter, -900, 500 + 80 * i, parameter_name=key, default_value=value)
    shader = custom(material, code, list(pins), [], -600, 0)
    for pin, source in pins.items():
        assert MEL.connect_material_expressions(source, '', shader, pin), pin
    assert MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(material)
    print('CLOUDSHADOW %s saved' % name, unreal.EditorAssetLibrary.save_loaded_asset(material, False))


path = FOLDER + '/RT_PlanetCloudMap'
target = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    'RT_PlanetCloudMap', FOLDER, unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew())
for key, value in (('render_target_format', unreal.TextureRenderTargetFormat.RTF_RG16F), ('size_x', 1024), ('size_y', 1024),
                   ('address_x', unreal.TextureAddress.TA_CLAMP), ('address_y', unreal.TextureAddress.TA_CLAMP),
                   ('clear_color', unreal.LinearColor(0, 0, 0, 0))):
    target.set_editor_property(key, value)
print('CLOUDSHADOW map saved', unreal.EditorAssetLibrary.save_loaded_asset(target, False))

FRAME = {'Anchor': (0, 0, 1), 'East': (1, 0, 0), 'North': (0, 1, 0)}
PLACE = {'HalfAngle': 0.2, 'BakeTime': 0.0, 'RadiusMiddle': 1.015e7, 'RadiusHigh': 1.018e7}
build('M_PlanetCloudMap', MAP, lambda m: {'UV': node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 0)}, FRAME,
      dict(PLACE, CoverMiddle=0.4, CoverHigh=0.4), shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
build('M_PlanetCloudShadow', SHADOW, lambda m: {
    'FromCentre': world_from(m, 'Centre', 0), 'Time': node(m, unreal.MaterialExpressionTime, -1200, 200),
    'SunDir': node(m, unreal.MaterialExpressionSkyAtmosphereLightDirection, -1200, 280),
    'Map': node(m, unreal.MaterialExpressionTextureObjectParameter, -1200, 360, parameter_name='Map', texture=target,
                sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
}, dict(FRAME, AxisX=(1, 0, 0), AxisY=(0, 1, 0), AxisZ=(0, 0, 1)), dict(PLACE, Strength=1.0), material_domain=unreal.MaterialDomain.MD_LIGHT_FUNCTION)
