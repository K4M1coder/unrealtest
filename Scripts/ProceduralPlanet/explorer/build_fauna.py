"""Wild animals: M_Fauna (walks, flies and swims the bodies in the vertex shader) and one mesh per species in
/Game/ProceduralPlanet/Explorer/Fauna, modelled by PlanetFaunaModel.cpp. In the editor:
sh Scripts/agent/ue.sh Scripts/ProceduralPlanet/explorer/build_fauna.py (ONLY=name to rebuild a few)."""
import os
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer/Fauna'
MEL = unreal.MaterialEditingLibrary
P = unreal.MaterialProperty
KIND = unreal.CustomMaterialOutputType

# Same formulas as PlanetFaunaModel::EMotion describes. Positions in centimetres of a body 100 cm long.
MOVE = r'''
float turn = 6.2831853;
// Pose: how much the limbs do (0 stands, 1 walks, 2 gallops), head to the ground, lying. Stance: shoulder x z, bow, sink of this body.
float run = saturate(Pose.x - 1.0), gait = min(Pose.x, 1.0) * (1.0 + 0.55 * run), lie = Pose.z;
float kind = floor(Tag.x + 0.5);
// At a gallop the hind feet strike almost together, then the fore feet.
float foot = kind < 0.5 && run > 0.0 ? lerp(Tag.y, (Root.x > 0.0 ? 0.45 : 0.0) + (abs(Tag.y - 0.125) < 0.2 ? 0.0 : 0.1), run) : Tag.y;
float whole = turn * (Beat.x + frac(Now * Beat.y));
float a = whole + turn * foot;
float3 p = At;
if (kind < 0.5)
{
    // Leg: the knee folds while the foot comes forward, then the whole leg swings at the hip.
    float2 k = Joint * 100.0, h = Root * 100.0;
    float bend = -Share.y * (0.85 * gait * max(0.0, cos(a)) + 2.6 * lie);
    float2 d = p.xz - k;
    p.xz = k + float2(d.x * cos(bend) - d.y * sin(bend), d.x * sin(bend) + d.y * cos(bend));
    float swing = Share.x * (0.36 * gait * sin(a) + 1.3 * lie);
    d = p.xz - h;
    p.xz = h + float2(d.x * cos(swing) - d.y * sin(swing), d.x * sin(swing) + d.y * cos(swing));
}
else if (kind < 1.5)
{
    // Wing: soaring birds beat now and then, the hand follows the arm.
    float effort = lerp(1.0, smoothstep(0.25, 0.75, sin(Now * 0.55 + Beat.x * 40.0)), Beat.z);
    float side = p.y < 0.0 ? -1.0 : 1.0;
    float2 q = float2(abs(p.y), p.z), k = Joint * 100.0, h = Root * 100.0;
    float hand = Share.y * effort * 0.42 * sin(a - 1.25);
    float2 d = q - k;
    q = k + float2(d.x * cos(hand) - d.y * sin(hand), d.x * sin(hand) + d.y * cos(hand));
    float arm = Share.x * (0.09 + effort * 0.61 * sin(a));
    d = q - h;
    q = h + float2(d.x * cos(arm) - d.y * sin(arm), d.x * sin(arm) + d.y * cos(arm));
    p.yz = float2(q.x * side, q.y);
}
else
{
    float wave = 100.0 * Share.x * sin(a + Share.y * turn * At.x / 100.0);
    if (kind < 2.5) p.y += wave; else p.z += wave;
}
if (Stance.w > 0.0)
{
    // The neck bends from the shoulder on, the fore legs keep out of it.
    float leg = kind < 0.5 ? saturate(Share.x * 3.0) : 0.0;
    float bow = -(Stance.z * Pose.y * (1.0 - lie) + 0.05 * gait * sin(whole * (run > 0.5 ? 1.0 : 2.0))) * smoothstep(-2.0, 13.0, At.x - Stance.x + 0.35 * (At.z - Stance.y)) * (1.0 - leg);
    float2 d = p.xz - Stance.xy;
    p.xz = Stance.xy + float2(d.x * cos(bow) - d.y * sin(bow), d.x * sin(bow) + d.y * cos(bow));
    // A gallop rocks and lifts the whole body.
    p.z += run * (2.6 * sin(whole + 1.2) + 0.07 * At.x * sin(whole)) * (1.0 - 0.75 * leg * saturate(1.0 - At.z / max(Stance.y, 1.0)));
    p.z -= Stance.w * lie;
    if (lie > 0.01 && leg > 0.0) p.z = max(p.z, 0.4);
}
return p - At;
'''

# Coat: fine strands along the body over the painted colours, gone once smaller than a pixel.
COAT = r'''
float3 c = pow(max(Paint, 0.0), 2.2);
float3 q = At * float3(1.6, 5.5, 5.5);
float keep = saturate(1.0 - 1.4 * max(length(ddx(q)), length(ddy(q))));
float3 i = floor(q), f = frac(q);
f = f * f * (3.0 - 2.0 * f);
#define HF(o) frac(sin(dot(i + o, float3(127.1, 311.7, 74.7))) * 43758.5453)
float n = lerp(lerp(lerp(HF(float3(0,0,0)), HF(float3(1,0,0)), f.x), lerp(HF(float3(0,1,0)), HF(float3(1,1,0)), f.x), f.y),
               lerp(lerp(HF(float3(0,0,1)), HF(float3(1,0,1)), f.x), lerp(HF(float3(0,1,1)), HF(float3(1,1,1)), f.x), f.y), f.z);
#undef HF
c *= 1.0 + keep * (1.0 - 0.7 * Gloss) * (n - 0.5) * 0.7;
Rough = lerp(0.92, 0.22, Gloss) + keep * 0.1 * (n - 0.5);
// Rain soaks the coat, snow settles on the back; nothing of the kind under the sea.
float wet = Soak * Air;
c *= lerp(1.0, 0.55, wet * (1.0 - Gloss));
Rough = lerp(Rough, 0.28, wet * 0.8);
float snow = Air * Snow * smoothstep(0.45, 0.85, Facing.z + 0.35 * keep * (n - 0.5)) * (Gloss > 0.95 ? 0.0 : 0.85);
c = lerp(c, 0.8, snow);
Rough = lerp(Rough, 0.85, snow);
// The lantern of the deep: the only fully glossy, bright patch.
Light = c * (Gloss > 0.985 && dot(c, 0.333) > 0.4 ? 1.0 : 0.0);
return c;
'''


def material():
    path = FOLDER + '/M_Fauna'
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        m = unreal.load_asset(path)
        MEL.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_Fauna', FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('used_with_instanced_static_meshes', True)

    def node(cls, x, y, **props):
        e = MEL.create_material_expression(m, cls, x, y)
        for key, value in props.items():
            e.set_editor_property(key, value)
        return e

    def custom(code, inputs, kind, x, y, outputs=()):
        e = node(unreal.MaterialExpressionCustom, x, y, code=code, output_type=kind)
        pins = []
        for name in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property('input_name', name)
            pins.append(pin)
        e.set_editor_property('inputs', pins)
        extra = []
        for name, k in outputs:
            pin = unreal.CustomOutput()
            pin.set_editor_property('output_name', name)
            pin.set_editor_property('output_type', k)
            extra.append(pin)
        e.set_editor_property('additional_outputs', extra)
        for name, (source, pin) in inputs.items():
            assert MEL.connect_material_expressions(source, pin, e, name), name
        return e

    at = node(unreal.MaterialExpressionLocalPosition, -1200, 0, included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    uv = [node(unreal.MaterialExpressionTextureCoordinate, -1200, 100 * i, coordinate_index=i) for i in range(5)]
    data = [node(unreal.MaterialExpressionPerInstanceCustomData, -1400, 600 + 100 * i, data_index=i, const_default_value=v) for i, v in enumerate((0.0, 1.0, 0.0))]
    beat = custom('return float3(A, B, C);', {'A': (data[0], ''), 'B': (data[1], ''), 'C': (data[2], '')}, KIND.CMOT_FLOAT3, -1100, 700)
    now = node(unreal.MaterialExpressionTime, -1200, 900)
    body = [node(unreal.MaterialExpressionPerInstanceCustomData, -1400, 1300 + 100 * i, data_index=4 + i, const_default_value=v) for i, v in enumerate((1.0, 0.0, 0.0))]
    pose = custom('return float3(A, B, C);', {'A': (body[0], ''), 'B': (body[1], ''), 'C': (body[2], '')}, KIND.CMOT_FLOAT3, -1100, 1350)
    own = node(unreal.MaterialExpressionVectorParameter, -1400, 1700, parameter_name='Stance', default_value=unreal.LinearColor(0.0, 0.0, 0.0, 0.0))
    stance = node(unreal.MaterialExpressionAppendVector, -1100, 1700)
    MEL.connect_material_expressions(own, '', stance, 'A')
    MEL.connect_material_expressions(own, 'A', stance, 'B')
    move = custom(MOVE, {'At': (at, ''), 'Tag': (uv[1], ''), 'Root': (uv[2], ''), 'Joint': (uv[3], ''), 'Share': (uv[4], ''), 'Beat': (beat, ''), 'Now': (now, ''), 'Pose': (pose, ''), 'Stance': (stance, '')}, KIND.CMOT_FLOAT3, -700, 400)
    out = node(unreal.MaterialExpressionTransform, -400, 400, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
               transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    MEL.connect_material_expressions(move, '', out, '')
    MEL.connect_material_property(out, '', P.MP_WORLD_POSITION_OFFSET)
    paint = node(unreal.MaterialExpressionVertexColor, -1200, -200)
    weather = unreal.load_asset('/Game/ProceduralPlanet/Explorer/MPC_PlanetWind')
    soak, snow = (node(unreal.MaterialExpressionCollectionParameter, -1200, y, collection=weather, parameter_name=n) for y, n in ((1000, 'FoliageSoak'), (1100, 'SnowCover')))
    air = node(unreal.MaterialExpressionPerInstanceCustomData, -1400, 1000, data_index=3, const_default_value=1.0)
    facing = node(unreal.MaterialExpressionVertexNormalWS, -1200, 1200)
    coat = custom(COAT, {'Paint': (paint, ''), 'Gloss': (paint, 'A'), 'At': (at, ''), 'Soak': (soak, ''), 'Snow': (snow, ''), 'Air': (air, ''), 'Facing': (facing, '')}, KIND.CMOT_FLOAT3, -700, -100, (('Rough', KIND.CMOT_FLOAT1), ('Light', KIND.CMOT_FLOAT3)))
    MEL.connect_material_property(coat, 'return', P.MP_BASE_COLOR)
    MEL.connect_material_property(coat, 'Rough', P.MP_ROUGHNESS)
    glow = node(unreal.MaterialExpressionMultiply, -300, 100, const_b=6.0)
    MEL.connect_material_expressions(coat, 'Light', glow, 'A')
    MEL.connect_material_property(glow, '', P.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -300, 0, r=0.35), '', P.MP_SPECULAR)
    MEL.recompile_material(m)
    assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    return m


skin = material() if os.environ.get('SKIN', '1') == '1' else unreal.load_asset(FOLDER + '/M_Fauna')
only = [n for n in os.environ.get('ONLY', '').split(',') if n]
for i in range(unreal.PlanetFaunaModelLibrary.species_count()):
    mesh = unreal.PlanetFaunaModelLibrary.build_asset(i, FOLDER, skin) if not only or any(n in str(i) for n in only) else None
    if mesh:
        saved = unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
        print('FAUNA', mesh.get_name(), [mesh.get_num_triangles(l) for l in range(mesh.get_num_lods())], saved)
