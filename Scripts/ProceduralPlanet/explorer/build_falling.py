"""M_Falling (pluie, neige) et M_FallingLeaf (feuilles) : la carte graphique place chaque goutte, même table que PlanetFalling.h (T302, T305).
En ligne de commande : -run=pythonscript -script=<ce fichier> -AllowCommandletRendering."""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary

# Place of the drop from the eye, the quad laid along the way it goes across the picture; xyz: where the corner is, w: how much of it is seen.
PLACE = r'''
float3 Box = lerp(float3(1500, 1500, 1000), float3(6000, 6000, 3000), Layer);
float3 Drift = lerp(NearDrift.xyz, FarDrift.xyz, Layer), Eye = lerp(NearEye.xyz, FarEye.xyz, Layer);
float Pace = Own.x, Dice = Own.y;
float3 At = Start / 100.0 * Box + Drift * Pace - Eye;
float Flutter = LEAF ? 55.0 : 9.0 * Kind;
float2 Turn = Dice * float2(6.2832, 39.1);
At += Flutter * float3(sin(Now * Pace * 1.7 + Turn.x), cos(Now * Pace * 1.3 + Turn.y), 0.4 * sin(Now * 2.3 * Pace + Turn.x));
float3 Rel = (frac(At / Box) - 0.5) * Box;
float Dist = length(Rel);
float Seen = frac(Dice * 91.7) < Amount ? 1.0 : 0.0;
// Nothing falls through a hill, a rock or a roof: the lowest open sky of its column.
if (Columns.w < 0.5)
{
    int2 C = int2(floor((Rel.xy + Columns.xy) / 200.0));
    C = ((C % 32) + 32) % 32;
    float Top = SkyMap.Load(int3(C.y, C.x, 0)).r, High = Rel.z + Columns.z;
    if (High < Top || (LEAF && High > Top + 1400.0)) Seen = 0.0;
}
if (length(Rel - Shelter.xyz) < Shelter.w) Seen = 0.0;
// Softly in and out at the ends of the box, and never against the eye.
float3 Edge = abs(Rel) / (Box * 0.5);
Seen *= saturate((1.0 - max(Edge.x, max(Edge.y, Edge.z))) * 6.0);
#if LEAF
float A = Now * (1.5 + 3.0 * Dice) * Pace + Turn.y, B = Now * (0.9 + 1.7 * frac(Dice * 7.7)) + Turn.x;
float3 X = normalize(float3(cos(B) * cos(A * 0.5), sin(B) * cos(A * 0.5), sin(A * 0.5)));
float3 Y = normalize(cross(X, float3(sin(A), cos(A), 0.6)));
float Size = lerp(5.0, 11.0, frac(Dice * 23.3)) * (Seen > 0.0 && Dist > 90.0 ? 1.0 : 0.0);
return float4(Rel + (X * (Corner.x - 0.5) + Y * (Corner.y - 0.5) * 0.7) * Size - Start, Seen);
#else
Seen *= smoothstep(70.0, 190.0, Dist);
// The eye follows a flake longer than a drop: it blurs less.
float3 Past = (Going.xyz * Pace - EyeSpeed.xyz) / (Kind > 0.5 ? 120.0 : 45.0);
float Way = max(length(Past), 0.001);
float Long = clamp(Way, Kind > 0.5 ? 0.0 : 14.0, Kind > 0.5 ? 120.0 : 260.0);
float3 Along = Past / Way, Side = cross(Along, Rel / max(Dist, 1.0));
Side = dot(Side, Side) > 1e-6 ? normalize(Side) : float3(1, 0, 0);
// Never thinner than the picture can draw: wider and fainter instead, or it breaks into dots and fades as one moves.
float Real = Kind > 0.5 ? lerp(1.0, 3.0, Dice * Dice) : 0.22, Wide = max(Real, Dist * (Kind > 0.5 ? 0.0032 : 0.0017));
Seen *= pow(Real / Wide, Kind > 0.5 ? 0.22 : 0.45);
// The same flake drawn along a streak is spread over it.
if (Kind > 0.5) Seen *= pow(Wide / (Wide + Long), 0.2);
if (Seen <= 0.004) return float4(Rel - Start, 0.0);
return float4(Rel + Along * (Corner.x - 0.5) * (Long + Wide) + Side * (Corner.y - 0.5) * Wide - Start, Seen);
#endif
'''
SHAPE = r'''
float2 P = abs(UV * 2.0 - 1.0);
float Round = saturate(1.0 - dot(P, P)), Line = (1.0 - P.y * P.y) * smoothstep(1.0, 0.55, P.x);
return Seen * lerp(Line * 0.55, saturate(Round * 1.8) * 0.95, saturate(Kind));
'''
# A leaf: pointed at both ends, with its rib; round or long after its number.
LEAF = r'''
float2 P = UV * 2.0 - 1.0;
float Half = (1.0 - P.x * P.x) * lerp(0.45, 0.95, frac(Dice * 13.7));
return saturate(Seen * 3.0) * smoothstep(0.0, 0.12, Half - abs(P.y));
'''
TINT = r'''
float D = frac(Dice * 57.3);
float3 C = D < 0.35 ? float3(0.095, 0.125, 0.028) : D < 0.6 ? float3(0.21, 0.155, 0.03) : D < 0.82 ? float3(0.19, 0.075, 0.018) : float3(0.085, 0.045, 0.022);
float Rib = smoothstep(0.02, 0.07, abs(UV.y - 0.5));
return C * lerp(1.35, 1.0, Rib) * lerp(0.75, 1.2, frac(Dice * 5.1));
'''


def build(name, leaf):
    path = FOLDER + '/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        m = unreal.load_asset(path)
        MEL.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    # Lit by the volume of light around the eye, leaves too: Lumen finds no light for a small thing alone in the air, which came out black.
    # The picture of before would wipe out what is thin and quick: these pixels believe the picture of now.
    look = {'two_sided': True, 'blend_mode': unreal.BlendMode.BLEND_TRANSLUCENT, 'shading_model': unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
            'translucency_lighting_mode': unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL, 'enable_responsive_aa': True, 'tangent_space_normal': False}
    for key, value in look.items():
        m.set_editor_property(key, value)

    def node(cls, x, y, **props):
        e = MEL.create_material_expression(m, cls, x, y)
        for key, value in props.items():
            e.set_editor_property(key, value)
        return e

    def custom(code, kind, x, y, **pins):
        e = node(unreal.MaterialExpressionCustom, x, y, code=code, output_type=kind)
        inputs = []
        for pin in pins:
            i = unreal.CustomInput()
            i.set_editor_property('input_name', pin)
            inputs.append(i)
        e.set_editor_property('inputs', inputs)
        for pin, (source, out) in pins.items():
            assert MEL.connect_material_expressions(source, out, e, pin), pin
        return e

    def vector(title, y):
        e = node(unreal.MaterialExpressionVectorParameter, -1500, y, parameter_name=title, default_value=unreal.LinearColor(0, 0, 0, 0))
        both = node(unreal.MaterialExpressionAppendVector, -1250, y)
        MEL.connect_material_expressions(e, '', both, 'A')
        MEL.connect_material_expressions(e, 'A', both, 'B')
        return both, ''
    scalar = lambda title, y: (node(unreal.MaterialExpressionScalarParameter, -1500, y, parameter_name=title, default_value=0.0), '')
    uv = lambda index, y: node(unreal.MaterialExpressionTextureCoordinate, -1500, y, coordinate_index=index)
    mask = lambda source, y, **on: node(unreal.MaterialExpressionComponentMask, -900, y, **dict(dict(r=False, g=False, b=False, a=False), **on))
    layer = mask(None, 1300, r=True)
    MEL.connect_material_expressions(uv(2, 1300), '', layer, '')
    sky = node(unreal.MaterialExpressionTextureObjectParameter, -1500, 1500, parameter_name='SkyMap', texture=unreal.load_asset('/Engine/EngineMaterials/DefaultWhiteGrid'))
    sky.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if sky.get_editor_property('texture').get_editor_property('srgb') else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    place = custom(PLACE.replace('#if LEAF', '#if %d' % leaf).replace('LEAF', '%s' % ('true' if leaf else 'false')), unreal.CustomMaterialOutputType.CMOT_FLOAT4, -600, 0,
                   Start=(node(unreal.MaterialExpressionLocalPosition, -1500, -300), ''), Corner=(uv(0, -200), ''), Own=(uv(1, -100), ''), Layer=(layer, ''),
                   NearDrift=vector('NearDrift', 0), FarDrift=vector('FarDrift', 120), NearEye=vector('NearEye', 240), FarEye=vector('FarEye', 360),
                   Going=vector('Going', 480), EyeSpeed=vector('EyeSpeed', 600), Shelter=vector('Shelter', 720), Columns=vector('Columns', 840),
                   Kind=scalar('Kind', 960), Amount=scalar('Amount', 1060), Now=(node(unreal.MaterialExpressionTime, -1500, 1160), ''), SkyMap=(sky, ''))
    offset = mask(None, 0, r=True, g=True, b=True)
    MEL.connect_material_expressions(place, '', offset, '')
    MEL.connect_material_property(offset, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    share = mask(None, 150, a=True)
    MEL.connect_material_expressions(place, '', share, '')
    seen = node(unreal.MaterialExpressionVertexInterpolator, -300, 150)
    MEL.connect_material_expressions(share, '', seen, '')
    dice = mask(None, 300, g=True)
    MEL.connect_material_expressions(uv(1, 300), '', dice, '')
    if leaf:
        shape = custom(LEAF, unreal.CustomMaterialOutputType.CMOT_FLOAT1, 0, 150, UV=(uv(0, 150), ''), Seen=(seen, ''), Dice=(dice, ''))
        tint = custom(TINT, unreal.CustomMaterialOutputType.CMOT_FLOAT3, 0, -100, UV=(uv(0, -100), ''), Dice=(dice, ''))
        MEL.connect_material_property(shape, '', unreal.MaterialProperty.MP_OPACITY)
        MEL.connect_material_property(tint, '', unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        shape = custom(SHAPE, unreal.CustomMaterialOutputType.CMOT_FLOAT1, 0, 150, UV=(uv(0, 150), ''), Seen=(seen, ''), Kind=scalar('Kind', 400))
        MEL.connect_material_property(shape, '', unreal.MaterialProperty.MP_OPACITY)
        MEL.connect_material_property(node(unreal.MaterialExpressionConstant3Vector, 0, -100, constant=unreal.LinearColor(0.88, 0.91, 0.95, 1.0)), '', unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant3Vector, 0, 0, constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0)), '', unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant, 0, 300, r=0.0), '', unreal.MaterialProperty.MP_SPECULAR)
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant, 0, 360, r=1.0), '', unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m)
    assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False), 'save failed'
    unreal.log('FALLING %s saved' % name)


build('M_Falling', 0)
build('M_FallingLeaf', 1)
