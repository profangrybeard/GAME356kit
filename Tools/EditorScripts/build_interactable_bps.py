"""Build the ready-made interactable Blueprints in /Game/_Kit/Blueprints/Interactables.

BP_Lever, BP_Button, BP_Torch, BP_SpikeTrap, BP_FireTrap, BP_Key, BP_Gem, BP_Note and BP_TalkingNPC, made only from
engine basic shapes, tinted instances of Epic's flat prototype material, one small glow material built
here, and Epic's mannequin (the NPC). No Event Graph: the plugin moves components tagged "Moving", shows
components tagged "LitOnly" while a light is on, and puts the note's and NPC's text on screen.

Safe to re-run: each Blueprint's components are cleared and rebuilt in place, so levels that use
them keep working. Run headless (see README.md).
"""
import unreal

DIR = "/Game/_Kit/Blueprints/Interactables"
MATS = DIR + "/Materials"
FLAT = "/Game/_Kit/LevelPrototyping/Materials/M_FlatCol"
MANNEQUIN = "/Game/_Kit/Characters/Mannequins"
GLOW = MATS + "/M_Glow"

SUB = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
LIB = unreal.SubobjectDataBlueprintFunctionLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
CH = unreal.CollisionChannel
RESP = unreal.CollisionResponseType


def glow_material():
    """Unlit, one Color parameter. Values above 1 bloom."""
    if EAL.does_asset_exist(GLOW):
        return
    m = TOOLS.create_asset("M_Glow", MATS, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    color = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -300, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, only_if_is_dirty=False)


def material(name, parent, color, metallic=0.0, roughness=0.8):
    path = "%s/%s" % (MATS, name)
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else TOOLS.create_asset(
        name, MATS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, unreal.load_asset(parent))
    c = unreal.LinearColor(color[0], color[1], color[2], 1.0)
    if parent == FLAT:
        MEL.set_material_instance_vector_parameter_value(mi, "Base Color", c)
        MEL.set_material_instance_scalar_parameter_value(mi, "Metallic", metallic)
        MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", roughness)
    else:
        MEL.set_material_instance_vector_parameter_value(mi, "Color", c)
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


glow_material()
STONE = material("MI_Stone", FLAT, (0.16, 0.16, 0.17))
WOOD = material("MI_Wood", FLAT, (0.16, 0.07, 0.025))
METAL = material("MI_Metal", FLAT, (0.32, 0.34, 0.37), 0.6, 0.4)
RED = material("MI_Red", FLAT, (0.55, 0.03, 0.02), 0.0, 0.4)
GOLD = material("MI_Gold", FLAT, (0.80, 0.45, 0.06), 0.5, 0.35)
GEM = material("MI_Gem", FLAT, (0.01, 0.45, 0.35), 0.0, 0.1)
PAPER = material("MI_Paper", FLAT, (0.72, 0.60, 0.40))
FLAME = material("MI_Flame", GLOW, (2.5, 0.6, 0.05))

# Collision a part can have
SOLID = "solid"      # blocks the player and the interaction trace
AIM = "aim"          # only the interaction trace hits it
WALK = "walk"        # blocks the player, but looking at it doesn't offer an interaction
NONE = "none"


def set_collision(comp, kind):
    if kind == SOLID:
        comp.set_collision_profile_name("BlockAllDynamic")
    elif kind == NONE:
        comp.set_collision_profile_name("NoCollision")
    elif kind == WALK:
        comp.set_collision_profile_name("BlockAllDynamic")
        comp.set_collision_response_to_channel(CH.ECC_VISIBILITY, RESP.ECR_IGNORE)
    elif kind == AIM:
        comp.set_collision_profile_name("NoCollision")
        comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
        comp.set_collision_response_to_all_channels(RESP.ECR_IGNORE)
        comp.set_collision_response_to_channel(CH.ECC_VISIBILITY, RESP.ECR_BLOCK)


class Builder:
    def __init__(self, name, parent):
        self.path = "%s/%s" % (DIR, name)
        self.fresh = not EAL.does_asset_exist(self.path)
        if self.fresh:
            f = unreal.BlueprintFactory()
            f.set_editor_property("parent_class", parent)
            self.bp = TOOLS.create_asset(name, DIR, unreal.Blueprint, f)
        else:
            self.bp = unreal.load_asset(self.path)
        assert self.bp, "could not make " + self.path
        # Clear what an earlier run added; keep what the C++ class provides
        own, self.root = [], None
        for h in SUB.k2_gather_subobject_data_for_blueprint(self.bp):
            d = LIB.get_data(h)
            if not LIB.is_component(d):
                continue
            if LIB.is_inherited_component(d) or LIB.is_native_component(d):
                if LIB.is_root_component(d):
                    self.root = h
            else:
                own.append(h)
        context = SUB.k2_gather_subobject_data_for_blueprint(self.bp)[0]
        if own:
            SUB.delete_subobjects(context, own, self.bp)
        assert self.root, "no Root on " + self.path

    def add(self, cls, name, parent=None, loc=(0, 0, 0), pitch=0.0, roll=0.0, yaw=0.0, tag=None):
        params = unreal.AddNewSubobjectParams(parent_handle=parent or self.root, new_class=cls, blueprint_context=self.bp)
        h, fail = SUB.add_new_subobject(params)
        if not fail.is_empty():
            raise RuntimeError("%s.%s: %s" % (self.path, name, fail))
        SUB.rename_subobject(h, unreal.Text(name))
        c = LIB.get_object_for_blueprint(LIB.get_data(h), self.bp)
        c.set_editor_property("relative_location", unreal.Vector(*loc))
        c.set_editor_property("relative_rotation", unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
        if tag:
            c.set_editor_property("component_tags", [tag])
        return h, c

    def mesh(self, name, shape, size, loc, mat, collision, parent=None, shadow=True, **kw):
        h, c = self.add(unreal.StaticMeshComponent, name, parent, loc, **kw)
        c.set_editor_property("static_mesh", unreal.load_asset("/Engine/BasicShapes/" + shape))
        c.set_editor_property("override_materials", [mat])
        c.set_editor_property("relative_scale3d", unreal.Vector(*[s / 100.0 for s in size]))
        c.set_editor_property("cast_shadow", shadow)
        set_collision(c, collision)
        return h

    def aim_box(self, half, loc):
        """Small or thin things are hard to aim at, so give the trace a bigger target."""
        _, c = self.add(unreal.BoxComponent, "AimBox", None, loc)
        c.set_editor_property("box_extent", unreal.Vector(*half))
        set_collision(c, AIM)

    def finish(self, **defaults):
        unreal.BlueprintEditorLibrary.compile_blueprint(self.bp)
        cdo = unreal.get_default_object(self.bp.generated_class())
        for key, value in defaults.items():
            cdo.set_editor_property(key, value)
        ok = EAL.save_loaded_asset(self.bp, only_if_is_dirty=False)
        unreal.log("G356 BUILT %s new=%s saved=%s" % (self.path, self.fresh, ok))


# Lever: floor-standing. The handle starts leaning forward and swings back when pulled.
b = Builder("BP_Lever", unreal.InteractableLever)
b.mesh("Base", "Cube", (24, 24, 90), (0, 0, 45), STONE, SOLID)
handle, _ = b.add(unreal.SceneComponent, "Handle", None, (0, 0, 88), pitch=-35.0, tag="Moving")
b.mesh("Arm", "Cylinder", (5, 5, 50), (0, 0, 25), METAL, AIM, parent=handle)
b.mesh("Grip", "Sphere", (13, 13, 13), (0, 0, 50), RED, AIM, parent=handle)
b.finish(off_angle=0.0, on_angle=70.0)

# Button: its back sits on a wall and it faces +X. The cap's own Z axis points out of the wall.
b = Builder("BP_Button", unreal.InteractableButton)
b.mesh("Plate", "Cube", (6, 36, 36), (3, 0, 0), STONE, SOLID)
b.mesh("Cap", "Cylinder", (20, 20, 12), (9, 0, 0), RED, AIM, pitch=-90.0, tag="Moving")
b.finish(press_depth=7.0)

# Torch: floor-standing.
b = Builder("BP_Torch", unreal.InteractableLight)
b.mesh("Foot", "Cylinder", (40, 40, 8), (0, 0, 4), STONE, SOLID)
b.mesh("Post", "Cylinder", (9, 9, 120), (0, 0, 66), WOOD, SOLID)
b.mesh("Bowl", "Cylinder", (24, 24, 12), (0, 0, 130), METAL, SOLID)
b.mesh("Flame", "Cone", (17, 17, 36), (0, 0, 154), FLAME, NONE, shadow=False, tag="LitOnly")
_, light = b.add(unreal.PointLightComponent, "FlameLight", None, (0, 0, 165))
light.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
light.set_editor_property("intensity", 1500.0)
light.set_editor_property("attenuation_radius", 900.0)
light.set_editor_property("light_color", unreal.Color(r=255, g=150, b=60, a=255))
b.finish()

# Spike trap: tips show at rest as a warning. Disarm it at the post, out of the spikes' reach.
b = Builder("BP_SpikeTrap", unreal.InteractableTrap)
b.mesh("Plate", "Cube", (110, 110, 4), (0, 0, 2), STONE, WALK)
spikes, _ = b.add(unreal.SceneComponent, "Spikes", tag="Moving")
for i in range(9):
    b.mesh("Spike%d" % (i + 1), "Cone", (14, 14, 44), ((i % 3 - 1) * 34, (i // 3 - 1) * 34, -10), METAL, NONE, parent=spikes)
b.mesh("DisarmPost", "Cube", (14, 14, 80), (0, 120, 40), WOOD, SOLID)
b.mesh("DisarmKnob", "Sphere", (18, 18, 18), (0, 120, 86), RED, SOLID)
b.finish(trap_extent=unreal.Vector(55, 55, 50), fired_offset=unreal.Vector(0, 0, 30))

# Fire trap: damage over time. It burns for a while after you step out. The flames go out when it's disarmed.
b = Builder("BP_FireTrap", unreal.InteractableTrap)
b.mesh("Plate", "Cube", (110, 110, 4), (0, 0, 2), STONE, WALK)
for i in range(9):
    height = 30 + 9 * ((i * 5) % 3)
    b.mesh("Flame%d" % (i + 1), "Cone", (17, 17, height), ((i % 3 - 1) * 34, (i // 3 - 1) * 34, 4 + height / 2), FLAME, NONE, shadow=False, tag="LitOnly")
_, light = b.add(unreal.PointLightComponent, "FireLight", None, (0, 0, 70), tag="LitOnly")
light.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
light.set_editor_property("intensity", 900.0)
light.set_editor_property("attenuation_radius", 500.0)
light.set_editor_property("light_color", unreal.Color(r=255, g=120, b=40, a=255))
b.mesh("DisarmPost", "Cube", (14, 14, 80), (0, 120, 40), WOOD, SOLID)
b.mesh("DisarmKnob", "Sphere", (18, 18, 18), (0, 120, 86), RED, SOLID)
b.finish(trap_extent=unreal.Vector(55, 55, 50), damage_mode=unreal.TrapDamageMode.CONTINUOUS, damage=4.0, damage_interval=0.5, linger_time=2.0)

# Key: opens doors whose Required Key Tag is also "Key".
b = Builder("BP_Key", unreal.InteractablePickup)
b.mesh("Head", "Cylinder", (18, 18, 4), (0, 0, 55), GOLD, NONE, pitch=-90.0)
b.mesh("Shaft", "Cube", (4, 4, 34), (0, 0, 31), GOLD, NONE)
b.mesh("ToothA", "Cube", (4, 9, 4), (0, 6, 16), GOLD, NONE)
b.mesh("ToothB", "Cube", (4, 6, 4), (0, 5, 23), GOLD, NONE)
b.aim_box((12, 14, 28), (0, 0, 38))
b.finish(key_tag="Key")

# Gem: an inventory item, counted and spawnable.
b = Builder("BP_Gem", unreal.InteractableInventoryItem)
b.mesh("Top", "Cone", (24, 24, 12), (0, 0, 50), GEM, NONE)
b.mesh("Bottom", "Cone", (24, 24, 24), (0, 0, 32), GEM, NONE, roll=180.0)
b.aim_box((14, 14, 22), (0, 0, 38))
b.finish(item_tag="Gem", item_display_name=unreal.Text("Gem"))

# Note: a page on a sloped stand, readable from the front (+X).
b = Builder("BP_Note", unreal.InteractableReadable)
b.mesh("Foot", "Cube", (34, 34, 6), (0, 0, 3), WOOD, SOLID)
b.mesh("Post", "Cube", (9, 9, 88), (0, 0, 48), WOOD, SOLID)
board, _ = b.add(unreal.SceneComponent, "Desk", None, (0, 0, 98), pitch=-35.0)
b.mesh("Board", "Cube", (44, 56, 4), (0, 0, 0), WOOD, SOLID, parent=board)
b.mesh("Page", "Cube", (34, 44, 1), (0, 0, 2.5), PAPER, SOLID, parent=board)
b.finish(title=unreal.Text("A Note"),
         body_text=unreal.Text("Type your own title and text in the Details panel."))

# Talking NPC: Epic's mannequin, standing idle and facing +X.
b = Builder("BP_TalkingNPC", unreal.InteractableDialogue)
_, body = b.add(unreal.SkeletalMeshComponent, "Body", yaw=-90.0)
body.set_skinned_asset_and_update(unreal.load_asset(MANNEQUIN + "/Meshes/SKM_Quinn_Simple"))
body.set_editor_property("animation_mode", unreal.AnimationMode.ANIMATION_SINGLE_NODE)
idle = unreal.SingleAnimationPlayData()
idle.set_editor_property("anim_to_play", unreal.load_asset(MANNEQUIN + "/Anims/Unarmed/MM_Idle"))
body.set_editor_property("animation_data", idle)
set_collision(body, NONE)
_, capsule = b.add(unreal.CapsuleComponent, "Blocker", None, (0, 0, 90))
capsule.set_editor_property("capsule_radius", 34.0)
capsule.set_editor_property("capsule_half_height", 90.0)
set_collision(capsule, SOLID)
capsule.set_collision_response_to_channel(CH.ECC_CAMERA, RESP.ECR_IGNORE)
b.finish()
talk = unreal.get_default_object(b.bp.generated_class()).get_editor_property("dialogue_comp")
talk.set_editor_property("speaker_name", unreal.Text("Villager"))
talk.set_editor_property("body_text", unreal.Text("Hello, traveler. Click Dialogue Component in my Details panel to change what I say."))
choices = []
for text, flag in (("Nice to meet you.", "MetVillager"), ("Goodbye.", "None")):
    c = unreal.DialogueChoice()
    c.set_editor_property("choice_text", unreal.Text(text))
    c.set_editor_property("flag_to_set", flag)
    choices.append(c)
talk.set_editor_property("choices", choices)
EAL.save_loaded_asset(b.bp, only_if_is_dirty=False)

unreal.log("G356 INTERACTABLES DONE")
