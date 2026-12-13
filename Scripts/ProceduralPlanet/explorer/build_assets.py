"""Generates the swim/climb animations, the slide copy and the craft meshes in /Game/ProceduralPlanet/Explorer."""
import math
import unreal

FOLDER = '/Game/ProceduralPlanet/Explorer'
EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
SKELETON = '/Game/Characters/UEFN_Mannequin/Meshes/SK_UEFN_Mannequin'
SLIDE = '/Game/Characters/UEFN_Mannequin/Animations/Slide/M_Relaxed_Slide_FootOut_Loop'


# ------------------------------------------------------------------ quaternions (x, y, z, w), UE order
def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)


def qinv(q):
    return (-q[0], -q[1], -q[2], q[3])


def qrot(q, v):
    return qmul(qmul(q, (v[0], v[1], v[2], 0.0)), qinv(q))[:3]


def norm(v):
    length = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / length for c in v)


def between(a, b):
    a, b = norm(a), norm(b)
    d = sum(x * y for x, y in zip(a, b))
    if d < -0.9999:
        return (1.0, 0.0, 0.0, 0.0)
    c = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
    q = (c[0], c[1], c[2], 1.0 + d)
    length = math.sqrt(sum(x * x for x in q))
    return tuple(x / length for x in q)


def about_x(degrees):
    half = math.radians(degrees) / 2.0
    return (math.sin(half), 0.0, 0.0, math.cos(half))


# ------------------------------------------------------------------ reference skeleton
pose = unreal.AnimPoseExtensions.get_reference_pose(unreal.load_asset(SKELETON))
NAMES = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(pose)]


def transform(name, space):
    return unreal.AnimPoseExtensions.get_bone_pose(pose, name, space)


LOCAL = {}
GLOBAL_POS = {}
for n in NAMES:
    t = transform(n, unreal.AnimPoseSpaces.LOCAL)
    r, p = t.rotation, t.translation
    LOCAL[n] = ((r.x, r.y, r.z, r.w), (p.x, p.y, p.z))
    g = transform(n, unreal.AnimPoseSpaces.WORLD).translation
    GLOBAL_POS[n] = (g.x, g.y, g.z)

CHAIN = ['root', 'pelvis', 'spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05', 'neck_01', 'neck_02', 'head']
PARENT = {}
for i in range(1, len(CHAIN)):
    PARENT[CHAIN[i]] = CHAIN[i - 1]
AIM_CHILD = {}
for side in ('l', 'r'):
    for chain in (['spine_05', 'clavicle_' + side, 'upperarm_' + side, 'lowerarm_' + side, 'hand_' + side],
                  ['pelvis', 'thigh_' + side, 'calf_' + side, 'foot_' + side]):
        for i in range(1, len(chain)):
            PARENT[chain[i]] = chain[i - 1]
    AIM_CHILD['upperarm_' + side] = 'lowerarm_' + side
    AIM_CHILD['lowerarm_' + side] = 'hand_' + side
    AIM_CHILD['thigh_' + side] = 'calf_' + side
    AIM_CHILD['calf_' + side] = 'foot_' + side
ORDER = [n for n in NAMES if n in PARENT or n == 'root']
# +1 when the left side of the mesh is +X.
LEFT = 1.0 if GLOBAL_POS['hand_l'][0] > 0 else -1.0
ANIMATED = ['pelvis', 'spine_03', 'head'] + sorted(AIM_CHILD)


def solve(targets, rotations):
    """targets: bone -> component space direction toward its child. rotations: extra component space turn."""
    globals_, locals_ = {}, {}
    for name in ORDER:
        parent = globals_.get(PARENT.get(name), (0.0, 0.0, 0.0, 1.0))
        q = qmul(parent, LOCAL[name][0])
        if name in rotations:
            q = qmul(rotations[name], q)
        if name in targets:
            current = qrot(q, LOCAL[AIM_CHILD[name]][1])
            q = qmul(between(current, targets[name]), q)
        globals_[name] = q
        locals_[name] = qmul(qinv(parent), q)
    return locals_


# ------------------------------------------------------------------ the three movements
def crawl(phase):
    targets = {}
    for side, sign, offset in (('l', LEFT, 0.0), ('r', -LEFT, math.pi)):
        a = phase + offset
        targets['upperarm_' + side] = (0.35 * sign, math.cos(a), -math.sin(a) * 0.85)
        targets['lowerarm_' + side] = (0.05 * sign, math.cos(a + 0.6), -math.sin(a + 0.6))
        kick = math.sin(3 * phase + offset)
        targets['thigh_' + side] = (0.07 * sign, -1.0, 0.22 * kick)
        targets['calf_' + side] = (0.05 * sign, -1.0, 0.22 * kick + 0.2 * math.cos(3 * phase + offset))
    roll = 0.0
    return targets, {'pelvis': about_x(-78), 'head': about_x(55)}, (0.0, 0.0, roll + 3.0 * math.sin(2 * phase))


def tread(phase):
    """Holding the head out: forearms sculling in front at the surface, legs turning one after the other."""
    targets = {}
    for side, sign, offset in (('l', LEFT, 0.0), ('r', -LEFT, math.pi)):
        sweep = math.sin(2 * phase)   # both hands go out and back together, twice a cycle
        targets['upperarm_' + side] = (sign * (0.8 + 0.12 * sweep), 0.45, -0.3)
        targets['lowerarm_' + side] = (sign * (0.1 + 0.65 * sweep), 0.9, 0.12 * math.cos(2 * phase))
        a = 2 * phase + offset        # eggbeater: each knee stays wide while its shin draws a circle
        targets['thigh_' + side] = (sign * 0.5, 0.75 + 0.25 * math.sin(a), -0.55 + 0.2 * math.cos(a))
        targets['calf_' + side] = (sign * (0.3 + 0.55 * math.cos(a)), -0.35 + 0.55 * math.sin(a), -0.85)
    return targets, {'pelvis': about_x(-10)}, (0.0, 0.0, 4.0 * math.sin(4 * phase))


def climb(phase):
    targets = {}
    for side, sign, offset in (('l', LEFT, 0.0), ('r', -LEFT, math.pi)):
        reach = math.sin(phase + offset)
        targets['upperarm_' + side] = (0.5 * sign, 0.6, 0.45 + 0.55 * reach)
        targets['lowerarm_' + side] = (-0.05 * sign, 0.45 - 0.25 * reach, 1.0)
        step = math.sin(phase + offset + math.pi)
        targets['thigh_' + side] = (0.45 * sign, 0.75, -0.55 + 0.5 * step)
        targets['calf_' + side] = (0.1 * sign, -0.1 - 0.2 * step, -1.0)
    return targets, {'pelvis': about_x(-6), 'head': about_x(22)}, (0.0, 0.0, 4.0 * math.sin(2 * phase))


def sit(phase):
    """At the wheel: thighs forward, shins down, hands reaching ahead. The pelvis drops to the seat."""
    targets = {}
    for side, sign in (('l', LEFT), ('r', -LEFT)):
        targets['upperarm_' + side] = (0.22 * sign, 0.6, -0.75)
        targets['lowerarm_' + side] = (-0.18 * sign, 1.0, 0.12)
        targets['thigh_' + side] = (0.14 * sign, 1.0, 0.04)
        targets['calf_' + side] = (0.03 * sign, 0.95, -0.75)
    return targets, {'pelvis': about_x(8), 'head': about_x(-6)}, (0.0, 0.0, -50.0 + 0.4 * math.sin(phase))


def feet(locals_, pelvis):
    """Component space placement of each foot: the chain from the pelvis down, the root being identity."""
    placed = {}
    for side in ('l', 'r'):
        q, position = (0.0, 0.0, 0.0, 1.0), (0.0, 0.0, 0.0)
        for bone in ('root', 'pelvis', 'thigh_' + side, 'calf_' + side, 'foot_' + side):
            offset = pelvis if bone == 'pelvis' else (0.0, 0.0, 0.0) if bone == 'root' else LOCAL[bone][1]
            position = tuple(a + b for a, b in zip(position, qrot(q, offset)))
            q = qmul(q, locals_[bone])
        placed['ik_foot_' + side] = (position, q)
    return placed


def animation(name, motion, seconds, free_feet=False):
    path = FOLDER + '/' + name
    if EAL.does_asset_exist(path):
        sequence = unreal.load_asset(path)
    else:
        factory = unreal.AnimSequenceFactory()
        factory.set_editor_property('target_skeleton', unreal.load_asset(SKELETON))
        sequence = TOOLS.create_asset(name, FOLDER, unreal.AnimSequence, factory)
    frames = int(seconds * 30)
    # Feet off the ground: the IK bones must follow them, or the character's leg IK pulls the legs
    # back down to where the reference pose stands.
    ik = ('ik_foot_l', 'ik_foot_r') if free_feet else ()
    keys = {b: ([], []) for b in ANIMATED + list(ik)}
    for f in range(frames + 1):
        targets, rotations, bob = motion(2 * math.pi * f / frames)
        locals_ = solve(targets, rotations)
        for bone in ANIMATED:
            position = LOCAL[bone][1]
            if bone == 'pelvis':
                # The pelvis is a child of the root, so component offsets apply directly.
                position = tuple(a + b for a, b in zip(position, bob))
            keys[bone][0].append(unreal.Vector(*position))
            keys[bone][1].append(unreal.Quat(*locals_[bone]))
        if ik:
            pelvis = tuple(a + b for a, b in zip(LOCAL['pelvis'][1], bob))
            for bone, (position, q) in feet(locals_, pelvis).items():
                keys[bone][0].append(unreal.Vector(*position))
                keys[bone][1].append(unreal.Quat(*q))
    controller = sequence.get_editor_property('controller')
    controller.open_bracket(unreal.Text('generate'), False)
    controller.set_frame_rate(unreal.FrameRate(30, 1), False)
    controller.set_number_of_frames(unreal.FrameNumber(frames), False)
    controller.remove_all_bone_tracks(False)   # regenerating: old keys would survive
    for bone in keys:
        controller.add_bone_curve(bone, False)
        controller.set_bone_track_keys(bone, keys[bone][0], keys[bone][1], [unreal.Vector(1, 1, 1)] * (frames + 1), False)
    controller.close_bracket(False)
    EAL.save_loaded_asset(sequence)
    print(name, 'length', sequence.get_play_length())


animation('AS_Swim', crawl, 1.6, free_feet=True)
animation('AS_SwimIdle', tread, 2.4, free_feet=True)
animation('AS_Climb', climb, 1.4)
animation('AS_Sit', sit, 2.0)

slide_path = FOLDER + '/AS_Slide'
if not EAL.does_asset_exist(slide_path):
    EAL.duplicate_asset(SLIDE, slide_path)
slide = unreal.load_asset(slide_path)
slide.set_editor_property('enable_root_motion', False)
slide.set_editor_property('force_root_lock', True)
EAL.save_loaded_asset(slide)
print('AS_Slide ready')


# ------------------------------------------------------------------ swim pose layer (docs/specs/nage.md)
def swim_pose_blueprint():
    """Post process blueprint of the character mesh while the game runs: a copy of the mannequin's own one
    (ours takes its place, so its corrections must stay), reparented on UPlanetSwimPose which turns the bones.
    A linked anim graph calling the original gave the reference pose instead. An existing copy is kept."""
    path = FOLDER + '/ABP_PlanetSwimPose'
    if EAL.does_asset_exist(path):
        return
    blueprint = EAL.duplicate_asset('/Game/Characters/UEFN_Mannequin/Rigs/ABP_UEFN_Mannequin_PostProcess', path)
    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.load_class(None, '/Script/CodexMCPTest.PlanetSwimPose'))
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    EAL.save_loaded_asset(blueprint)
    print('ABP_PlanetSwimPose ready')


swim_pose_blueprint()


# ------------------------------------------------------------------ craft meshes
def paint(name, color, metallic=0.4, roughness=0.35):
    base_path = FOLDER + '/M_Paint'
    lib = unreal.MaterialEditingLibrary
    if not EAL.does_asset_exist(base_path):
        base = TOOLS.create_asset('M_Paint', FOLDER, unreal.Material, unreal.MaterialFactoryNew())
        for i, (param, prop) in enumerate((('Metallic', unreal.MaterialProperty.MP_METALLIC),
                                           ('Roughness', unreal.MaterialProperty.MP_ROUGHNESS))):
            node = lib.create_material_expression(base, unreal.MaterialExpressionScalarParameter, -400, 200 + i * 150)
            node.set_editor_property('parameter_name', param)
            node.set_editor_property('default_value', 0.4)
            lib.connect_material_property(node, '', prop)
        node = lib.create_material_expression(base, unreal.MaterialExpressionVectorParameter, -400, 0)
        node.set_editor_property('parameter_name', 'Color')
        lib.connect_material_property(node, '', unreal.MaterialProperty.MP_BASE_COLOR)
        lib.recompile_material(base)
        EAL.save_loaded_asset(base)
    path = FOLDER + '/' + name
    if EAL.does_asset_exist(path):
        instance = unreal.load_asset(path)
    else:
        instance = TOOLS.create_asset(name, FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(instance, unreal.load_asset(base_path))
    lib.set_material_instance_vector_parameter_value(instance, 'Color', unreal.LinearColor(*color, 1.0))
    lib.set_material_instance_scalar_parameter_value(instance, 'Metallic', metallic)
    lib.set_material_instance_scalar_parameter_value(instance, 'Roughness', roughness)
    EAL.save_loaded_asset(instance)
    return instance


PAINTS = [paint('MI_PaintWhite', (0.75, 0.76, 0.78)), paint('MI_PaintOrange', (0.85, 0.22, 0.02)),
          paint('MI_PaintDark', (0.025, 0.03, 0.035), 0.6, 0.45), paint('MI_Glass', (0.02, 0.08, 0.12), 0.9, 0.08)]
WHITE, ORANGE, DARK, GLASS = range(4)

PRIM = unreal.GeometryScript_Primitives
EDIT = unreal.GeometryScript_MeshEdits
MATS = unreal.GeometryScript_Materials
OPTIONS = unreal.GeometryScriptPrimitiveOptions()


class Builder:
    def __init__(self):
        self.mesh = unreal.DynamicMesh()
        self.boxes = []

    def add(self, material, build):
        part = unreal.DynamicMesh()
        build(part)
        MATS.enable_material_i_ds(part)
        MATS.clear_material_i_ds(part, material)
        EDIT.append_mesh(self.mesh, part, unreal.Transform())

    @staticmethod
    def at(x, y, z, pitch=0.0, yaw=0.0, roll=0.0):
        return unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw), unreal.Vector(1, 1, 1))

    def box(self, material, center, size, **rotation):
        where = self.at(*center, **rotation)
        self.add(material, lambda m: PRIM.append_box(m, OPTIONS, where, size[0], size[1], size[2], 0, 0, 0,
                                                     unreal.GeometryScriptPrimitiveOriginMode.CENTER))

    def capsule(self, material, center, radius, length, **rotation):
        where = self.at(*center, **rotation)
        self.add(material, lambda m: PRIM.append_capsule(m, OPTIONS, where, radius, length, 8, 24, 0,
                                                         unreal.GeometryScriptPrimitiveOriginMode.CENTER))

    def cylinder(self, material, center, radius, height, **rotation):
        where = self.at(*center, **rotation)
        self.add(material, lambda m: PRIM.append_cylinder(m, OPTIONS, where, radius, height, 24, 0, True,
                                                          unreal.GeometryScriptPrimitiveOriginMode.CENTER))

    def prism(self, material, outline, bottom, height):
        points = [unreal.Vector2D(x, y) for x, y in outline]
        where = self.at(0, 0, bottom)
        self.add(material, lambda m: PRIM.append_simple_extrude_polygon(m, OPTIONS, where, points, height))

    def save(self, name, collision):
        path = FOLDER + '/' + name
        unreal.GeometryScript_Normals.compute_split_normals(
            self.mesh, unreal.GeometryScriptSplitNormalsOptions(), unreal.GeometryScriptCalculateNormalsOptions())
        if EAL.does_asset_exist(path):
            EAL.delete_asset(path)
        options = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
        options.set_editor_property('enable_recompute_normals', False)
        unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(self.mesh, path, options)
        asset = unreal.load_asset(path)
        for i, material in enumerate(PAINTS):
            if i < len(asset.get_editor_property('static_materials')):
                asset.set_material(i, material)
            else:
                asset.add_material(material)
        add_boxes(asset, collision)
        EAL.save_loaded_asset(asset)
        print(name, 'extent', asset.get_bounds().box_extent)


def add_boxes(asset, boxes):
    """Simple box collision: [(center, size)]."""
    setup = asset.get_editor_property('body_setup')
    geometry = setup.get_editor_property('agg_geom')
    elements = []
    for center, size in boxes:
        element = unreal.KBoxElem()
        element.set_editor_property('center', unreal.Vector(*center))
        element.set_editor_property('x', size[0])
        element.set_editor_property('y', size[1])
        element.set_editor_property('z', size[2])
        elements.append(element)
    geometry.set_editor_property('box_elems', elements)
    setup.set_editor_property('agg_geom', geometry)
    asset.set_editor_property('body_setup', setup)


# Boat: 5.6 m runabout, pivot on the keel.
boat = Builder()
hull = [(-260, -105), (90, -110), (210, -65), (300, 0), (210, 65), (90, 110), (-260, 105)]
boat.prism(WHITE, hull, 0, 62)
boat.prism(ORANGE, [(x * 1.02, y * 1.05) for x, y in hull], 62, 14)
boat.prism(DARK, [(-235, -82), (80, -86), (150, -45), (150, 45), (80, 86), (-235, 82)], 76, 4)
boat.box(WHITE, (40, 0, 108), (90, 120, 64))
boat.box(GLASS, (88, 0, 162), (8, 130, 52), pitch=25)
boat.box(DARK, (-90, 0, 100), (55, 110, 42))
boat.box(DARK, (-285, 0, 62), (48, 60, 90))
boat.cylinder(DARK, (-290, 0, 8), 9, 50)
boat.save('SM_Boat', [((0, 0, 40), (520, 220, 80))])

# Plane: high wing bush plane, 9 m span, pivot between the wheels.
plane = Builder()
plane.capsule(WHITE, (20, 0, 140), 62, 380, pitch=90)
plane.cylinder(ORANGE, (-310, 0, 150), 24, 200, pitch=90)
plane.box(WHITE, (30, 0, 212), (130, 920, 12))
for y in (-430, 430):
    plane.box(ORANGE, (30, y, 213), (132, 70, 14))
for y in (-120, 120):
    plane.box(DARK, (30, y, 170), (10, 8, 110), roll=-55 if y > 0 else 55)
plane.box(GLASS, (105, 0, 180), (100, 102, 52))
plane.box(WHITE, (-370, 0, 165), (85, 320, 8))
plane.box(ORANGE, (-378, 0, 228), (90, 8, 130), pitch=-18)
plane.cylinder(DARK, (285, 0, 140), 20, 40, pitch=90)
plane.box(DARK, (305, 0, 140), (6, 16, 210), roll=25)
for y in (-105, 105):
    plane.cylinder(DARK, (95, y, 32), 32, 22, roll=90)
    plane.box(DARK, (95, y * 0.72, 70), (12, 10, 90), roll=28 if y > 0 else -28)
plane.cylinder(DARK, (-330, 0, 18), 18, 12, roll=90)
plane.box(DARK, (-325, 0, 80), (8, 8, 120))
plane.save('SM_Plane', [((0, 0, 110), (600, 150, 220)), ((30, 0, 212), (130, 920, 14))])

# Hybrid: the sports car body with a collision box it lacks.
hybrid_path = FOLDER + '/SM_Hybrid'
if not EAL.does_asset_exist(hybrid_path):
    EAL.duplicate_asset('/Game/Vehicles/SportsCar/SM_SportsCar', hybrid_path)
hybrid = unreal.load_asset(hybrid_path)
bounds = hybrid.get_bounds()
o, e = bounds.origin, bounds.box_extent
add_boxes(hybrid, [((o.x, o.y, o.z), (e.x * 1.9, e.y * 1.9, e.z * 1.6))])
EAL.save_loaded_asset(hybrid)
print('SM_Hybrid ready', e)

wake = FOLDER + '/NS_Spray'
if not EAL.does_asset_exist(wake):
    source = '/Niagara/DefaultAssets/Templates/Systems/FountainLightweight'
    EAL.duplicate_asset(source, wake)
EAL.save_asset(wake, only_if_is_dirty=False)
print('spray', EAL.does_asset_exist(wake))
print('done')
