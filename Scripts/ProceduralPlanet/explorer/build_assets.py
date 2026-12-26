"""Generates the swim/climb animations, and the slide copy in /Game/ProceduralPlanet/Explorer."""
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
animation('AS_Climb', climb, 1.4, free_feet=True)
animation('AS_Sit', sit, 2.0, free_feet=True)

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
    unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.load_class(None, '/Script/UnrealMCPTest.PlanetSwimPose'))
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    EAL.save_loaded_asset(blueprint)
    print('ABP_PlanetSwimPose ready')


swim_pose_blueprint()
