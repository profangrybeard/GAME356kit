"""Read-only: dump SCS component trees of kit BPs plus mesh bounds. Writes JSON next to this script."""
import json, os, unreal

OUT = os.environ.get("G356_OUT", os.path.join(os.path.dirname(__file__), "dump.json"))
BPS = [
    "/Game/_Kit/Blueprints/Doors/DoorBase",
    "/Game/_Kit/Blueprints/Doors/doorMetal",
    "/Game/_Kit/Blueprints/Doors/doorWooden_left",
    "/Game/_Kit/Blueprints/Doors/doorWooden_right",
    "/Game/_Kit/Blueprints/Interactables/InteractableBase_Prop",
    "/Game/_Kit/Blueprints/Interactables/InteractableBase_test",
    "/Game/_Kit/Blueprints/Interactables/lightBase_test",
    "/Game/_Kit/LevelPrototyping/Interactable/Door/BP_DoorFrame",
]
EXTRA_MESHES = [
    "/Game/_Kit/LevelPrototyping/Interactable/Door/Assets/Meshes/SM_Door",
    "/Game/_Kit/LevelPrototyping/Meshes/SM_Cube",
    "/Game/_Kit/LevelPrototyping/Meshes/SM_ChamferCube",
    "/Game/_Kit/LevelPrototyping/Meshes/SM_Cylinder",
    "/Engine/BasicShapes/Cube",
    "/Engine/BasicShapes/Cylinder",
]

def vec(v):
    return [round(v.x, 2), round(v.y, 2), round(v.z, 2)]

def mesh_info(mesh):
    if not mesh:
        return None
    b = mesh.get_bounds()
    bb = mesh.get_bounding_box()
    return {"path": mesh.get_path_name(), "extent": vec(b.box_extent), "origin": vec(b.origin),
            "min": vec(bb.min), "max": vec(bb.max)}

subsys = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
result = {"bps": {}, "meshes": {}}
for path in BPS:
    bp = unreal.load_asset(path)
    if not bp:
        result["bps"][path] = "NOT FOUND"
        continue
    gen = bp.generated_class()
    sup = unreal.SystemLibrary.get_class_display_name(gen) if gen else None
    entry = {"class": sup, "components": []}
    handles = subsys.k2_gather_subobject_data_for_blueprint(bp)
    for h in handles:
        data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(h)
        obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_object_for_blueprint(data, bp)
        if obj is None or not isinstance(obj, unreal.ActorComponent):
            continue
        c = {"name": obj.get_name(), "class": obj.get_class().get_name(),
             "inherited": bool(unreal.SubobjectDataBlueprintFunctionLibrary.is_inherited_component(data))}
        if isinstance(obj, unreal.SceneComponent):
            c["loc"] = vec(obj.get_editor_property("relative_location"))
            r = obj.get_editor_property("relative_rotation")
            c["rot"] = [round(r.roll, 2), round(r.pitch, 2), round(r.yaw, 2)]
            c["scale"] = vec(obj.get_editor_property("relative_scale3d"))
            parent = obj.get_attach_parent()
            c["parent"] = parent.get_name() if parent else None
        if isinstance(obj, unreal.StaticMeshComponent):
            c["mesh"] = mesh_info(obj.get_editor_property("static_mesh"))
            c["materials"] = [m.get_path_name() if m else None for m in obj.get_editor_property("override_materials")]
        for prop in ("template", "light_function_material", "asset"):
            try:
                v = obj.get_editor_property(prop)
                c[prop] = v.get_path_name() if v else None
            except Exception:
                pass
        entry["components"].append(c)
    result["bps"][path] = entry

for p in EXTRA_MESHES:
    m = unreal.load_asset(p)
    result["meshes"][p] = mesh_info(m) if m else "NOT FOUND"

with open(OUT, "w") as f:
    json.dump(result, f, indent=1)
unreal.log("G356 DUMP WRITTEN: " + OUT)
