"""Imports the Mixamo swim clips (downloaded by hand, never in the repository as FBX) and retargets them on the
UEFN mannequin. Sources and licence: docs/ASSETS.md. Existing assets are kept: delete one to rebuild it."""
import os
import unreal

SOURCE = os.environ.get('MIXAMO_DIR', 'H:/ue5.8/AnimSources/Mixamo')
FOLDER = '/Game/ProceduralPlanet/ThirdParty/Mixamo'
CLIPS = {'AS_Mixamo_Swimming': 'Swimming', 'AS_Mixamo_SwimmingToEdge': 'Swimming To Edge',
         'AS_Mixamo_TreadingWater': 'Treading Water', 'AS_Mixamo_Paddling': 'Paddling'}
# The generated clip each one replaces: the body takes its place in the capsule and against the sea line.
REPLACES = {'AS_Mixamo_Swimming': 'AS_Swim', 'AS_Mixamo_TreadingWater': 'AS_SwimIdle'}
GENERATED = '/Game/ProceduralPlanet/Explorer'
UEFN_RIG = '/Game/Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin'
EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def fbx_task(filename, name, options):
    if not os.path.isfile(filename):
        raise RuntimeError('missing source file: ' + filename)
    task = unreal.AssetImportTask()
    for key, value in (('filename', filename), ('destination_path', FOLDER), ('destination_name', name),
                       ('options', options), ('automated', True), ('replace_existing', False), ('save', True)):
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    if not EAL.does_asset_exist(FOLDER + '/' + name):
        raise RuntimeError('import failed: ' + name)


def options(kind, skeleton=None):
    ui = unreal.FbxImportUI()
    ui.set_editor_property('automated_import_should_detect_type', False)
    ui.set_editor_property('mesh_type_to_import', kind)
    mesh = kind == unreal.FBXImportType.FBXIT_SKELETAL_MESH
    for key, value in (('import_mesh', mesh), ('import_as_skeletal', True), ('import_animations', not mesh),
                       ('import_materials', mesh), ('import_textures', False), ('create_physics_asset', False)):
        ui.set_editor_property(key, value)
    if skeleton:
        ui.set_editor_property('skeleton', skeleton)
    return ui


def import_all():
    # The legacy FBX importer honours FbxImportUI; Interchange would ignore it.
    unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX false')
    try:
        if not EAL.does_asset_exist(FOLDER + '/SK_Mixamo_YBot'):
            fbx_task(SOURCE + '/Y Bot.fbx', 'SK_Mixamo_YBot', options(unreal.FBXImportType.FBXIT_SKELETAL_MESH))
        skeleton = unreal.load_asset(FOLDER + '/SK_Mixamo_YBot').get_editor_property('skeleton')
        for name, source in CLIPS.items():
            if not EAL.does_asset_exist(FOLDER + '/' + name):
                fbx_task('%s/%s.fbx' % (SOURCE, source), name,
                         options(unreal.FBXImportType.FBXIT_ANIMATION, skeleton))
    finally:
        unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX true')


def retargeter():
    """IK rig of Y Bot and the retargeter from it to the UEFN mannequin's own rig."""
    source_mesh = unreal.load_asset(FOLDER + '/SK_Mixamo_YBot')
    path = FOLDER + '/IK_Mixamo_YBot'
    if not EAL.does_asset_exist(path):
        rig = TOOLS.create_asset('IK_Mixamo_YBot', FOLDER, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
        controller = unreal.IKRigController.get_controller(rig)
        controller.set_skeletal_mesh(source_mesh)
        if not controller.apply_auto_generated_retarget_definition():
            raise RuntimeError('the Y Bot skeleton was not recognised')
        EAL.save_loaded_asset(rig)
    path = FOLDER + '/RTG_Mixamo_to_UEFN'
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    asset = TOOLS.create_asset('RTG_Mixamo_to_UEFN', FOLDER, unreal.IKRetargeter, unreal.IKRetargetFactory())
    controller = unreal.IKRetargeterController.get_controller(asset)
    source, target = unreal.RetargetSourceOrTarget.SOURCE, unreal.RetargetSourceOrTarget.TARGET
    controller.set_ik_rig(source, unreal.load_asset(FOLDER + '/IK_Mixamo_YBot'))
    controller.set_ik_rig(target, unreal.load_asset(UEFN_RIG))
    controller.add_default_ops()
    controller.assign_ik_rig_to_all_ops(source, unreal.load_asset(FOLDER + '/IK_Mixamo_YBot'))
    controller.assign_ik_rig_to_all_ops(target, unreal.load_asset(UEFN_RIG))
    controller.auto_map_chains(unreal.AutoMapChainType.EXACT, True)
    controller.auto_align_all_bones(target)     # Y Bot rests in a T pose, the mannequin in an A pose
    EAL.save_loaded_asset(asset)
    return asset


def retarget():
    rtg = retargeter()
    controller = unreal.IKRetargeterController.get_controller(rtg)
    mapped = {str(c): str(controller.get_source_chain(c)) for c in ('Spine', 'LeftArm', 'RightArm', 'LeftLeg', 'RightLeg')}
    print('chains', mapped)
    wanted = [n for n in CLIPS if not EAL.does_asset_exist('%s/UEFN/%s_UEFN' % (FOLDER, n))]
    if wanted:
        registry = unreal.AssetRegistryHelpers.get_asset_registry()
        assets = [registry.get_asset_by_object_path('%s/%s.%s' % (FOLDER, n, n)) for n in wanted]
        rig = unreal.IKRigController.get_controller(unreal.load_asset(UEFN_RIG))
        unreal.IKRetargetBatchOperation.duplicate_and_retarget(
            assets, unreal.load_asset(FOLDER + '/SK_Mixamo_YBot'), rig.get_skeletal_mesh(), rtg,
            suffix='_UEFN', target_path=FOLDER + '/UEFN', include_referenced_assets=False)
    for name in wanted:
        finish(name)


def poses(sequence):
    frames = unreal.AnimationLibrary.get_num_frames(sequence)
    length = sequence.get_play_length()
    return [unreal.AnimPoseExtensions.get_anim_pose_at_time(sequence, length * i / frames,
                                                            unreal.AnimPoseEvaluationOptions())
            for i in range(frames + 1)]


def bone(pose, name, space=None):
    return unreal.AnimPoseExtensions.get_bone_pose(pose, name, space or unreal.AnimPoseSpaces.WORLD)


def mean(samples, name):
    total = unreal.Vector(0, 0, 0)
    for pose in samples:
        total = total + bone(pose, name).translation
    return total / len(samples)


def finish(name):
    """Two things the retargeter leaves undone on a clip whose feet are off the ground: the IK foot bones stay in
    the reference pose, which would let the leg IK pull the legs back under the body; and the body floats at the
    height the source was authored at."""
    sequence = unreal.load_asset('%s/UEFN/%s_UEFN' % (FOLDER, name))
    samples = poses(sequence)
    offset = unreal.Vector(0, 0, 0)
    if name in REPLACES:
        reference = poses(unreal.load_asset('%s/%s' % (GENERATED, REPLACES[name])))
        hips = mean(reference, 'pelvis') - mean(samples, 'pelvis')
        offset = unreal.Vector(hips.x, hips.y, mean(reference, 'spine_05').z - mean(samples, 'spine_05').z)
    tracks = {b: ([], []) for b in ('pelvis', 'ik_foot_l', 'ik_foot_r')}
    for pose in samples:
        local = bone(pose, 'pelvis', unreal.AnimPoseSpaces.LOCAL)     # the root is identity
        tracks['pelvis'][0].append(local.translation + offset)
        tracks['pelvis'][1].append(local.rotation)
        parent = bone(pose, 'ik_foot_root')
        for side in ('l', 'r'):
            foot = bone(pose, 'foot_' + side)
            foot.translation = foot.translation + offset
            relative = unreal.MathLibrary.make_relative_transform(foot, parent)
            tracks['ik_foot_' + side][0].append(relative.translation)
            tracks['ik_foot_' + side][1].append(relative.rotation)
    controller = sequence.get_editor_property('controller')
    controller.open_bracket(unreal.Text('finish'), False)
    for b, (positions, rotations) in tracks.items():
        controller.add_bone_curve(b, False)
        controller.set_bone_track_keys(b, positions, rotations, [unreal.Vector(1, 1, 1)] * len(samples), False)
    controller.close_bracket(False)
    EAL.save_loaded_asset(sequence)
    check = poses(sequence)
    gap = max((bone(p, 'foot_' + s).translation - bone(p, 'ik_foot_' + s).translation).length()
              for p in check for s in 'lr')
    print(name, 'moved by %.1f %.1f %.1f, IK foot gap %.2f cm' % (offset.x, offset.y, offset.z, gap))
    if gap > 1.0:
        raise RuntimeError(name + ': the IK feet do not follow')


import_all()
retarget()
EAL.save_directory(FOLDER)
for path in EAL.list_assets(FOLDER):
    asset = unreal.load_asset(path)
    detail = '%.2f s' % asset.get_play_length() if isinstance(asset, unreal.AnimSequence) else ''
    print(path, type(asset).__name__, detail)
