"""What the explorer holds (docs/specs/objets-en-main.md, R146, R147): axe, bow, arrow, rod, float, torch, camp fire, and the fire's flames.
Frame of a held thing: X along it towards the thumb, Z away from the wrist, the origin where the code says the hand is.
Run: UnrealEditor-Cmd -run=pythonscript -script=.../build_gear.py -AllowCommandletRendering"""
import math, random, sys
import unreal
sys.path.insert(0, unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer')
import craft_kit as K
from craft_kit import Builder, DARK, METAL, SEAT, GLASS, RED, WHITE, ORANGE

EAL, MEL, P = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.MaterialProperty


def fresh(name, blend=None, model=None):
    path = K.FOLDER + '/' + name
    if EAL.does_asset_exist(path):
        made = unreal.load_asset(path)
        MEL.delete_all_material_expressions(made)
    else:
        made = K.TOOLS.create_asset(name, K.FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if blend:
        made.set_editor_property('blend_mode', blend)
    if model:
        made.set_editor_property('shading_model', model)
    return made


def node(material, cls, x, y, **props):
    e = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        e.set_editor_property(key, value)
    return e


def custom(material, code, sources, kind, x=-400, y=0):
    pins = []
    for name in sources:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    e = node(material, unreal.MaterialExpressionCustom, x, y, inputs=pins, code=code, output_type=kind)
    for name, (source, output) in sources.items():
        assert MEL.connect_material_expressions(source, output, e, name), name
    return e


F3, F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT3, unreal.CustomMaterialOutputType.CMOT_FLOAT1
NOISE = '''struct FN { float H(float3 p) { return frac(sin(dot(p, float3(127.1, 311.7, 74.7))) * 43758.5453); }
float V(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
return lerp(lerp(lerp(H(i), H(i + float3(1,0,0)), f.x), lerp(H(i + float3(0,1,0)), H(i + float3(1,1,0)), f.x), f.y),
lerp(lerp(H(i + float3(0,0,1)), H(i + float3(1,0,1)), f.x), lerp(H(i + float3(0,1,1)), H(i + float3(1,1,1)), f.x), f.y), f.z); } } N;
'''


def wood(name, grain, pale, dark, rough):
    """Fibres along X, or along the longest way of the part: grain is the scale of the place, 1/cm."""
    m = fresh(name)
    at = node(m, unreal.MaterialExpressionLocalPosition, -900, 0)
    code = NOISE + 'float3 q = At * float3(%s); float a = N.V(q), b = N.V(q * 2.7 + 9), c = N.V(q * 7.1 + 3);\n' % ', '.join(str(g) for g in grain)
    colour = custom(m, code + 'float g = saturate(a * 0.5 + b * 0.3 + c * 0.3); return lerp(float3(%s), float3(%s), g);' % (
        ', '.join(map(str, dark)), ', '.join(map(str, pale))), {'At': (at, '')}, F3)
    MEL.connect_material_property(colour, '', P.MP_BASE_COLOR)
    r = custom(m, code + 'return %s + 0.18 * (b - 0.5);' % rough, {'At': (at, '')}, F1, y=250)
    MEL.connect_material_property(r, '', P.MP_ROUGHNESS)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    return m


def thread():
    m = fresh('MI_GearThread')
    MEL.connect_material_property(node(m, unreal.MaterialExpressionConstant3Vector, -300, 0, constant=unreal.LinearColor(0.5, 0.52, 0.5, 1)), '', P.MP_BASE_COLOR)
    MEL.connect_material_property(node(m, unreal.MaterialExpressionConstant, -300, 200, r=0.45), '', P.MP_ROUGHNESS)
    m.set_editor_property('used_with_instanced_static_meshes', True)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)


FIRE = NOISE + r'''
// The ray against a cylinder of radius 1, height 0 to 1: the flames are marched inside it, seen from any side.
float3 at = At / 50.0, eye = Eye / 50.0;
at.z = at.z * 0.5 + 0.5;
eye.z = eye.z * 0.5 + 0.5;
float3 d = at - eye;
float a = max(dot(d.xy, d.xy), 1e-7), b = dot(eye.xy, d.xy), c = dot(eye.xy, eye.xy) - 1.0;
float h = b * b - a * c;
if (h <= 0.0) return 0;
h = sqrt(h);
float t0 = (-b - h) / a, t1 = (-b + h) / a;
float dz = abs(d.z) < 1e-6 ? 1e-6 : d.z;
float z0 = -eye.z / dz, z1 = (1.0 - eye.z) / dz;
t0 = max(max(t0, min(z0, z1)), 0.0);
t1 = min(min(t1, max(z0, z1)), Scene / max(Pixel, 1.0));
if (t1 <= t0) return 0;
const int Steps = 22;
float dt = (t1 - t0) / Steps, unit = length(float3(d.xy, d.z * 2.4)) * dt;
float jitter = frac(52.9829189 * frac(dot(Screen, float2(0.06711056, 0.00583715))));
float3 sum = 0;
for (int i = 0; i < Steps; i++)
{
	float3 p = eye + d * (t0 + dt * (i + jitter));
	float z = saturate(p.z);
	// Tongues that climb and lick to the sides, the more the higher.
	float3 q = float3(p.xy * 2.6, z * 3.2 - Time * 2.3);
	float2 lick = float2(N.V(q + 11), N.V(q + 47)) - 0.5;
	p.xy += lick * (0.15 + 0.9 * z);
	float r = length(p.xy);
	float tall = max(Power, 0.02) * (0.62 + 0.55 * N.V(float3(p.xy * 2.2, Time * 1.4)));
	float up = z / tall;
	float wide = 0.52 * pow(saturate(1.0 - up), 0.7) * smoothstep(-0.12, 0.10, z);
	float body = saturate((wide - r) * 5.0) * saturate((1.0 - up) * 3.0);
	float torn = N.V(float3(p.xy * 6.0, z * 7.0 - Time * 5.2));
	body *= saturate(torn * 2.4 - 0.55 - up * 0.5);
	float heat = saturate(body * (1.25 - up));
	sum += lerp(float3(1.0, 0.13, 0.012), float3(1.0, 0.60, 0.20), heat) * body * unit;
}
return sum * Power * 13.0;
'''


def campfire():
    m = fresh('M_Campfire', unreal.BlendMode.BLEND_ADDITIVE, unreal.MaterialShadingModel.MSM_UNLIT)

    def local(source, y):
        kind = unreal.MaterialPositionTransformSource
        turn = node(m, unreal.MaterialExpressionTransformPosition, -900, y, transform_source_type=kind.TRANSFORMPOSSOURCE_WORLD, transform_type=kind.TRANSFORMPOSSOURCE_LOCAL)
        assert MEL.connect_material_expressions(source, '', turn, '')
        return turn
    screen = node(m, unreal.MaterialExpressionPixelPosition if hasattr(unreal, 'MaterialExpressionPixelPosition') else unreal.MaterialExpressionScreenPosition, -900, 860)
    glow = custom(m, FIRE, {
        'At': (local(node(m, unreal.MaterialExpressionWorldPosition, -1200, 0), 0), ''), 'Eye': (local(node(m, unreal.MaterialExpressionCameraPositionWS, -1200, 150), 150), ''),
        'Scene': (node(m, unreal.MaterialExpressionSceneDepth, -900, 300), ''), 'Pixel': (node(m, unreal.MaterialExpressionPixelDepth, -900, 380), ''),
        'Power': (node(m, unreal.MaterialExpressionScalarParameter, -900, 460, parameter_name='Power', default_value=1.0), ''),
        'Time': (node(m, unreal.MaterialExpressionTime, -900, 780), ''),
        'Screen': (screen, '' if hasattr(unreal, 'MaterialExpressionPixelPosition') else 'PixelPosition')}, F3)
    # Seen at noon as well as at night: most of it follows the eye.
    even = node(m, unreal.MaterialExpressionEyeAdaptationInverse, -200, 100)
    pins = [str(n) for n in MEL.get_material_expression_input_names(even)]
    assert MEL.connect_material_expressions(glow, '', even, pins[0])
    assert MEL.connect_material_expressions(node(m, unreal.MaterialExpressionConstant, -400, 420, r=0.8), '', even, pins[1])
    MEL.connect_material_property(even, '', P.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    assert EAL.save_loaded_asset(m, only_if_is_dirty=False)


thread()
campfire()
WOOD = len(K.PAINTS)
K.PAINTS += [wood('M_GearWood', (0.06, 1.6, 1.6), (0.36, 0.20, 0.09), (0.15, 0.075, 0.03), 0.52),
             wood('M_GearBark', (0.9, 0.9, 0.9), (0.10, 0.07, 0.05), (0.018, 0.014, 0.012), 0.9),
             wood('M_GearStone', (0.22, 0.22, 0.22), (0.24, 0.23, 0.21), (0.10, 0.10, 0.10), 0.85),
             wood('M_GearFeather', (2.0, 0.4, 0.4), (0.75, 0.72, 0.66), (0.45, 0.40, 0.34), 0.8),
             wood('M_GearCork', (1.2, 1.2, 1.2), (0.62, 0.42, 0.25), (0.40, 0.25, 0.14), 0.75)]
BARK, STONE, FEATHER, CORK = WOOD + 1, WOOD + 2, WOOD + 3, WOOD + 4


def rod_of(b, material, points, radii, sides=14):
    for (p, r), (q, s) in zip(zip(points, radii), zip(points[1:], radii[1:])):
        b.tube(material, p, q, r, end=s, sides=sides)
        b.ball(material, q, s)


def bar(b, material, stations):
    """A handle along X: (x, z, half depth, half width), rounder than a box."""
    rings = []
    for x, z, deep, wide in stations:
        ring = []
        for i in range(20):
            c, s = math.cos(2 * math.pi * i / 20), math.sin(2 * math.pi * i / 20)
            ring.append((x, wide * math.copysign(abs(c) ** 0.8, c), z + deep * math.copysign(abs(s) ** 0.8, s)))
        rings.append(ring)
    b.loft(material, rings)


# The axe: a curved hickory handle 78 cm long, a forged head at its end, the bit towards +Z.
b = Builder()
bar(b, WOOD, [(-1, -1.6, 2.3, 1.7), (3, -1.2, 2.2, 1.7), (7, -0.3, 1.7, 1.4), (20, 0.5, 1.65, 1.35), (40, 0.4, 1.75, 1.35), (62, -0.1, 1.9, 1.35), (79, -0.1, 2.0, 1.2)])
head = []
for z, half_x, half_y, mid in ((-6.2, 2.7, 1.55, 75.5), (-5.4, 2.9, 1.7, 75.5), (0, 2.9, 1.95, 75.5), (3.2, 2.7, 1.6, 75.4), (7.0, 3.3, 0.95, 75.0), (11.0, 4.8, 0.42, 74.3), (13.4, 5.9, 0.06, 73.8)):
    head.append([(mid + sx * half_x, sy * half_y, z - (0.9 if abs(sx) == 1 and z > 12 else 0)) for sx, sy in ((-1, -1), (-0.4, -1), (0.4, -1), (1, -1), (1, 1), (0.4, 1), (-0.4, 1), (-1, 1))])
b.loft(METAL, head)
b.box(DARK, (79.3, 0, 0), (0.6, 0.7, 3.2), bevel=0.1)
b.save('SM_GearAxe')

# The bow: a leather grip at the origin, limbs that sweep back to the tips.
b = Builder()
bar(b, SEAT, [(-7, 0, 1.9, 1.35), (0, 0.2, 2.1, 1.5), (7, 0, 1.9, 1.35)])
for s in (-1, 1):
    limb = []
    for i in range(13):
        t = i / 12.0
        x = s * (6 + 57 * math.sin(t * 1.35) / math.sin(1.35))
        limb.append((x, -17.0 * t ** 2.0 + (1.6 * math.sin(math.pi * t)), 1.35 - 0.75 * t, 1.75 - 1.05 * t))
    bar(b, WOOD, limb if s > 0 else limb[::-1])
    b.ball(DARK, (s * 63, 0, -17.0), 0.75)
b.save('SM_GearBow')

# The arrow: from the string (origin) to its point.
b = Builder()
b.tube(WOOD, (0, 0, 0), (71, 0, 0), 0.36, sides=10)
b.tube(DARK, (-1, 0, 0), (0.6, 0, 0), 0.42, sides=10)
b.tube(METAL, (70, 0, 0), (75, 0, 0), 0.55, end=0.03, sides=8)
for i in range(3):
    a = math.radians(90 + 120 * i)
    n = (math.cos(a), math.sin(a))
    rings = []
    for x, h in ((3, 0.2), (5, 1.25), (10, 1.1), (15, 0.12)):
        y0, z0, y1, z1 = n[0] * 0.3, n[1] * 0.3, n[0] * (0.36 + h), n[1] * (0.36 + h)
        o = (-n[1] * 0.05, n[0] * 0.05)
        rings.append([(x, y0 - o[0], z0 - o[1]), (x, y1 - o[0], z1 - o[1]), (x, y1 + o[0], z1 + o[1]), (x, y0 + o[0], z0 + o[1])])
    b.loft(FEATHER, rings)
b.save('SM_GearArrow')

# The rod: cork under the hand, the reel ahead of it, the tip at 214 cm.
b = Builder()
bar(b, CORK, [(-24, 0, 1.3, 1.3), (-22, 0, 1.55, 1.55), (-6, 0, 1.35, 1.35), (4, 0, 1.45, 1.45), (9, 0, 1.2, 1.2)])
b.tube(DARK, (8, 0, 0), (20, 0, 0), 0.95, sides=14)
rod_of(b, DARK, [(20, 0, 0), (80, 0, 0), (150, 0, 0), (214, 0, 0)], [0.62, 0.45, 0.28, 0.12])
b.tube(METAL, (13, 0, 0.8), (13, 0, 4.2), 0.45, sides=10)
b.tube(DARK, (13, -2.1, 7), (13, 2.1, 7), 3.1, sides=28)
b.tube(METAL, (13, -2.5, 7), (13, -2.1, 7), 3.3, sides=28)
b.tube(METAL, (13, 2.1, 7), (13, 2.5, 7), 3.3, sides=28)
b.tube(METAL, (13, -3.4, 7), (13, -2.4, 7), 0.4, sides=10)
b.tube(METAL, (13, -3.3, 7), (17.2, -3.3, 7), 0.3, sides=8)
b.tube(WHITE, (17.2, -5.6, 7), (17.2, -3.2, 7), 0.6, sides=12)
for x, r in ((45, 1.1), (85, 0.8), (120, 0.6), (150, 0.45), (180, 0.35), (212, 0.28)):
    b.ring(METAL, (x, 0, r + 0.45), r, 0.09, pitch=90.0)
b.save('SM_GearRod')

b = Builder()
b.ball(WHITE, (0, 0, 0.6), 1.9, scale=(1, 1, 1.15))
b.ball(RED, (0, 0, 1.5), 1.75, scale=(1, 1, 1.05))
b.tube(DARK, (0, 0, -4), (0, 0, 0), 0.18, sides=8)
b.tube(ORANGE, (0, 0, 3), (0, 0, 8), 0.2, sides=8)
b.save('SM_GearFloat')

# The torch, held by its middle.
b = Builder()
b.tube(DARK, (-7, 0, 0), (6, 0, 0), 1.45, sides=24)
b.tube(DARK, (6, 0, 0), (9, 0, 0), 1.45, end=2.3, sides=24)
b.tube(DARK, (9, 0, 0), (12, 0, 0), 2.3, sides=24)
b.tube(METAL, (-7.8, 0, 0), (-7, 0, 0), 1.2, sides=24)
b.ring(METAL, (12, 0, 0), 2.1, 0.22, pitch=90.0)
b.tube(K.LAMP, (11.7, 0, 0), (12.05, 0, 0), 1.95, sides=24)
for x in (-5, -3, -1, 1, 3):
    b.ring(DARK, (x, 0, 0), 1.45, 0.14, pitch=90.0)
b.tube(ORANGE, (4.4, 0, 1.3), (4.4, 0, 1.75), 0.55, sides=12)
b.save('SM_GearTorch')

# The hearth: a ring of stones, logs leant against each other.
random.seed(12)
b = Builder()
for i in range(13):
    a, r = 2 * math.pi * i / 13 + random.uniform(-0.08, 0.08), random.uniform(41, 46)
    s = random.uniform(6.5, 9.5)
    b.ball(STONE, (r * math.cos(a), r * math.sin(a), s * 0.42), s, scale=(random.uniform(0.85, 1.25), random.uniform(0.8, 1.15), random.uniform(0.6, 0.85)))
for i in range(7):
    a = 2 * math.pi * i / 7 + random.uniform(-0.15, 0.15)
    foot, tilt = random.uniform(25, 31), random.uniform(2, 7)
    r = random.uniform(3.0, 4.6)
    top = (tilt * math.cos(a + 2.6), tilt * math.sin(a + 2.6), random.uniform(30, 38))
    b.tube(BARK, (foot * math.cos(a), foot * math.sin(a), 1.5), top, r, end=r * 0.82, sides=12)
for i in range(4):
    a = random.uniform(0, 3.1)
    c, s = 26 * math.cos(a), 26 * math.sin(a)
    b.tube(BARK, (-c + random.uniform(-6, 6), -s, 3), (c, s + random.uniform(-6, 6), 4), 3.0, sides=12)
b.save('SM_GearCampfire')
unreal.log('GEAR done')
