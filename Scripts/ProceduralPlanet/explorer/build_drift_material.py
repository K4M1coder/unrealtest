"""M_Drift : nuée douce pour les poussières et les embruns (Niagara, NS_Drift). À lancer dans l'éditeur :
sh Scripts/agent/ue.sh Scripts/ProceduralPlanet/explorer/build_drift_material.py"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary
path = FOLDER + '/M_Drift'
if unreal.EditorAssetLibrary.does_asset_exist(path):
    m = unreal.load_asset(path)
    MEL.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_Drift', FOLDER, unreal.Material, unreal.MaterialFactoryNew())
for key, value in (('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT), ('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING),
                   ('used_with_niagara_sprites', True), ('two_sided', False), ('tangent_space_normal', False)):
    m.set_editor_property(key, value)


def node(cls, x, y, **props):
    e = MEL.create_material_expression(m, cls, x, y)
    for key, value in props.items():
        e.set_editor_property(key, value)
    return e


# A puff with ragged edges, different for every particle.
CODE = r'''
float2 p = UV * 2.0 - 1.0;
float r = length(p);
float2 q = p * 1.7 + Seed * float2(37.1, 91.7);
float n = 0.0, a = 0.5;
for (int i = 0; i < 4; ++i)
{
    float2 c = floor(q), f = frac(q);
    f = f * f * (3.0 - 2.0 * f);
    float4 h = frac(sin(float4(dot(c, float2(127.1, 311.7)), dot(c + float2(1, 0), float2(127.1, 311.7)), dot(c + float2(0, 1), float2(127.1, 311.7)), dot(c + 1.0, float2(127.1, 311.7)))) * 43758.5453);
    n += a * lerp(lerp(h.x, h.y, f.x), lerp(h.z, h.w, f.x), f.y);
    q = q * 2.13 + 11.3;
    a *= 0.5;
}
return saturate(1.0 - r) * smoothstep(0.25, 0.75, n + 0.35 * (1.0 - r));
'''
puff = node(unreal.MaterialExpressionCustom, -600, 200, code=CODE, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1)
pins = []
for name in ('UV', 'Seed'):
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    pins.append(pin)
puff.set_editor_property('inputs', pins)
color = node(unreal.MaterialExpressionParticleColor, -900, -100)
MEL.connect_material_expressions(node(unreal.MaterialExpressionTextureCoordinate, -900, 200), '', puff, 'UV')
MEL.connect_material_expressions(node(unreal.MaterialExpressionParticleRandom, -900, 320), '', puff, 'Seed')
share = node(unreal.MaterialExpressionMultiply, -350, 200)
MEL.connect_material_expressions(puff, '', share, 'A')
MEL.connect_material_expressions(color, 'A', share, 'B')
soft = node(unreal.MaterialExpressionDepthFade, -150, 200, fade_distance_default=60.0)
MEL.connect_material_expressions(share, '', soft, 'Opacity')
MEL.connect_material_property(color, '', unreal.MaterialProperty.MP_BASE_COLOR)
# Lit like the ground it comes from: a puff of snow is as bright as the snow under it.
MEL.connect_material_property(node(unreal.MaterialExpressionConstant3Vector, -350, -50, constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0)), '', unreal.MaterialProperty.MP_NORMAL)
MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -350, 60, r=0.0), '', unreal.MaterialProperty.MP_SPECULAR)
MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -350, 120, r=1.0), '', unreal.MaterialProperty.MP_ROUGHNESS)
MEL.connect_material_property(soft, '', unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(m)
unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
print('M_Drift', [n for n in MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_OPACITY).get_name().split()])
