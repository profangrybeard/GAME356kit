"""Replace Medieval Dungeon mesh references in kit BPs with Epic LevelPrototyping meshes.
Idempotent. Run headless:
  UnrealEditor-Cmd <uproject> -run=pythonscript -script=fix_refs.py -EnablePlugins=PythonScriptPlugin -unattended -nullrhi
"""
import unreal

SUB = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
LIB = unreal.SubobjectDataBlueprintFunctionLibrary
CUBE = unreal.load_asset("/Game/_Kit/LevelPrototyping/Meshes/SM_Cube")          # pivot at corner, 0..100
CYL = unreal.load_asset("/Game/_Kit/LevelPrototyping/Meshes/SM_Cylinder")       # pivot at base center, r=50, h=100
assert CUBE and CYL, "Epic prototype meshes missing"

# Door panels sized to the original Medieval Dungeon door bounds (hinge stays at Door origin).
# loc = min corner of the original mesh, scale = size / 100.
DOORS = {
    "/Game/_Kit/Blueprints/Doors/doorMetal":        ((-4.0, -158.0, 5.0), (0.13, 1.54, 2.15)),
    "/Game/_Kit/Blueprints/Doors/doorWooden_left":  ((-5.0, -1.6, 6.0),   (0.32, 1.33, 2.76)),
    "/Game/_Kit/Blueprints/Doors/doorWooden_right": ((-5.0, -131.5, 6.0), (0.32, 1.33, 2.76)),
}

def handles_by_name(bp):
    out = {}
    for h in SUB.k2_gather_subobject_data_for_blueprint(bp):
        d = LIB.get_data(h)
        o = LIB.get_object_for_blueprint(d, bp)
        if o:
            out[o.get_name().replace("_GEN_VARIABLE", "")] = (h, o)
    return out

def finish(bp, path):
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    ok = unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    unreal.log("G356 FIX saved=%s %s" % (ok, path))

for path, (loc, scale) in DOORS.items():
    bp = unreal.load_asset(path)
    comps = handles_by_name(bp)
    door_h, door = comps["Door"]
    door.set_editor_property("static_mesh", None)
    if "Panel" in comps:
        panel = comps["Panel"][1]
    else:
        params = unreal.AddNewSubobjectParams(parent_handle=door_h, new_class=unreal.StaticMeshComponent, blueprint_context=bp)
        new_h, fail = SUB.add_new_subobject(params)
        if not fail.is_empty():
            raise RuntimeError("add_new_subobject failed on %s: %s" % (path, fail))
        SUB.rename_subobject(new_h, unreal.Text("Panel"))
        panel = LIB.get_object_for_blueprint(LIB.get_data(new_h), bp)
    panel.set_editor_property("static_mesh", CUBE)
    panel.set_editor_property("relative_location", unreal.Vector(*loc))
    panel.set_editor_property("relative_scale3d", unreal.Vector(*scale))
    finish(bp, path)

# Statue prop -> prototype column of similar size (about 120 x 60 x 200, base pivot).
path = "/Game/_Kit/Blueprints/Interactables/InteractableBase_Prop"
bp = unreal.load_asset(path)
comps = handles_by_name(bp)
statue = comps["SM_Statue_Hooded"][1]
statue.set_editor_property("static_mesh", CYL)
statue.set_editor_property("override_materials", [])
statue.set_editor_property("relative_scale3d", unreal.Vector(0.8, 0.8, 2.0))
finish(bp, path)

# Torch test asset -> prototype cylinder; drop the Infuse particle and light function.
path = "/Game/_Kit/Blueprints/Interactables/lightBase_test"
bp = unreal.load_asset(path)
comps = handles_by_name(bp)
mesh = comps["StaticMesh"][1]
mesh.set_editor_property("static_mesh", CYL)
mesh.set_editor_property("override_materials", [])
mesh.set_editor_property("relative_location", unreal.Vector(0.0, 0.0, -35.0))
mesh.set_editor_property("relative_scale3d", unreal.Vector(0.12, 0.12, 0.7))
comps["ParticleSystem"][1].set_editor_property("template", None)
comps["PointLight"][1].set_editor_property("light_function_material", None)
comps["PointLight"][1].set_editor_property("relative_location", unreal.Vector(0.0, 0.0, 45.0))
finish(bp, path)

unreal.log("G356 FIX DONE")
