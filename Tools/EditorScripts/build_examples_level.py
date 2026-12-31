"""Build the examples gallery, /Game/_Kit/Levels/Lvl_Examples.

One room per feature, each with a sign giving the Details settings that make it work. Uses only kit
Blueprints, engine basic shapes and Epic's prototype materials.

Safe to re-run: it empties the level and builds it again, so hand edits to the level are LOST. Change
this script instead. The NavMesh needs a running editor to build, so run it with -ExecCmds, not
-run=pythonscript (see README.md).

Each room has its own axes: x goes into the room from the hall, y goes to the right, z is up.
"""
import math
import unreal

LEVEL = "/Game/_Kit/Levels/Lvl_Examples"
KIT = "/Game/_Kit/Blueprints/Interactables/"
DOORS = "/Game/_Kit/Blueprints/Doors/"
ENEMY = "/Game/_Kit/Variant_Combat/Blueprints/AI/BOTS/BP_Enemy_Melee"
PROTO = "/Game/_Kit/LevelPrototyping/Materials/"
GLASS = "/Game/_Kit/Levels/Materials/M_Glass"

ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LEVELS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
EDITOR = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
SUB = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
LIB = unreal.SubobjectDataBlueprintFunctionLibrary
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")

ROOM_W, ROOM_D, WALL_H, WALL_T = 900.0, 900.0, 400.0, 20.0
HALL_HALF, SIDE_ROOMS = 500.0, 6
HALL_LEN = SIDE_ROOMS * ROOM_W
END_W, END_D = 1400.0, 1600.0
PART_X = 600.0                      # how far back a room's inner wall stands
METAL_W, METAL_H = 162.0, 222.0     # opening for doorMetal
DOUBLE_W, DOUBLE_H = 266.0, 283.0   # opening for the two wooden doors


def glass_material():
    if EAL.does_asset_exist(GLASS):
        return unreal.load_asset(GLASS)
    folder, name = GLASS.rsplit("/", 1)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    color = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
    color.set_editor_property("constant", unreal.LinearColor(0.35, 0.55, 0.65, 1.0))
    MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    opacity = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 200)
    opacity.set_editor_property("r", 0.12)
    MEL.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, only_if_is_dirty=False)
    return m


FLOOR = unreal.load_asset(PROTO + "MI_PrototypeGrid_Gray")
WALL = unreal.load_asset(PROTO + "MI_PrototypeGrid_Gray_02")
DARK = unreal.load_asset(PROTO + "MI_PrototypeGrid_TopDark")
WOOD = unreal.load_asset(KIT + "Materials/MI_Wood")
PAD = unreal.load_asset(KIT + "Materials/MI_Gold")


def bp(path):
    return unreal.load_asset(path).generated_class()


class Room:
    def __init__(self, number, title, origin, yaw, width=ROOM_W, depth=ROOM_D):
        self.folder = "Room %02d %s" % (number, title) if number else title
        self.title = "%d. %s" % (number, title)
        self.origin, self.yaw, self.w, self.d = origin, yaw, width, depth

    def spawn(self, cls, label, x, y, z=0.0, yaw=0.0, **props):
        a = math.radians(self.yaw)
        loc = unreal.Vector(self.origin[0] + x * math.cos(a) - y * math.sin(a),
                            self.origin[1] + x * math.sin(a) + y * math.cos(a), z)
        actor = ACTORS.spawn_actor_from_class(cls, loc, unreal.Rotator(roll=0.0, pitch=0.0, yaw=self.yaw + yaw))
        assert actor, "could not place " + label
        actor.set_actor_label(label)
        actor.set_folder_path(self.folder)
        for key, value in props.items():
            actor.set_editor_property(key, value)
        return actor

    def box(self, label, center, size, mat=None, **kw):
        """A block, by its center and size"""
        a = self.spawn(unreal.StaticMeshActor, label, *center, **kw)
        a.set_folder_path(self.folder + "/Building")
        a.static_mesh_component.set_static_mesh(CUBE)
        a.static_mesh_component.set_material(0, mat or WALL)
        a.set_actor_scale3d(unreal.Vector(*[s / 100.0 for s in size]))
        return a

    def text(self, words, x, y, z, size=26.0, yaw=180.0, color=(255, 255, 255)):
        a = self.spawn(unreal.TextRenderActor, "Label_" + words.replace(" ", "_").replace("\n", "_"), x, y, z, yaw)
        a.set_folder_path(self.folder + "/Building")
        t = a.text_render
        t.set_text(unreal.Text(words))
        t.set_editor_property("world_size", size)
        t.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
        t.set_editor_property("vertical_alignment", unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
        t.set_editor_property("text_render_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
        return a

    def wall(self, x, openings=(), name="Wall", frames=True):
        """A wall across the room at x, with openings [(center y, width, height)]"""
        edge = -self.w / 2
        end = self.w / 2
        n = 1
        for cy, ow, oh in sorted(openings) + [(None, 0, 0)]:
            right = end if cy is None else cy - ow / 2
            if right - edge > 0.5:
                self.box("%s%d" % (name, n), (x, (edge + right) / 2, WALL_H / 2), (WALL_T, right - edge, WALL_H))
                n += 1
            if cy is not None:
                self.box("%s%d" % (name, n), (x, cy, (oh + WALL_H) / 2), (WALL_T, ow, WALL_H - oh))
                n += 1
                edge = cy + ow / 2
                if frames:
                    for side in (-1, 1):
                        self.box("Frame", (x, cy + side * (ow / 2 + 5), oh / 2 + 5), (WALL_T + 10, 10, oh + 10), WOOD)
                    self.box("Frame", (x, cy, oh + 5), (WALL_T + 10, ow, 10), WOOD)

    def sign(self, body, x=130.0, y=-340.0):
        return self.spawn(bp(KIT + "BP_Note"), "Sign", x, y, 0, 180.0,
                          title=unreal.Text(self.title), body_text=unreal.Text(body))

    def shell(self, body):
        self.box("BackWall", (self.d, 0, WALL_H / 2), (WALL_T, self.w, WALL_H))
        self.box("Header", (0, 0, 350), (WALL_T, self.w, 100), DARK)
        self.text(self.title, -12, 0, 350, 56.0)
        self.sign(body)

    # --- things that go in rooms ---
    def metal_door(self, label, y, x=PART_X, **props):
        return self.spawn(bp(DOORS + "doorMetal"), label, x, y + 79.0, **props)

    def double_door(self, left, right, y, x=PART_X, **props):
        a = self.spawn(bp(DOORS + "doorWooden_left"), left, x, y - DOUBLE_W / 2, **props)
        b = self.spawn(bp(DOORS + "doorWooden_right"), right, x, y + DOUBLE_W / 2, **props)
        a.set_editor_property("paired_door", b)
        b.set_editor_property("paired_door", a)
        return a, b

    def kit(self, name, label, x, y, z=0.0, yaw=180.0, **props):
        return self.spawn(bp(KIT + name), label, x, y, z, yaw, **props)

    def add_points(self, actor, points):
        """Scene Components on a placed actor, as a student would add them. Points are in room axes."""
        root = SUB.k2_gather_subobject_data_for_instance(actor)
        parent = root[1] if len(root) > 1 else root[0]
        for i, (x, y, z) in enumerate(points):
            h, fail = SUB.add_new_subobject(unreal.AddNewSubobjectParams(parent_handle=parent, new_class=unreal.SceneComponent))
            assert fail.is_empty(), str(fail)
            SUB.rename_subobject(h, unreal.Text("Point%d" % (i + 1)))
            c = LIB.get_object(LIB.get_data(h))
            c.set_editor_property("relative_location", unreal.Vector(x, y, z))


BARRED, LOCKED = unreal.DoorLockType.BARRED, unreal.DoorLockType.LOCKED


def room_doors(r):
    r.shell("Try it: open each door. Walk through the middle one and wait.\n\n"
            "Left: Open Direction is Away From Player.\n"
            "Middle: Open Direction is Toward Player. Auto Close is on, with Auto Close Delay 2.\n"
            "Right: two doors. Each one's Paired Door is the other, so they open together.")
    r.wall(PART_X, [(-330, METAL_W, METAL_H), (-110, METAL_W, METAL_H), (252, DOUBLE_W, DOUBLE_H)])
    r.metal_door("Door_AwayFromPlayer", -330)
    r.metal_door("Door_AutoClose", -110, open_direction=unreal.DoorOpenDirection.TOWARD_PLAYER, auto_close=True, auto_close_delay=2.0)
    r.double_door("Door_DoubleLeft", "Door_DoubleRight", 252)
    for words, y, z in (("Away From Player", -330, 245), ("Auto Close", -110, 245), ("Paired Doors", 252, 308)):
        r.text(words, PART_X - 12, y, z)


def room_locked(r):
    r.shell("Try it: try the door, then pick up the key and try again.\n\n"
            "Door: Lock Type is Locked. Required Key Tag is CellarKey.\n"
            "Key: Key Tag is CellarKey.\n\n"
            "The two tags must match exactly.")
    r.wall(PART_X, [(0, METAL_W, METAL_H)])
    r.metal_door("Door_NeedsCellarKey", 0, lock_type=LOCKED, required_key_tag="CellarKey")
    r.kit("BP_Key", "Key_CellarKey", 350, 280, key_tag="CellarKey", item_name=unreal.Text("Cellar Key"))


def room_lever(r):
    r.shell("Try it: pull the left lever twice. Then pull the right one with and without the key.\n\n"
            "Left lever: Linked Interactables has the door. The door follows the lever. It's Barred, so it can't be opened by hand.\n"
            "Right lever: Propagate Interaction To Linked is also on, so it tries the door for you. The door is Locked and still needs its key.")
    r.wall(PART_X, [(-200, METAL_W, METAL_H), (200, METAL_W, METAL_H)])
    a = r.metal_door("Door_FollowsLever", -200, lock_type=BARRED)
    b = r.metal_door("Door_StillNeedsKey", 200, lock_type=LOCKED, required_key_tag="VaultKey")
    r.kit("BP_Lever", "Lever_OpensDoor", 400, -60, linked_interactables=[a])
    r.kit("BP_Lever", "Lever_TriesLockedDoor", 400, 60, linked_interactables=[b], propagate_interaction_to_linked=True)
    r.kit("BP_Key", "Key_VaultKey", 300, 360, key_tag="VaultKey", item_name=unreal.Text("Vault Key"))


def room_button(r):
    r.shell("Try it: press both buttons.\n\n"
            "Left: Is Momentary is on and Reset Delay is 3. It pops back out and the door closes.\n"
            "Right: Is Momentary is off. Press once for on, again for off.\n\n"
            "Both have their door in Linked Interactables.")
    r.wall(PART_X, [(-260, METAL_W, METAL_H), (260, METAL_W, METAL_H)])
    a = r.metal_door("Door_Momentary", -260, lock_type=BARRED)
    b = r.metal_door("Door_OnOff", 260, lock_type=BARRED)
    face = PART_X - WALL_T / 2
    r.kit("BP_Button", "Button_Momentary", face, -110, 120, linked_interactables=[a], is_momentary=True, reset_delay=3.0)
    r.kit("BP_Button", "Button_OnOff", face, 110, 120, linked_interactables=[b])
    r.text("Momentary", face - 2, -110, 160)
    r.text("On / Off", face - 2, 110, 160)


def room_torches(r):
    r.shell("Try it: light the front torch.\n\n"
            "Front torch: Linked Interactables has the four at the back. They copy it.\n"
            "All five: Is Lit is off, so they start dark.\n"
            "Back four: Can Toggle is off, so only the front torch works by hand.")
    back = [r.kit("BP_Torch", "Torch_Linked%d" % (i + 1), 720, y, is_lit=False, can_toggle=False)
            for i, y in enumerate((-330, -110, 110, 330))]
    r.kit("BP_Torch", "Torch_LightsTheRest", 350, 0, is_lit=False, linked_interactables=back)


def room_trap(r):
    r.shell("Try it: these hurt! Disarm one at its post, then walk over it.\n\n"
            "Left: Damage 10, Trigger Delay 0. It strikes at once.\n"
            "Middle: Damage 10, Trigger Delay 1. Step off in time and it misses.\n"
            "Both reset after 3 seconds, and hit again if you're still there.\n\n"
            "Right: BP_FireTrap, damage over time. Damage Mode is Continuous, with Damage 4 every 0.5 seconds. "
            "Linger Time is 2, so you burn for a while after you step out.")
    for words, name, label, y, props in (("Instant", "BP_SpikeTrap", "Trap_Instant", -270, dict(damage=10.0)),
                                         ("1 Second Delay", "BP_SpikeTrap", "Trap_Delayed", 40, dict(damage=10.0, trigger_delay=1.0)),
                                         ("Over Time", "BP_FireTrap", "Trap_Fire", 350, {})):
        r.kit(name, label, 480, y, **props)
        r.text(words, r.d - 12, y, 180, 30.0)


def room_volumes(r):
    r.shell("Try it: step on and off each gold pad and watch its torch.\n\n"
            "Activation Mode, left to right:\n"
            "Enter / Exit: on while you're there. Activation Delay is 1, and it lights even if you leave early.\n"
            "Enter Once: on for good.\n"
            "Toggle On Enter: flips each time you step on.\n"
            "While Inside: Activation Delay is 1, and you must stay the whole time.\n\n"
            "Each volume has its torch in Linked Interactables.")
    modes = unreal.TriggerActivation
    for y, words, mode, delay in ((-330, "Enter Exit", modes.ON_ENTER_EXIT, 1.0), (-110, "Enter Once", modes.ON_ENTER_ONCE, 0.0),
                                  (110, "Toggle", modes.TOGGLE_ON_ENTER, 0.0), (330, "While Inside", modes.WHILE_INSIDE, 1.0)):
        name = words.replace(" ", "")
        torch = r.kit("BP_Torch", "Torch_" + name, 740, y, is_lit=False, can_toggle=False)
        r.spawn(unreal.InteractableTriggerVolume, "Volume_" + name, 450, y, 100, activation_mode=mode, activation_delay=delay,
                box_extent=unreal.Vector(70, 70, 100), linked_interactables=[torch])
        pad = r.box("Pad_" + name, (450, y, 0), (140, 140, 3), PAD)
        pad.static_mesh_component.set_collision_profile_name("NoCollision")
        r.text(words, r.d - 12, y, 200, 32.0)


def gate(r, label, y, needs, mode, door, **props):
    return r.spawn(unreal.InteractableSequenceGate, label, 500, y, 250, required_interactables=needs,
                   sequence_mode=mode, linked_interactables=[door], **props)


def room_gates(r):
    r.shell("Try it: pull all three levers on the left, then any two on the right.\n\n"
            "Each side has an invisible Sequence Gate. Its Required Interactables are the levers, and its Linked Interactables is the door.\n\n"
            "Left: Sequence Mode is All Active.\n"
            "Right: Sequence Mode is Minimum Count, with Minimum Required 2.")
    r.wall(PART_X, [(-340, METAL_W, METAL_H), (340, METAL_W, METAL_H)])
    a = r.metal_door("Door_AllActive", -340, lock_type=BARRED)
    b = r.metal_door("Door_AnyTwo", 340, lock_type=BARRED)
    left = [r.kit("BP_Lever", "Lever_All%d" % (i + 1), 450, y) for i, y in enumerate((-220, -145, -70))]
    right = [r.kit("BP_Lever", "Lever_Any%d" % (i + 1), 450, y) for i, y in enumerate((70, 145, 220))]
    gate(r, "Gate_AllActive", -145, left, unreal.SequenceMode.ALL_ACTIVE, a)
    gate(r, "Gate_AnyTwo", 145, right, unreal.SequenceMode.MINIMUM_COUNT, b, minimum_required=2)
    r.text("All Three", PART_X - 12, -145, 200)
    r.text("Any Two", PART_X - 12, 145, 200)


def room_order(r):
    r.shell("Try it: pull the levers in the order 1, 2, 3. Then close the door by pulling one and try a wrong order.\n\n"
            "The Sequence Gate's Sequence Mode is Ordered Sequence. The order is the order of the levers in Required Interactables.\n\n"
            "Reset On Wrong Order and Reset Inputs are on, so a mistake drops the levers back.")
    r.wall(PART_X, [(0, METAL_W, METAL_H)])
    door = r.metal_door("Door_InOrder", 0, lock_type=BARRED)
    levers = {}
    for number, y in ((2, -300), (3, -170), (1, 220)):
        levers[number] = r.kit("BP_Lever", "Lever_Order%d" % number, 450, y)
        r.text(str(number), PART_X - 12, y, 190, 50.0)
    gate(r, "Gate_InOrder", 0, [levers[1], levers[2], levers[3]], unreal.SequenceMode.ORDERED_SEQUENCE, door)


def room_items(r):
    r.shell("Try it: collect all three gems.\n\n"
            "Gems: Item Tag is Gem. They go into the player's inventory.\n"
            "The door opens through a Sequence Gate set to All Active, with the three gems in Required Interactables.\n\n"
            "For a single item, skip the gate and put the door in the gem's Linked Interactables.")
    r.wall(PART_X, [(0, METAL_W, METAL_H)])
    door = r.metal_door("Door_NeedsThreeGems", 0, lock_type=BARRED)
    gems = [r.kit("BP_Gem", "Gem_%d" % (i + 1), x, y) for i, (x, y) in enumerate(((420, -300), (300, 80), (420, 330)))]
    gate(r, "Gate_ThreeGems", 0, gems, unreal.SequenceMode.ALL_ACTIVE, door)


def room_notes(r):
    r.shell("This sign is a BP_Note. Type its Title and Body Text in the Details panel.\n\n"
            "Try it: read the two notes at the back and try to walk.\n\n"
            "Left: the default settings. Walk away and it closes.\n"
            "Right: Disable Movement While Reading is on. Press E to close it.")
    r.kit("BP_Note", "Note_Default", 600, -150, title=unreal.Text("Warden's Log"),
          body_text=unreal.Text("Third night without sleep. The gate holds, but the lower cells have gone quiet.\n\nQuiet is worse."))
    r.kit("BP_Note", "Note_HoldsPlayer", 600, 200, title=unreal.Text("A Warning"), disable_movement_while_reading=True,
          body_text=unreal.Text("Stop. Read this before you go any further.\n\nThe floor ahead is not what it seems."))
    r.text("Default", r.d - 12, -150, 200, 34.0)
    r.text("Holds You Still", r.d - 12, 200, 200, 34.0)


def choice(text, needs="None", gives="None", opens=None):
    c = unreal.DialogueChoice()
    c.set_editor_property("choice_text", unreal.Text(text))
    c.set_editor_property("required_flag", needs)
    c.set_editor_property("flag_to_set", gives)
    if opens:
        c.set_editor_property("linked_interactable", opens)
    return c


def talk(npc, name, body, choices):
    d = npc.get_editor_property("dialogue_comp")
    d.set_editor_property("speaker_name", unreal.Text(name))
    d.set_editor_property("body_text", unreal.Text(body))
    d.set_editor_property("choices", choices)


def room_dialogue(r):
    r.shell("Try it: talk to the Gatekeeper, then the Friend, then the Gatekeeper again.\n\n"
            "Click Dialogue Component on either one to see its Choices.\n\n"
            "Gatekeeper, first choice: Linked Interactable is the left door.\n"
            "Friend, first choice: Flag To Set is KnowsPassword.\n"
            "Gatekeeper, second choice: Required Flag is KnowsPassword, so it's hidden until then. It opens the right door.")
    r.wall(PART_X, [(-200, METAL_W, METAL_H), (200, METAL_W, METAL_H)])
    a = r.metal_door("Door_Asked", -200, lock_type=BARRED)
    b = r.metal_door("Door_Password", 200, lock_type=BARRED)
    talk(r.kit("BP_TalkingNPC", "Npc_Gatekeeper", 500, 0), "Gatekeeper", "Two doors. One for anyone who asks, one for those who know the word.",
         [choice("Open the left door, please.", opens=a), choice("The word is Marigold.", needs="KnowsPassword", opens=b), choice("Never mind.")])
    talk(r.kit("BP_TalkingNPC", "Npc_Friend", 260, 330), "Friend", "The Gatekeeper giving you trouble?",
         [choice("What's the password?", gives="KnowsPassword"), choice("I'm fine.")])


def room_patrol(r):
    window = (450, 440, 300)
    r.wall(0, [window], "Front")
    glass = r.box("Glass", (0, window[0], window[2] / 2), (6, window[1], window[2]), glass_material())
    glass.static_mesh_component.set_editor_property("cast_shadow", False)
    r.text(r.title, -12, 450, 350, 48.0)
    r.sign("Watch through the glass. The enemies can't see through it.\n\n"
           "Each enemy's Patrol Path is one of the two Patrol Path actors.\n\n"
           "Near: Loop Path is on, so it walks a square.\n"
           "Far: Loop Path is off, so it walks to the end and back.\n\n"
           "To add a waypoint: select the Patrol Path, click Add, choose Scene Component, and drag it into place. Points are used in name order.",
           -150, 250)
    paths = {}
    for label, loop, x, y, points in (
            ("Path_Loop", True, 500, 300, [(-200, -250, 0), (200, -250, 0), (200, 250, 0), (-200, 250, 0)]),
            ("Path_BackAndForth", False, 1200, 100, [(0, -500, 0), (150, 0, 0), (0, 450, 0)])):
        paths[label] = r.spawn(unreal.PatrolPath, label, x, y, 20, loop_path=loop)
        r.add_points(paths[label], points)
    r.spawn(bp(ENEMY), "Enemy_Loop", 300, 50, 100, patrol_path=paths["Path_Loop"])
    r.spawn(bp(ENEMY), "Enemy_BackAndForth", 1200, -400, 100, patrol_path=paths["Path_BackAndForth"])


def room_encounter(r):
    y = -440
    r.wall(0, [(y, DOUBLE_W, DOUBLE_H)], "Front")
    r.text(r.title, -12, y, 350, 48.0)
    r.sign("Try it: go in ready to fight. The doors shut behind you and open when both enemies are dead.\n\n"
           "The Encounter Trigger's Enemy Class is BP_Enemy_Melee, with Enemy Count 2.\n"
           "Linked Interactables has both doors and the torches. The torches light during the fight.\n"
           "Seal Linked Doors and Open Linked Doors On Clear are on.\n\n"
           "Enemies appear at the Scene Components added to the trigger. They need a Nav Mesh Bounds Volume over the floor.",
           -150, -660)
    doors = list(r.double_door("Door_ArenaLeft", "Door_ArenaRight", y, x=0))
    torches = [r.kit("BP_Torch", "Torch_Arena%d" % (i + 1), 1500, ty, is_lit=False, can_toggle=False) for i, ty in enumerate((-600, 600))]
    t = r.spawn(unreal.EncounterTrigger, "Encounter_Arena", 900, 0, 150, enemy_class=bp(ENEMY), enemy_count=2,
                trigger_extent=unreal.Vector(550, 680, 150), open_linked_doors_on_clear=True, linked_interactables=doors + torches)
    r.add_points(t, [(450, -300, -50), (450, 300, -50)])


SIDE = ((1, "Doors", room_doors), (2, "Locked Door", room_locked), (3, "Lever and Door", room_lever), (4, "Buttons", room_button),
        (5, "Torches", room_torches), (6, "Traps", room_trap), (7, "Trigger Volumes", room_volumes), (8, "Gates", room_gates),
        (9, "In Order", room_order), (10, "Items", room_items), (11, "Notes", room_notes), (12, "Dialogue", room_dialogue))


def soft_light(room, x, z, lumens, reach):
    """Fill light without shadows, so every room and title is readable"""
    a = room.spawn(unreal.PointLight, "FillLight", x, 0, z)
    a.set_folder_path(room.folder + "/Building")
    c = a.point_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("cast_shadows", False)
    c.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
    c.set_editor_property("intensity", lumens)
    c.set_editor_property("source_radius", 60.0)
    c.set_editor_property("attenuation_radius", reach)
    c.set_editor_property("light_color", unreal.Color(r=255, g=240, b=222, a=255))


def open_empty(level):
    """Open a level with nothing in it, making it if needed"""
    if EAL.does_asset_exist(level):
        LEVELS.load_level(level)
        for a in ACTORS.get_all_level_actors():
            ACTORS.destroy_actor(a)
    else:
        LEVELS.new_level(level, False)


def build():
    open_empty(LEVEL)

    hall = Room(0, "Hall", (0.0, 0.0), 0.0, HALL_HALF * 2, HALL_LEN)
    total = HALL_LEN + END_D
    half = HALL_HALF + ROOM_D
    hall.box("Floor", (total / 2, 0, -50), (total + 200, half * 2 + 200, 100), FLOOR)
    hall.wall(0, name="Entrance")
    hall.text("Examples", 12, 0, 250, 110.0, yaw=0.0)
    hall.spawn(unreal.PlayerStart, "PlayerStart", 180, 0, 100)
    for i in range(SIDE_ROOMS + 1):
        for side in (-1, 1):
            hall.box("Divider", (i * ROOM_W, side * (HALL_HALF + ROOM_D / 2), WALL_H / 2), (WALL_T, ROOM_D, WALL_H))

    # Odd rooms on the left, even rooms on the right
    for number, title, fill in SIDE:
        x = ((number - 1) // 2 + 0.5) * ROOM_W
        right = number % 2 == 0
        room = Room(number, title, (x, HALL_HALF if right else -HALL_HALF), 90.0 if right else -90.0)
        fill(room)
        soft_light(room, 250, 380, 600.0 if number in (5, 7) else 2400.0, 1000.0)  # dimmer where torches matter

    ends = (Room(13, "Patrol", (HALL_LEN, -END_W / 2), 0.0, END_W, END_D), Room(14, "Encounter", (HALL_LEN, END_W / 2), 0.0, END_W, END_D))
    for r in ends:
        r.box("BackWall", (END_D, 0, WALL_H / 2), (WALL_T, END_W, WALL_H))
        soft_light(r, END_D * 0.5, 390, 9000.0, 1800.0)
    hall.box("EndMiddle", (HALL_LEN + END_D / 2, 0, WALL_H / 2), (END_D, WALL_T, WALL_H))
    for side in (-1, 1):
        hall.box("EndSide", (HALL_LEN + END_D / 2, side * END_W, WALL_H / 2), (END_D, WALL_T, WALL_H))
    room_patrol(ends[0])
    room_encounter(ends[1])

    for i in range(SIDE_ROOMS):
        soft_light(hall, (i + 0.5) * ROOM_W, 300, 9000.0, 1900.0)

    finish_level(hall, total / 2, 0.0, total / 2 + 50, half + 50)


def finish_level(hall, x, y, half_x, half_y):
    """Sky, NavMesh and game mode. x, y and the half sizes are the area enemies can walk in."""
    sun = hall.spawn(unreal.DirectionalLight, "Sun", 0, 0, 800)
    sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-62.0, yaw=0.0), False)
    sun.light_component.set_intensity(3.0)
    hall.spawn(unreal.SkyAtmosphere, "Sky", 0, 0, 0)
    sky = hall.spawn(unreal.SkyLight, "SkyLight", 0, 0, 800)
    sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky.light_component.set_editor_property("real_time_capture", True)
    sky.light_component.set_intensity(2.0)
    sky.light_component.set_light_color(unreal.LinearColor(1.0, 0.85, 0.7, 1.0))

    nav = hall.spawn(unreal.NavMeshBoundsVolume, "NavMeshBounds", x, y, 150)
    _, extent = nav.get_actor_bounds(False)
    nav.set_actor_scale3d(unreal.Vector(half_x / extent.x, half_y / extent.y, 250 / extent.z))

    ws = EDITOR.get_editor_world().get_world_settings()
    ws.set_editor_property("default_game_mode", bp("/Game/_Core/Blueprints/GameMode/BP_GAME356_GameMode"))
    ws.set_editor_property("kill_z", -1000.0)


def nav_ready():
    world = EDITOR.get_editor_world()
    if unreal.NavigationSystemV1.is_navigation_being_built(world):
        return False
    spot = unreal.Vector(*STATE["nav_spot"])
    return unreal.NavigationSystemV1.project_point_to_navigation(world, spot, None, None, unreal.Vector(50, 50, 100)) is not None


STATE = {"time": 0.0, "asked": 0.0, "nav_spot": (HALL_LEN + 800, END_W / 2, 20)}  # somewhere enemies must be able to walk


def tick(dt):
    """Wait for the NavMesh, then save. Closes the editor only when it was started for this (-unattended)."""
    STATE["time"] += dt
    # Unreal refuses to build it for the first couple of seconds after a level opens, so keep asking
    if STATE["time"] - STATE["asked"] > 3.0:
        STATE["asked"] = STATE["time"]
        ready = nav_ready()
        if not ready and STATE["time"] < 45.0:
            unreal.SystemLibrary.execute_console_command(EDITOR.get_editor_world(), "RebuildNavigation")
            return
    else:
        return
    unreal.unregister_slate_post_tick_callback(STATE["handle"])
    saved = LEVELS.save_current_level()
    unreal.log("G356 LEVEL %s nav=%s saved=%s actors=%d" % (EDITOR.get_editor_world().get_name(), ready, saved, len(ACTORS.get_all_level_actors())))
    if "-unattended" in unreal.SystemLibrary.get_command_line().lower():
        unreal.SystemLibrary.quit_editor()


def save_when_ready():
    STATE["handle"] = unreal.register_slate_post_tick_callback(tick)


if __name__ == "__main__":
    build()
    save_when_ready()
