"""M_Canopy : la toile du parachute (T306, PlanetParachute.cpp). Nylon fin : la lumière passe au travers, la couleur vient des sommets, les
coutures des caissons des coordonnées. En ligne de commande : -run=pythonscript -script=<ce fichier>."""
import unreal

FOLDER, NAME = '/Game/ProceduralPlanet/Explorer', 'M_Canopy'
MEL, P = unreal.MaterialEditingLibrary, unreal.MaterialProperty
CODE = r'''
// Ripstop: a fine grid of thicker threads, and the seams of the cells.
float2 g = abs(frac(UV * float2(18.0, 60.0)) - 0.5), w = fwidth(UV * float2(18.0, 60.0));
float net = max(smoothstep(0.46 - w.x, 0.5, g.x), smoothstep(0.46 - w.y, 0.5, g.y)) * saturate(1.0 - 3.0 * max(w.x, w.y));
float seam = smoothstep(0.03, 0.0, 0.5 - abs(frac(UV.x) - 0.5)) * step(0.0001, UV.x + UV.y);
return Paint * (1.0 - 0.10 * net) * (1.0 - 0.45 * seam);
'''
path = FOLDER + '/' + NAME
if unreal.EditorAssetLibrary.does_asset_exist(path):
    m = unreal.load_asset(path)
    MEL.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
for key, value in (('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE), ('two_sided', True)):
    m.set_editor_property(key, value)


def node(cls, x, y, **props):
    e = MEL.create_material_expression(m, cls, x, y)
    for key, value in props.items():
        e.set_editor_property(key, value)
    return e


e = node(unreal.MaterialExpressionCustom, -400, 0, code=CODE, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
pins = []
for name in ('Paint', 'UV'):
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    pins.append(pin)
e.set_editor_property('inputs', pins)
assert MEL.connect_material_expressions(node(unreal.MaterialExpressionVertexColor, -800, 0), '', e, 'Paint')
assert MEL.connect_material_expressions(node(unreal.MaterialExpressionTextureCoordinate, -800, 200), '', e, 'UV')
through = node(unreal.MaterialExpressionMultiply, -100, 200, const_b=0.55)
assert MEL.connect_material_expressions(e, '', through, 'A')
for source, target in ((e, P.MP_BASE_COLOR), (through, P.MP_SUBSURFACE_COLOR), (node(unreal.MaterialExpressionConstant, -100, 350, r=0.55), P.MP_ROUGHNESS)):
    assert MEL.connect_material_property(source, '', target)
MEL.recompile_material(m)
assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
print('CANOPY saved')
