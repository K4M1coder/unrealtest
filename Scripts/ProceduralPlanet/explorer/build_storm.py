"""M_Bolt : le canal de la foudre et la lueur du nuage (T304, PlanetStorm.cpp). Le ruban porte son halo : le trait clair au milieu, la lueur
sur les côtés ; Round 1 en fait une tache ronde et douce. En ligne de commande : -run=pythonscript -script=<ce fichier>."""
import unreal

FOLDER, NAME = '/Game/ProceduralPlanet/Explorer', 'M_Bolt'
MEL = unreal.MaterialEditingLibrary
CODE = r'''
float2 P = UV * 2.0 - 1.0;
float u = abs(P.x), r = saturate(1.0 - length(P));
float core = smoothstep(0.11, 0.05, u), halo = 0.05 * pow(saturate(1.0 - u), 3.0);
float3 C = lerp(float3(0.42, 0.52, 1.0), float3(1.0, 0.97, 1.0), core) * (core + halo);
return lerp(C, float3(0.62, 0.68, 1.0) * r * r, saturate(Round)) * Power;
'''
path = FOLDER + '/' + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    m = unreal.load_asset(path)
    MEL.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
for key, value in (('blend_mode', unreal.BlendMode.BLEND_ADDITIVE), ('shading_model', unreal.MaterialShadingModel.MSM_UNLIT), ('two_sided', True)):
    m.set_editor_property(key, value)
e = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
e.set_editor_property('code', CODE)
e.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
pins = []
for name in ('UV', 'Power', 'Round'):
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    pins.append(pin)
e.set_editor_property('inputs', pins)
uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -700, 0)
assert MEL.connect_material_expressions(uv, '', e, 'UV')
for i, name in enumerate(('Power', 'Round')):
    p = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 120 + 100 * i)
    p.set_editor_property('parameter_name', name)
    assert MEL.connect_material_expressions(p, '', e, name)
assert MEL.connect_material_property(e, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(m)
assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
print('STORM M_Bolt saved')
