"""Sea floor life: M_SeaFlora (sways with the swell) and the meshes of PlanetSeaFlora.cpp, in
/Game/ProceduralPlanet/Explorer/Sea. In the editor: sh Scripts/agent/ue.sh Scripts/ProceduralPlanet/explorer/build_sea_flora.py"""
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer/Sea'
MEL = unreal.MaterialEditingLibrary
P = unreal.MaterialProperty
KIND = unreal.CustomMaterialOutputType

# The swell rocks everything together, slowly; each plant a little late on its neighbour, its tips late on its foot.
SWAY = r'''
float turn = 6.2831853;
float late = Tag.y + 0.35 * Who;
float a = turn * (Now * 0.16 - late), b = turn * (Now * 0.37 - late * 2.3);
float reach = 100.0 * Share.x;
return float3(reach * (0.75 * sin(a) + 0.25 * sin(b)), reach * 0.45 * sin(a * 0.7 + 1.3), -0.25 * reach * sin(a) * sin(a));
'''
COLOR = r'''
float3 c = pow(max(Paint, 0.0), 2.2) * lerp(0.8, 1.2, frac(Who * 7.3));
Through = c * 0.7;
return c;
'''

path = FOLDER + '/M_SeaFlora'
if unreal.EditorAssetLibrary.does_asset_exist(path):
    m = unreal.load_asset(path)
    MEL.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_SeaFlora', FOLDER, unreal.Material, unreal.MaterialFactoryNew())
for key, value in (('used_with_instanced_static_meshes', True), ('two_sided', True), ('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)):
    m.set_editor_property(key, value)


def node(cls, x, y, **props):
    e = MEL.create_material_expression(m, cls, x, y)
    for key, value in props.items():
        e.set_editor_property(key, value)
    return e


def custom(code, inputs, x, y, outputs=()):
    e = node(unreal.MaterialExpressionCustom, x, y, code=code, output_type=KIND.CMOT_FLOAT3)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    e.set_editor_property('inputs', pins)
    extra = []
    for name in outputs:
        pin = unreal.CustomOutput()
        pin.set_editor_property('output_name', name)
        pin.set_editor_property('output_type', KIND.CMOT_FLOAT3)
        extra.append(pin)
    e.set_editor_property('additional_outputs', extra)
    for name, (source, pin) in inputs.items():
        assert MEL.connect_material_expressions(source, pin, e, name), name
    return e


who = node(unreal.MaterialExpressionPerInstanceRandom, -1200, 300)
sway = custom(SWAY, {'Tag': (node(unreal.MaterialExpressionTextureCoordinate, -1200, 400, coordinate_index=1), ''),
                     'Share': (node(unreal.MaterialExpressionTextureCoordinate, -1200, 500, coordinate_index=4), ''),
                     'Who': (who, ''), 'Now': (node(unreal.MaterialExpressionTime, -1200, 600), '')}, -800, 400)
out = node(unreal.MaterialExpressionTransform, -500, 400, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
           transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
MEL.connect_material_expressions(sway, '', out, '')
MEL.connect_material_property(out, '', P.MP_WORLD_POSITION_OFFSET)
paint = node(unreal.MaterialExpressionVertexColor, -1200, -100)
color = custom(COLOR, {'Paint': (paint, ''), 'Who': (who, '')}, -800, -100, ('Through',))
MEL.connect_material_property(color, 'return', P.MP_BASE_COLOR)
MEL.connect_material_property(color, 'Through', P.MP_SUBSURFACE_COLOR)
rough = node(unreal.MaterialExpressionOneMinus, -500, 100)
MEL.connect_material_expressions(paint, 'A', rough, '')
MEL.connect_material_property(rough, '', P.MP_ROUGHNESS)
MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -500, 0, r=0.3), '', P.MP_SPECULAR)
MEL.recompile_material(m)
assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)

for i in range(unreal.PlanetSeaFloraLibrary.plant_count()):
    mesh = unreal.PlanetSeaFloraLibrary.build_asset(i, FOLDER, m)
    if mesh:
        print('FAUNA', mesh.get_name(), [mesh.get_num_triangles(l) for l in range(mesh.get_num_lods())], unreal.EditorAssetLibrary.save_loaded_asset(mesh, False))
