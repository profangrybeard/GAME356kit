"""Bring Epic's Manny crouch animations (UE 5.8 MoverExamples engine plugin) onto the kit skeleton
and rebind ABP_Manny_Combat's crouch states to them.

Run headless with the plugin mounted:
  UnrealEditor-Cmd <uproject> -run=pythonscript -script=fix_crouch.py
      -EnablePlugins=PythonScriptPlugin,MoverExamples -unattended -nullrhi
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
    new_anims[name] = anim
    L("imported %s len=%.2f" % (name, anim.get_play_length()))

# 2. Crouch strafe blend space on the kit skeleton, same layout as Epic's BS_MM_CrouchStrafe,
#    speed axis stretched to the kit's CrouchSpeed default (250).
src_bs = unreal.load_asset(SRC + "/BS_MM_CrouchStrafe")
bs_path = DST + "/BS_Crouch_Strafe"
bs = unreal.load_asset(bs_path)
if not bs:
    f = unreal.BlendSpaceFactoryNew()
    f.set_editor_property("target_skeleton", KIT_SKEL)
    bs = tools.create_asset("BS_Crouch_Strafe", DST, unreal.BlendSpace, f)
params = list(src_bs.get_editor_property("blend_parameters"))
speed_scale = 250.0 / params[1].get_editor_property("max")
params[1].set_editor_property("max", 250.0)
bs.set_editor_property("blend_parameters", params)
samples = []
for s in src_bs.get_editor_property("sample_data"):
    a = s.get_editor_property("animation")
    ns = unreal.BlendSample()
    ns.set_editor_property("animation", new_anims[a.get_name()])
    v = s.get_editor_property("sample_value")
    ns.set_editor_property("sample_value", unreal.Vector(v.x, v.y * speed_scale, 0.0))
    ns.set_editor_property("rate_scale", s.get_editor_property("rate_scale"))
    samples.append(ns)
bs.set_editor_property("sample_data", samples)
unreal.EditorAssetLibrary.save_loaded_asset(bs, only_if_is_dirty=False)
L("blendspace samples=%d" % len(bs.get_editor_property("sample_data")))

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
        L("bound BS_Crouch -> BS_Crouch_Strafe")
L("nodes bound: %d (expect 5)" % bound)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
unreal.EditorAssetLibrary.save_loaded_asset(abp, only_if_is_dirty=False)
L("CROUCH DONE")
