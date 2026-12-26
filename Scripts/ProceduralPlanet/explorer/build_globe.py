"""Matière des astres vus de loin (G21, G22) : M_PlanetGlobe. Sans éclairage du moteur : chaque globe est éclairé depuis la
direction de son propre soleil (phases), avec un liseré d'atmosphère. Couleur par sommet (PlanetSystemView.cpp).
UnrealEditor-Cmd UnrealMCPTest.uproject -run=pythonscript -script=<ce fichier> -AgentMode"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
MEL = unreal.MaterialEditingLibrary
NAME = 'M_PlanetGlobe'

path = FOLDER + '/' + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    material = unreal.load_asset(path)
    MEL.delete_all_material_expressions(material)
else:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
# A world several thousand kilometres away is not in the fog of the place one stands in.
material.set_editor_property('use_emissive_for_dynamic_area_lighting', False)

GLOBE = r'''
float3 n = normalize(Normal), v = normalize(View), s = normalize(Sun.xyz);
float nl = dot(n, s), rim = pow(1.0 - saturate(dot(n, v)), 2.5);
float air = saturate(HazeAmount);
// The air carries the light a little past the terminator.
float day = lerp(saturate(nl), saturate((nl + 0.12) / 1.12), air);
float3 ground = Albedo.rgb * day;
float3 haze = Haze.rgb * air * (0.06 + 0.55 * rim) * saturate(nl * 1.6 + 0.25);
// A star is darker towards its edge.
float3 star = Albedo.rgb * Glow * (0.45 + 0.55 * saturate(dot(n, v)));
return (ground * (1.0 - 0.6 * rim * air) + haze) * Light + star;
'''
custom = MEL.create_material_expression(material, unreal.MaterialExpressionCustom, -400, 0)
custom.set_editor_property('code', GLOBE)
custom.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
names = ['Albedo', 'Normal', 'View', 'Sun', 'Light', 'Haze', 'HazeAmount', 'Glow']
pins = []
for name in names:
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    pins.append(pin)
custom.set_editor_property('inputs', pins)


def link(cls, pin, y, output='', **props):
    e = MEL.create_material_expression(material, cls, -800, y)
    for k, value in props.items():
        e.set_editor_property(k, value)
    MEL.connect_material_expressions(e, output, custom, pin)


link(unreal.MaterialExpressionVertexColor, 'Albedo', -300)
link(unreal.MaterialExpressionVertexNormalWS, 'Normal', -200)
link(unreal.MaterialExpressionCameraVectorWS, 'View', -100)
link(unreal.MaterialExpressionVectorParameter, 'Sun', 0, parameter_name='Sun', default_value=unreal.LinearColor(1, 0, 0, 0))
link(unreal.MaterialExpressionScalarParameter, 'Light', 150, parameter_name='Light', default_value=2.5)
link(unreal.MaterialExpressionVectorParameter, 'Haze', 250, parameter_name='Haze', default_value=unreal.LinearColor(0.25, 0.45, 1, 0))
link(unreal.MaterialExpressionScalarParameter, 'HazeAmount', 400, parameter_name='HazeAmount', default_value=0.0)
link(unreal.MaterialExpressionScalarParameter, 'Glow', 500, parameter_name='Glow', default_value=0.0)
MEL.connect_material_property(custom, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(material)
assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False), 'save failed'
unreal.log('GLOBE material saved')

# ---------------------------------------------------------------- les étoiles
# One quad per star (UV0 from its middle, UV1.x 1 on the side that trails). Run > 0 stretches them away from Ahead.
NAME = 'M_PlanetStars'
path = FOLDER + '/' + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    material = unreal.load_asset(path)
    MEL.delete_all_material_expressions(material)
else:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
material.set_editor_property('two_sided', True)
material.set_editor_property('apply_fogging', False) if hasattr(material, 'apply_fogging') else None


def nodes(code, names, y):
    e = MEL.create_material_expression(material, unreal.MaterialExpressionCustom, -400, y)
    e.set_editor_property('code', code)
    e.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    made = []
    for name in names:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        made.append(pin)
    e.set_editor_property('inputs', made)
    return e


POINT = r'''
float r = length(UV);
float core = saturate(1.0 - r);
return Colour.rgb * (UV1.y * core * core * (1.0 + 2.0 * Run)) * Shine;
'''
STREAK = r'''
float3 d = normalize(Normal), a = normalize(Ahead.xyz);
float3 gone = normalize(d - a * Run * UV1.x);
return (gone - d) * Size;
'''
custom = nodes(POINT, ['Colour', 'UV', 'Run', 'Shine', 'UV1'], 0)
link(unreal.MaterialExpressionVertexColor, 'Colour', 0)
link(unreal.MaterialExpressionTextureCoordinate, 'UV', 100, coordinate_index=0)
link(unreal.MaterialExpressionScalarParameter, 'Run', 200, parameter_name='Run', default_value=0.0)
link(unreal.MaterialExpressionScalarParameter, 'Shine', 300, parameter_name='Shine', default_value=1.0)
link(unreal.MaterialExpressionTextureCoordinate, 'UV1', 400, coordinate_index=1)
MEL.connect_material_property(custom, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
custom = nodes(STREAK, ['Normal', 'UV1', 'Ahead', 'Run', 'Size'], 600)
link(unreal.MaterialExpressionVertexNormalWS, 'Normal', 500)
link(unreal.MaterialExpressionTextureCoordinate, 'UV1', 600, coordinate_index=1)
link(unreal.MaterialExpressionVectorParameter, 'Ahead', 700, parameter_name='Ahead', default_value=unreal.LinearColor(1, 0, 0, 0))
link(unreal.MaterialExpressionScalarParameter, 'Run', 850, parameter_name='Run', default_value=0.0)
link(unreal.MaterialExpressionScalarParameter, 'Size', 950, parameter_name='Size', default_value=1000.0)
MEL.connect_material_property(custom, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
MEL.recompile_material(material)
assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False), 'save failed'
unreal.log('STARS material saved')

# ---------------------------------------------------------------- les pierres des mondes sans vie
NAME = 'M_PlanetStone'
path = FOLDER + '/' + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    material = unreal.load_asset(path)
    MEL.delete_all_material_expressions(material)
else:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
for flag in ('used_with_instanced_static_meshes', 'used_with_nanite'):
    material.set_editor_property(flag, True)
material.set_editor_property('tangent_space_normal', False)
# The bare rock of the ground (T267) from three sides, its colour taken out: its grain and its relief.
STONE = r'''
float3 p = (Pos - Origin) / 275.0, w = pow(abs(normalize(N)), 4.0);
w /= w.x + w.y + w.z;
float3 c = Texture2DSample(Grain, GrainSampler, p.yz).rgb * w.x + Texture2DSample(Grain, GrainSampler, p.xz).rgb * w.y + Texture2DSample(Grain, GrainSampler, p.xy).rgb * w.z;
float3 f = Texture2DSample(Grain, GrainSampler, p.yz * 4.3).rgb * w.x + Texture2DSample(Grain, GrainSampler, p.xz * 4.3).rgb * w.y + Texture2DSample(Grain, GrainSampler, p.xy * 4.3).rgb * w.z;
float g = dot(c, float3(0.3, 0.6, 0.1)) * (0.5 + 1.4 * dot(f, float3(0.3, 0.6, 0.1)));
// Dust lies on what faces the sky.
float dust = smoothstep(0.55, 0.95, N.z);
#define SIDE(UV) (Texture2DSample(Relief, ReliefSampler, UV).rg * 2.0 - 1.0 + 0.6 * (Texture2DSample(Relief, ReliefSampler, (UV) * 4.3).rg * 2.0 - 1.0))
float3 bump = 0;
bump.yz += SIDE(p.yz) * w.x;
bump.xz += SIDE(p.xz) * w.y;
bump.xy += SIDE(p.xy) * w.z;
NormalOut = normalize(normalize(N) + bump * (1.0 - 0.5 * dust));
return Tint.rgb * lerp(g * 1.2, 0.33, 0.6 * dust);
'''
custom = nodes(STONE, ['Pos', 'Origin', 'N', 'Grain', 'Relief', 'Tint'], 0)
out = unreal.CustomOutput()
out.set_editor_property('output_name', 'NormalOut')
out.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
custom.set_editor_property('additional_outputs', [out])
link(unreal.MaterialExpressionWorldPosition, 'Pos', 0)
link(unreal.MaterialExpressionObjectPositionWS, 'Origin', 100)
link(unreal.MaterialExpressionVertexNormalWS, 'N', 200)
link(unreal.MaterialExpressionTextureObject, 'Grain', 300, texture=unreal.load_asset(FOLDER + '/Ground/T_Ground_Bare_C'))
link(unreal.MaterialExpressionTextureObject, 'Relief', 400, texture=unreal.load_asset(FOLDER + '/Ground/T_Ground_Bare_N'),
     sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
link(unreal.MaterialExpressionVectorParameter, 'Tint', 500, parameter_name='Tint', default_value=unreal.LinearColor(0.6, 0.6, 0.6, 0))
MEL.connect_material_property(custom, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(custom, 'NormalOut', unreal.MaterialProperty.MP_NORMAL)
rough = MEL.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 300)
rough.set_editor_property('r', 0.95)
MEL.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
MEL.recompile_material(material)
assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False), 'save failed'
unreal.log('STONE material saved')
