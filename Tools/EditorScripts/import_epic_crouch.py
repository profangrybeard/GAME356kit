"""Bring Epic's Manny crouch animations (UE 5.8 MoverExamples engine plugin) onto the kit skeleton
and rebind ABP_Manny_Combat's crouch states to them.

Run headless with the plugin mounted:
  UnrealEditor-Cmd <uproject> -run=pythonscript -script=fix_crouch.py
      -EnablePlugins=PythonScriptPlugin,MoverExamples -unattended -nullrhi
Needs the GAME356CoreEditor helper unreal.GAME356EditorTools.rebuild_blend_space (plugin 1.8.0+).
Idempotent: re-imports overwrite, node rebinding is by state name.
"""
import os, tempfile, unreal

L = lambda m: unreal.log("G356 " + m)
SRC = "/MoverExamples/Characters/Mannequins/Animations/Manny"
DST = "/Game/_Kit/Characters/Mannequins/Anims/Unarmed/Crouch"
KIT_SKEL = unreal.load_asset("/Game/_Kit/Characters/Mannequins/Meshes/SK_Mannequin")
ABP_PATH = "/Game/_Kit/Variant_Combat/Anims/ABP_Manny_Combat"
ANIMS = ["MM_Unarmed_Crouch_Idle", "MM_Unarmed_Crouch_Walk_Fwd", "MM_Unarmed_Crouch_Walk_Bwd",
         "MM_Unarmed_Crouch_Walk_Left", "MM_Unarmed_Crouch_Walk_Right"]
assert KIT_SKEL, "kit skeleton missing"

tmp = os.path.join(tempfile.gettempdir(), "g356_crouch_fbx")
os.makedirs(tmp, exist_ok=True)
tools = unreal.AssetToolsHelpers.get_asset_tools()

# 1. Export each Epic anim to FBX, re-import onto the kit skeleton.
new_anims = {}
for name in ANIMS:
    src = unreal.load_asset("%s/%s" % (SRC, name))
    assert src, "missing source anim " + name
    fbx = os.path.join(tmp, name + ".fbx")
    task = unreal.AssetExportTask()
    task.object = src
    task.filename = fbx
    task.automated = True
    task.replace_identical = True
    task.prompt = False
    task.exporter = unreal.AnimSequenceExporterFBX()
    opts = unreal.FbxExportOption()
    opts.collision = False
    opts.level_of_detail = False
    task.options = opts
    if not unreal.Exporter.run_asset_export_task(task):
        raise RuntimeError("FBX export failed: " + name)

    ui = unreal.FbxImportUI()
    ui.import_mesh = False
    ui.import_animations = True
    ui.import_materials = False
    ui.import_textures = False
    ui.import_as_skeletal = True
    ui.skeleton = KIT_SKEL
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
    ui.set_editor_property("original_import_type", unreal.FBXImportType.FBXIT_ANIMATION)
    ad = ui.anim_sequence_import_data
    ad.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    ad.set_editor_property("import_bone_tracks", True)
    imp = unreal.AssetImportTask()
    imp.filename = fbx
    imp.destination_path = DST
    imp.destination_name = name
    imp.replace_existing = True
    imp.automated = True
    imp.save = True
    imp.options = ui
    tools.import_asset_tasks([imp])
    anim = unreal.load_asset("%s/%s" % (DST, name))
    assert anim and anim.get_editor_property("skeleton") == KIT_SKEL, "import failed or wrong skeleton: " + name
    # FBX import drops all three root motion settings, so copy them from Epic's source anim.
    # Epic's walk anims carry forward travel on the root bone. The kit ABP uses "Root Motion from
    # Montages Only", which does NOT extract root motion from sequence/blend space players
    # (UAnimInstance::ShouldExtractRootMotion), so the only thing holding the root at the capsule is
    # Force Root Lock. The kit's own MF_Unarmed_Walk_* anims are set up the same way. Without it, the
    # mesh walks out of the capsule and snaps back every loop.
    AL = unreal.AnimationLibrary
    AL.set_root_motion_enabled(anim, AL.is_root_motion_enabled(src))
    AL.set_root_motion_lock_type(anim, AL.get_root_motion_lock_type(src))
    AL.set_is_root_motion_lock_forced(anim, AL.is_root_motion_lock_forced(src))
    unreal.EditorAssetLibrary.save_loaded_asset(anim, only_if_is_dirty=False)
    new_anims[name] = anim
    L("imported %s len=%.2f root_motion=%s force_root_lock=%s" % (
        name, anim.get_play_length(), AL.is_root_motion_enabled(anim), AL.is_root_motion_lock_forced(anim)))

# 2. BS_Crouch on the kit skeleton.
#    ABP_Manny_Combat's BS_Crouch state feeds Ground Speed into BOTH blend space inputs, so the
#    input always travels the diagonal X == Y. Both axes are Ground Speed 0..250 (kit CrouchSpeed
#    default). Idle sits on the X=0.. corner pair, walk-forward on the Y=250 pair, so anywhere on the
#    diagonal is a clean idle -> walk blend. (Corners are needed: 2D triangulation wants 3+ points
#    that aren't in a line.)
SPEED = 250.0
bs_path = DST + "/BS_Crouch"
bs = unreal.load_asset(bs_path)
if not bs:
    f = unreal.BlendSpaceFactoryNew()
    f.set_editor_property("target_skeleton", KIT_SKEL)
    bs = tools.create_asset("BS_Crouch", DST, unreal.BlendSpace, f)
params = list(bs.get_editor_property("blend_parameters"))
for i in (0, 1):
    params[i].set_editor_property("display_name", "Ground Speed")
    params[i].set_editor_property("min", 0.0)
    params[i].set_editor_property("max", SPEED)
bs.set_editor_property("blend_parameters", params)
# Play the walk at the rate that makes its steps match CrouchSpeed: the anim's own root travel per
# second vs 250 (about 294 cm/s -> 0.85x), so the feet don't slide.
walk = new_anims["MM_Unarmed_Crouch_Walk_Fwd"]
n = unreal.AnimationLibrary.get_num_frames(walk)
first, last = unreal.AnimationLibrary.get_bone_poses_for_frame(walk, ["root"], 0, False)[0], \
              unreal.AnimationLibrary.get_bone_poses_for_frame(walk, ["root"], n - 1, False)[0]
anim_speed = (last.translation - first.translation).length() / max(walk.get_play_length(), 0.01)
walk_rate = SPEED / anim_speed if anim_speed > 1.0 else 1.0
L("crouch walk native speed %.0f cm/s -> rate %.2f" % (anim_speed, walk_rate))
samples = []
for anim_name, x, y, rate in (("MM_Unarmed_Crouch_Idle", 0.0, 0.0, 1.0), ("MM_Unarmed_Crouch_Idle", SPEED, 0.0, 1.0),
                              ("MM_Unarmed_Crouch_Walk_Fwd", 0.0, SPEED, walk_rate), ("MM_Unarmed_Crouch_Walk_Fwd", SPEED, SPEED, walk_rate)):
    ns = unreal.BlendSample()
    ns.set_editor_property("animation", new_anims[anim_name])
    ns.set_editor_property("sample_value", unreal.Vector(x, y, 0.0))
    ns.set_editor_property("rate_scale", rate)
    samples.append(ns)
bs.set_editor_property("sample_data", samples)
# Python edits don't rebuild the blend triangles; without them the blend space outputs nothing (T-pose).
if not unreal.GAME356EditorTools.rebuild_blend_space(bs):
    raise RuntimeError("BS_Crouch has no blend data after rebuild")
unreal.EditorAssetLibrary.save_loaded_asset(bs, only_if_is_dirty=False)
L("BS_Crouch samples=%d" % len(bs.get_editor_property("sample_data")))

# 3. Rebind ABP crouch states (match by state name; only the real graph, not compiled copies).
abp = unreal.load_asset(ABP_PATH)
want_seq = {"MOB1_Crouch_Idle_V2_IPC": "MM_Unarmed_Crouch_Idle", "MOB1_Crouch_Idle_V2": "MM_Unarmed_Crouch_Idle",
            "MOB1_CrouchWalk_F_IPC": "MM_Unarmed_Crouch_Walk_Fwd", "MOB1_CrouchWalk_F": "MM_Unarmed_Crouch_Walk_Fwd"}
bound = 0
for node in unreal.ObjectIterator(unreal.AnimGraphNode_SequencePlayer):
    p = node.get_path_name()
    if "ABP_Manny_Combat.ABP_Manny_Combat:AnimGraph." not in p:
        continue
    state = p.split(".")[-2]
    if state in want_seq:
        n = node.get_editor_property("node")
        n.set_editor_property("sequence", new_anims[want_seq[state]])
        n.set_editor_property("loop_animation", True)
        node.set_editor_property("node", n)
        bound += 1
        L("bound %s -> %s" % (state, want_seq[state]))
for node in unreal.ObjectIterator(unreal.AnimGraphNode_BlendSpacePlayer):
    p = node.get_path_name()
    if "ABP_Manny_Combat.ABP_Manny_Combat:AnimGraph." in p and p.split(".")[-2] == "BS_Crouch":
        n = node.get_editor_property("node")
        n.set_editor_property("blend_space", bs)
        node.set_editor_property("node", n)
        bound += 1
        L("bound BS_Crouch state -> BS_Crouch")
L("nodes bound: %d (expect 5; only the BS_Crouch state is reachable, the MOB1_* states are orphaned)" % bound)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
unreal.EditorAssetLibrary.save_loaded_asset(abp, only_if_is_dirty=False)

# 4. Remove the earlier strafe blend space (first 1.8.0 attempt) once nothing references it.
old = DST + "/BS_Crouch_Strafe"
if unreal.EditorAssetLibrary.does_asset_exist(old):
    refs = unreal.EditorAssetLibrary.find_package_referencers_for_asset(old, load_assets_to_confirm=True)
    if refs:
        L("NOT deleting %s, still referenced by %s" % (old, list(refs)))
    else:
        L("deleted %s: %s" % (old, unreal.EditorAssetLibrary.delete_asset(old)))
L("CROUCH DONE")
