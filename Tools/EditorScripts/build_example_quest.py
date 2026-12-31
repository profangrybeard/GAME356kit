"""Build the example quest, /Game/_Kit/Levels/Lvl_ExampleQuest.

A short quest with five stages and one branch, using one Quest actor and kit Blueprints. Safe to re-run,
but like build_examples_level.py it replaces the whole level: change this script, not the level.

World axes: the way in is along +x. The quiet way is a room to the left (-y), the guards are to the right.
"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_examples_level as kit

LEVEL = "/Game/_Kit/Levels/Lvl_ExampleQuest"
SIZE = 900.0
ARENA_DEPTH = 1200.0


def side_walls(r, back=True):
    for side in (-1, 1):
        r.box("Side", (r.d / 2, side * r.w / 2, kit.WALL_H / 2), (r.d, kit.WALL_T, kit.WALL_H))
    if back:
        r.wall(r.d, name="Back")


def floor(r):
    r.box("Floor", (r.d / 2, 0, -50), (r.d, r.w, 100), kit.FLOOR)


def finish(interactable=None, flag="None", go_to="None"):
    f = unreal.QuestFinish()
    f.set_editor_property("interactable", interactable)
    f.set_editor_property("flag", flag)
    f.set_editor_property("go_to_stage", go_to)
    return f


def stage(number, objective, journal, finished_by, **starts):
    s = unreal.QuestStage()
    s.set_editor_property("stage", number)
    s.set_editor_property("objective", unreal.Text(objective))
    s.set_editor_property("journal_entry", unreal.Text(journal))
    s.set_editor_property("finished_by", finished_by)
    for key, value in starts.items():
        s.set_editor_property(key, value)
    return s


def build():
    kit.open_empty(LEVEL)
    gate = kit.Room(0, "Gatehouse", (0.0, 0.0), 0.0, SIZE, SIZE)
    fork = kit.Room(0, "Fork", (SIZE, 0.0), 0.0, SIZE, SIZE)
    quiet = kit.Room(0, "Quiet Way", (SIZE * 1.5, -SIZE / 2), -90.0, SIZE, SIZE)
    guards = kit.Room(0, "Guard Room", (SIZE * 1.5, SIZE / 2), 90.0, SIZE, ARENA_DEPTH)
    vault = kit.Room(0, "Vault", (SIZE * 2, 0.0), 0.0, SIZE, SIZE)
    metal = [(0, kit.METAL_W, kit.METAL_H)]

    for r in (gate, fork, quiet, guards, vault):
        floor(r)
        kit.soft_light(r, r.d / 2, 380, 3500.0, 1300.0)
    gate.wall(0, name="Entrance")
    side_walls(gate, back=False)
    for r in (fork, quiet, guards, vault):
        r.wall(0, metal, "Front")
    for r in (quiet, guards, vault):
        side_walls(r)
    fork.text("Vault", SIZE - 12, 0, 265)
    quiet.text("Quiet Way", -12, 0, 265)
    guards.text("Guard Room", -12, 0, 265)

    gate.spawn(unreal.PlayerStart, "PlayerStart", 130, 0, 100)
    gate.title = "Example Quest"
    gate.sign("Play this quest twice, once each way. Then stop, and select Quest_WardensLetter in the Outliner to see how it's made.\n\n"
              "Each stage has an Objective, a Journal Entry, and what it's Finished By.\n"
              "Stage 30 is the branch: Tom's two choices set different flags, and each flag has its own Go To Stage.\n"
              "Turn On and Show, under When It Starts, open doors and bring in the key and Tom.\n\n"
              "To test: open the console with ~ and type kit.Stage 40B.", 330)

    # Gatehouse: talk to Marta, then find the key
    marta = gate.kit("BP_TalkingNPC", "Npc_Marta", 560, -60)
    kit.talk(marta, "Marta", "The old warden left a letter in the vault, and nobody has read it since he vanished. "
             "The cellar key is on the floor by the wall. My eyes aren't what they were.", [])
    key = gate.kit("BP_Key", "Key_Cellar", 600, 330, key_tag="CellarKey", item_name=unreal.Text("Cellar Key"))
    fork.metal_door("Door_Cellar", 0, x=0, lock_type=kit.LOCKED, required_key_tag="CellarKey")

    # Fork: Tom's choice is the branch
    tom = fork.kit("BP_TalkingNPC", "Npc_Tom", 480, 0)
    kit.talk(tom, "Tom", "Two ways to open the vault. There's a lever past the spikes, if you're careful. "
             "Or the guards can open it, if you can make them.",
             [kit.choice("I'll take the quiet way.", gives="QuietWay"), kit.choice("I'll face the guards.", gives="GuardsWay")])
    quiet_door = quiet.metal_door("Door_Quiet", 0, x=0, lock_type=kit.BARRED)
    guards_door = guards.metal_door("Door_Guards", 0, x=0, lock_type=kit.BARRED)
    vault_door = vault.metal_door("Door_Vault", 0, x=0, lock_type=kit.BARRED)

    # The quiet way: spikes to step around, then a lever
    for i, y in enumerate((-60, 60)):
        quiet.kit("BP_SpikeTrap", "Trap_%d" % (i + 1), 400, y, damage=10.0, trigger_delay=0.5)
    lever = quiet.kit("BP_Lever", "Lever_Vault", 720, 0)

    # The guard room
    fight = guards.spawn(unreal.EncounterTrigger, "Encounter_Guards", 680, 0, 150, enemy_class=kit.bp(kit.ENEMY), enemy_count=2,
                         trigger_extent=unreal.Vector(400, 420, 150), open_linked_doors_on_clear=True, linked_interactables=[guards_door])
    guards.add_points(fight, [(330, -220, -50), (330, 220, -50)])

    letter = vault.kit("BP_Note", "Note_Letter", 560, 0, title=unreal.Text("The Warden's Letter"),
                       body_text=unreal.Text("If you are reading this, someone still cares what happened here.\n\n"
                                             "I was not taken. I walked out by the front gate, and nobody looked up."))

    quest = gate.spawn(unreal.QuestActor, "Quest_WardensLetter", 200, 380, 150, quest_name=unreal.Text("The Warden's Letter"))
    quest.set_editor_property("stages", [
        stage("10", "Talk to Marta at the gatehouse", "The warden vanished years ago. Marta keeps the gatehouse, and she knew him.",
              [finish(marta)]),
        stage("20", "Find the cellar key", "Marta says the warden left a letter in the vault. The way there is through the cellar door.",
              [finish(key)], show=[key]),
        stage("30", "Ask Tom how to open the vault", "I have the key. Marta says Tom is waiting on the other side of the cellar door.",
              [finish(flag="QuietWay", go_to="40A"), finish(flag="GuardsWay", go_to="40B")], show=[tom]),
        stage("40A", "Pull the lever past the spikes", "The quiet way, then. Tom says to watch my feet.",
              [finish(lever)], turn_on=[quiet_door]),
        stage("40B", "Defeat the guards", "The guards won't open the vault for the asking.",
              [finish(fight)], turn_on=[guards_door]),
        stage("50", "Read the warden's letter", "The vault is open.",
              [finish(letter)], turn_on=[vault_door]),
    ])
    problems = [str(p) for p in quest.find_problems()]
    assert not problems, problems

    kit.finish_level(gate, SIZE * 1.5, (ARENA_DEPTH - SIZE) / 2, SIZE * 1.5 + 50, SIZE + ARENA_DEPTH / 2 + 50)


if __name__ == "__main__":
    build()
    kit.STATE["nav_spot"] = (SIZE * 1.5, SIZE / 2 + 600, 20)
    kit.save_when_ready()
