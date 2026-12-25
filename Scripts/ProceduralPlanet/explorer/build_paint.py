"""M_Paint, the matter of every machine (T267, A9): varnish, brushed metal, grained plastic and leather, told apart by the two numbers
each paint already has (Metallic, Roughness). Computed in the space of the part, without a picture nor UVs: the meshes are scripted
and have none worth using. Run in the editor: sh Scripts/agent/ue.sh Scripts/ProceduralPlanet/explorer/build_paint.py"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary
material = unreal.load_asset(FOLDER + '/M_Paint')
unreal.log('PAINT before: %s' % sorted({str(n) for n in MEL.get_scalar_parameter_names(material)} | {str(n) for n in MEL.get_vector_parameter_names(material)}))
material.set_editor_property('tangent_space_normal', False)
P = unreal.MaterialProperty

CODE = r'''
struct FMatter
{
    uint3 Hash(uint3 v)   // pcg3d
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    float3 Three(float3 c) { return float3(Hash(uint3(int3(c) + 65536)) & 0xffffu) / 65535.0; }
    float Value(float3 q)
    {
        float3 c = floor(q), f = q - c;
        f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(lerp(Three(c).x, Three(c + float3(1,0,0)).x, f.x), lerp(Three(c + float3(0,1,0)).x, Three(c + float3(1,1,0)).x, f.x), f.y),
                    lerp(lerp(Three(c + float3(0,0,1)).x, Three(c + float3(1,0,1)).x, f.x), lerp(Three(c + float3(0,1,1)).x, Three(c + float3(1,1,1)).x, f.x), f.y), f.z);
    }
    // Pebbles of hide: how far the nearest crease is, 0 in it.
    float Hide(float3 q)
    {
        float3 c = floor(q);
        float a = 9.0, b = 9.0;
        for (int i = 0; i < 27; ++i)
        {
            float3 o = float3(i % 3, (i / 3) % 3, i / 9) - 1.0;
            float d = length(c + o + 0.15 + 0.7 * Three(c + o) - q);
            if (d < a) { b = a; a = d; } else b = min(b, d);
        }
        return smoothstep(0.0, 0.32, b - a);
    }
};
FMatter M;
float3 n = normalize(N);
float pixel = max(length(ddx(P)), length(ddy(P)));
// Each grain goes out when a pixel covers it: smaller, it would only sparkle.
#define SEEN(SIZE) (1.0 - smoothstep(0.2, 0.55, pixel / (SIZE)))
float metal = step(0.9, Metallic) * step(0.2, Rough);
float hide = step(Metallic, 0.05) * step(0.5, Rough) * step(Rough, 0.7);
float plastic = step(Metallic, 0.05) * step(0.7, Rough);
float varnish = (1.0 - metal) * (1.0 - hide) * (1.0 - plastic);
float3 color = Color.rgb;
float rough = Rough, tone = 1.0;
float3 bent = 0;

// Hands, weather and road: broad smears on everything, which only the reflections tell.
float smear = M.Value(P / 23.0) * 0.6 + M.Value(P / 7.0) * 0.4;
rough += (smear - 0.5) * lerp(0.10, 0.18, metal);

[branch] if (varnish > 0.5)
{
    // Flakes under the varnish of a metallic paint, and the slight orange skin of a sprayed one.
    float3 cell = floor(P / 0.06);
    bent += (M.Three(cell) - 0.5) * 0.10 * Metallic * SEEN(0.12);
    float e = 0.12;
    float h = M.Value(P / 0.5);
    bent += float3(M.Value((P + float3(e,0,0)) / 0.5) - h, M.Value((P + float3(0,e,0)) / 0.5) - h, M.Value((P + float3(0,0,e)) / 0.5) - h) * 0.05 * SEEN(1.0);
}
[branch] if (metal > 0.5)
{
    // Brushed along the length of the machine.
    float3 q = P * float3(0.35, 9.0, 9.0);
    float lines = M.Value(q) * 0.6 + M.Value(q * 2.7) * 0.4;
    float seen = SEEN(0.25);
    rough += (lines - 0.5) * 0.22 * seen;
    tone *= 1.0 + (lines - 0.5) * 0.18 * seen;
    bent += (lines - 0.5) * 0.10 * seen * normalize(cross(n, float3(1.0, 0.02, 0.01)));
}
[branch] if (plastic > 0.5)
{
    // The fine grain that a mould leaves, a little worn.
    float e = 0.03, s = 0.11;
    float h = M.Value(P / s);
    float seen = SEEN(0.22);
    bent += float3(M.Value((P + float3(e,0,0)) / s) - h, M.Value((P + float3(0,e,0)) / s) - h, M.Value((P + float3(0,0,e)) / s) - h) * 0.55 * seen;
    tone *= 1.0 + (h - 0.5) * 0.25 * seen;
    rough -= 0.10 * smoothstep(0.55, 0.8, smear);
}
[branch] if (hide > 0.5 && pixel < 0.4)
{
    float e = 0.05, s = 0.42, seen = SEEN(0.55);
    float3 q = P + 0.25 * (float3(M.Value(P / 1.3), M.Value(P.yzx / 1.3), M.Value(P.zxy / 1.3)) - 0.5);
    float h = M.Hide(q / s);
    bent += float3(h - M.Hide((q + float3(e,0,0)) / s), h - M.Hide((q + float3(0,e,0)) / s), h - M.Hide((q + float3(0,0,e)) / s)) * -0.55 * seen;
    tone *= lerp(1.0, 0.55 + 0.5 * h, seen);
    rough += (0.5 - h) * 0.12 * seen;
}
// A thin, almost even film of dust where it can lie (large patches read as clouds in the varnish); hardly any on glass-smooth lamps.
float lies = smoothstep(0.35, 0.95, n.z) * (0.45 + 0.35 * M.Value(P / 47.0) + 0.25 * M.Value(P / 1.7) + 0.35 * M.Value(P / 0.4) * SEEN(0.8));
lies *= 0.13 * smoothstep(0.08, 0.25, Rough);
color = lerp(color * tone, float3(0.20, 0.165, 0.125), lies);
RoughOut = saturate(lerp(clamp(rough, 0.05, 1.0), 0.9, lies));
MetalOut = Metallic * (1.0 - lies);
bent -= n * dot(bent, n);
NormalOut = normalize(n - bent);
return color;
'''


def node(cls, x, y, **props):
    e = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        e.set_editor_property(key, value)
    return e


# The three parameters are kept, and the nodes of an earlier run: emptying this material stops the editor on an assertion (!IsRooted).
wired = MEL.get_material_property_input_node(material, P.MP_BASE_COLOR)
if isinstance(wired, unreal.MaterialExpressionCustom):
    wired.set_editor_property('code', CODE)
    MEL.recompile_material(material)
    assert unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    unreal.log('PAINT code changed')
else:
    kept = {'Color': wired, 'Metallic': MEL.get_material_property_input_node(material, P.MP_METALLIC),
            'Rough': MEL.get_material_property_input_node(material, P.MP_ROUGHNESS)}
    for pin, e in kept.items():
        unreal.log('PAINT %s from %s' % (pin, e))
        assert e and str(e.get_editor_property('parameter_name')) in ('Color', 'Metallic', 'Roughness')

    shader = node(unreal.MaterialExpressionCustom, -500, 0, code=CODE, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for name in ('P', 'N', 'Color', 'Metallic', 'Rough'):
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    shader.set_editor_property('inputs', pins)
    outs = []
    for name, kind in (('NormalOut', 3), ('RoughOut', 1), ('MetalOut', 1)):
        out = unreal.CustomOutput()
        out.set_editor_property('output_name', name)
        out.set_editor_property('output_type', getattr(unreal.CustomMaterialOutputType, 'CMOT_FLOAT%d' % kind))
        outs.append(out)
    shader.set_editor_property('additional_outputs', outs)
    S = unreal.MaterialVectorCoordTransformSource
    T = unreal.MaterialVectorCoordTransform
    into = node(unreal.MaterialExpressionTransform, -800, 100, transform_source_type=S.TRANSFORMSOURCE_WORLD, transform_type=T.TRANSFORM_LOCAL)
    back = node(unreal.MaterialExpressionTransform, -200, 100, transform_source_type=S.TRANSFORMSOURCE_LOCAL, transform_type=T.TRANSFORM_WORLD)
    assert MEL.connect_material_expressions(node(unreal.MaterialExpressionVertexNormalWS, -1000, 100), '', into, '')
    for source, pin in ((node(unreal.MaterialExpressionLocalPosition, -800, 0), 'P'), (into, 'N'), *((e, pin) for pin, e in kept.items())):
        assert MEL.connect_material_expressions(source, '', shader, pin), pin
    assert MEL.connect_material_expressions(shader, 'NormalOut', back, '')
    assert MEL.connect_material_property(shader, '', P.MP_BASE_COLOR)
    assert MEL.connect_material_property(shader, 'RoughOut', P.MP_ROUGHNESS)
    assert MEL.connect_material_property(shader, 'MetalOut', P.MP_METALLIC)
    assert MEL.connect_material_property(back, '', P.MP_NORMAL)
    MEL.recompile_material(material)
    assert unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    unreal.log('PAINT saved')
