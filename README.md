# GAME356 Kit

A level design kit for Unreal Engine 5.8, made for SCAD's GAME 356, Applied Principles: Game Design. It gives you working doors, levers, traps, puzzles, dialogue and enemies, so you can spend your time designing a level instead of programming one.

You drag pieces into a level and set them up in the Details panel. There's no code to write or compile.

**Current version:** 1.8.0 ([release notes](Docs/Release_Notes_v1.8.0.md))

## Where to start

| You are | Read |
|---|---|
| A student in the class | [Get it running](#get-it-running), then [Build your first level](#build-your-first-level) |
| Learning on your own | The same two, then [Learn on your own](#learn-on-your-own) |
| Teaching the class | [Get it running](#get-it-running), then [Teach with this kit](#teach-with-this-kit) |
| Updating from an older kit | [UPDATE_INSTRUCTIONS.txt](UPDATE_INSTRUCTIONS.txt), before you do anything else |

**Contents**

1. [Get it running](#get-it-running)
2. [Tour the examples](#tour-the-examples)
3. [Build your first level](#build-your-first-level)
4. [How linking works](#how-linking-works)
5. [What's in the kit](#whats-in-the-kit)
6. [Design ideas, and how to build them](#design-ideas-and-how-to-build-them)
7. [Learn on your own](#learn-on-your-own)
8. [Teach with this kit](#teach-with-this-kit)
9. [Add your own art](#add-your-own-art)
10. [When something goes wrong](#when-something-goes-wrong)
11. [All the guides](#all-the-guides)
12. [License and credits](#license-and-credits)

## Get it running

**You need**

- A Windows PC that runs Unreal Engine 5.8. The plugin is built for Windows only.
- Unreal Engine **5.8**, installed from the Epic Games Launcher. Other versions won't open the kit properly.
- Basic Unreal skills: moving around the viewport, and placing, moving and scaling actors. If those are new to you, do one of Epic's beginner tutorials first.

**Install it**

1. On GitHub, choose **Code**, then **Download ZIP**. You don't need Git.
2. Extract it somewhere with a short path, such as `C:\GAME356\`. Windows limits how long file paths can be, and Unreal projects reach that limit quickly.
3. Double-click `GAME356_Kit.uproject`. The first time takes a while, because Unreal prepares its shaders.
4. If Unreal asks to rebuild modules, choose **No**. It means you have the wrong engine version.

**Check that it works**

Open `Content/_Kit/Levels/Lvl_Examples` in the Content Browser and press **Play**.

| Action | Keyboard and mouse | Gamepad |
|---|---|---|
| Move | WASD or arrow keys | Left stick |
| Look | Mouse | Right stick |
| Jump | Space | Bottom face button |
| Crouch | Left Ctrl | Click right stick |
| Use, read or talk | E | Left face button |
| Attack | Left mouse button | Right shoulder |
| Charged attack | Right mouse button | Right trigger |
| Pick a dialogue choice | Mouse, or 1 to 9 | |

### The one rule: work in your own folder

Make a folder called `Content/_StudentWork/Lastname_F/`, using your own name, and keep everything you make in it.

```
Content/
  _Core/          Game mode, input, player. DO NOT MODIFY
  _Kit/           Kit Blueprints and examples. DO NOT MODIFY
  _StudentWork/   YOUR WORK GOES HERE
Plugins/
  GAME356Core/    The C++ plugin. DO NOT MODIFY
Docs/             Guides and the assignment brief
Tools/            For kit maintainers
```

Updates replace everything except `_StudentWork`, so changes made anywhere else are lost. To change a kit Blueprint, right-click it, choose **Duplicate**, move the copy to your folder and edit the copy.

## Tour the examples

`Lvl_Examples` has 14 rooms, one per feature. Each room has a sign that tells you what to try and which settings make it work. Walk through it before you build anything.

| Room | Shows you |
|---|---|
| 1. Doors | Opening direction, closing by itself, double doors |
| 2. Locked Door | A door that needs a matching key |
| 3. Lever and Door | A lever that opens a door, and one that still needs the key |
| 4. Buttons | A button that pops back, and one that stays on |
| 5. Torches | One torch that lights four others |
| 6. Spike Traps | An instant trap, one with a warning delay, and disarming them |
| 7. Trigger Volumes | Four ways to react to the player walking in |
| 8. Gates | A door that needs all three levers, or any two |
| 9. In Order | Levers that must be pulled in the right order |
| 10. Items | Collecting three gems to open a door |
| 11. Notes | Text the player can read |
| 12. Dialogue | A character with choices, including one that has to be unlocked |
| 13. Patrol | Enemies walking a loop, and back and forth |
| 14. Encounter | A fight that shuts the doors until every enemy is dead |

**To see how a room is built,** stop playing and find its folder in the Outliner. Select any actor in it to see its settings in the Details panel.

**To reuse a setup,** select its actors, copy them, and paste them into your own level. Copy linked actors together so their links come along.

## Build your first level

This makes a small level with a locked door, a lever and a fight. It uses most of what you'll need later.

**1. Make the level**

1. In the Content Browser, make your folder: `Content/_StudentWork/Lastname_F/`.
2. Choose **File, New Level, Basic**, and save it in your folder with a short name.
3. Open **Window, World Settings** and set **GameMode Override** to `BP_GAME356_GameMode`. Every level needs this.
4. If the level has no **Player Start**, add one from the Place Actors panel, just above the floor.

**2. Block out three rooms**

1. Use cubes from **Place Actors, Shapes** as walls. A cube is 100 units, or one meter, on each side.
2. Make three rooms in a row. The last one should have space for a fight.
3. Between the rooms, leave an opening about 162 units wide and 222 high. That fits the metal door.
4. Press Play and walk through it. Fix anything that feels cramped or empty now, while it's quick to change.

**3. Add a locked door and its key**

1. Open **Window, Place Actors** and choose **GAME356: Interactables**.
2. Drag `doorMetal` into the first opening. In the Details panel, set **Lock Type** to Locked and **Required Key Tag** to `Cellar`.
3. Drag in `BP_Key` and set its **Key Tag** to `Cellar`. The two must match exactly.
4. Press Play. Try the door, then get the key and try again.

**4. Add a door that a lever opens**

1. Drag another `doorMetal` into the second opening. Set **Lock Type** to Barred, so it can't be opened by hand.
2. Drag in `BP_Lever`. Under **Linked Interactables**, click **+** and use the eyedropper to pick the door.
3. Press Play and pull the lever.

**5. Add a fight**

1. Add a **NavMeshBoundsVolume** and scale it to cover the whole floor. Press **P**: the floor should turn green. Enemies can't move without this.
2. From **GAME356: Combat**, place an **EncounterTrigger** in the middle of the last room. Set **Enemy Class** to `BP_Enemy_Melee` and **Enemy Count** to 2. Adjust **Trigger Extent** so the player walks into it.
3. With the trigger selected, click **Add** in the Details panel and choose **Scene Component**. Move it to where an enemy should appear. Add a second one.
4. Add the barred door to the trigger's **Linked Interactables**, and tick **Open Linked Doors On Clear**. The door shuts when the fight starts and opens when it's won.
5. Press Play and fight.

**6. Give it a reason to exist**

1. Place a `BP_Note` and type its **Title** and **Body Text**.
2. Place a few `BP_Torch` and use light to pull the player toward where they should go next.
3. Ask someone else to play it. Watch without explaining anything, and write down where they get stuck.

## How linking works

Linking is how one thing sets off another without any Blueprint. Select an actor, add others to its **Linked Interactables**, and they react when it turns on or off.

| When this turns on | It means |
|---|---|
| Lever, button, torch | It was pulled, pressed or lit |
| Key, item | It was collected |
| Trigger volume | Someone walked in |
| Sequence gate | Its puzzle was solved |
| Encounter | The fight started |

| What it's linked to | What happens |
|---|---|
| Door | It opens when the link turns on and closes when it turns off, even if it's locked or barred |
| Torch | It lights and goes out |
| Encounter's doors | They shut for the fight instead |

- **Dialogue choices** have their own link: set **Linked Interactable** on the choice.
- **Links don't chain.** If A links to B, and B links to C, using A doesn't reach C. Link A to both.
- **To make a linked door still need its key,** tick **Propagate Interaction To Linked** on the lever. The lever then tries the door for the player instead of forcing it open.
- **For "all of these" or "in this order",** use a sequence gate. Put the levers in its **Required Interactables** and the door in its **Linked Interactables**.

## What's in the kit

Everything is in the three **GAME356** categories of the Place Actors panel. These are the settings you'll use most.

| Piece | Use it for | Settings to try first |
|---|---|---|
| `doorMetal`, `doorWooden_left`, `doorWooden_right` | Doors and gates | Lock Type, Required Key Tag, Open Direction, Auto Close, Paired Door |
| `BP_Lever` | Switching something on and off | Linked Interactables |
| `BP_Button` | A press, held or momentary | Is Momentary, Reset Delay |
| `BP_Torch` | Light the player can use, or that reacts | Is Lit, Can Toggle |
| `BP_SpikeTrap` | Danger the player can read and avoid | Damage, Trigger Delay, Reset Delay |
| `BP_Key` | Opening locked doors | Key Tag, Item Name |
| `BP_Gem` | Things to collect and count | Item Tag, Quantity |
| `BP_Note` | Notes, books and signs | Title, Body Text |
| `BP_TalkingNPC` | Conversations with choices | On its Dialogue Component: Speaker Name, Body Text, Choices |
| InteractableTriggerVolume | Reacting when someone walks in | Activation Mode, Activation Delay |
| InteractableSequenceGate | Puzzles with several parts | Sequence Mode, Required Interactables |
| `BP_Enemy_Melee` | An enemy that patrols, chases and attacks | Melee Damage, Chase Speed, Patrol Path |
| PatrolPath | The route an enemy walks | Loop Path. Add Scene Components as waypoints |
| EncounterTrigger | A fight the player walks into | Enemy Class, Enemy Count, Seal Linked Doors |

There are also a few pieces from Epic's templates, such as a jump pad, a training dummy and a second enemy, `BP_CombatEnemy`. **Use `BP_Enemy_Melee` for your levels.** Patrol paths and encounters work only with it and other enemies based on EnemyCharacterBase.

[CLAUDE.md](CLAUDE.md) explains every system in full. It's written for AI assistants and for people.

## Design ideas, and how to build them

These are the ideas the course teaches. The kit was made so that each one is quick to try.

| Idea | What it means | One way to build it |
|---|---|---|
| **Deny, reveal, reward** | Show the player something they can't have yet, then let them earn it | Put the prize behind a Barred door they can see past. Hide the lever deeper in the level |
| **One-way shortcut back** | End a long path by opening a quick way back to a place they know | A Barred door near the start, with its lever on the far side |
| **Painting with light** | Use light to guide, hide, reveal and set the mood, not just to see by | Keep side paths dark. Let a lever light the torches along the right one |
| **Environmental storytelling** | Every space answers "what happened here?" through its objects | Arrange the objects first. Use a `BP_Note` only for what they can't say |
| **Rule of threes** | Give the player about three things to notice where they choose a path | A door, a light and a sound or shape, each in a different direction |
| **Snack, meal, feast** | Vary the size of your challenges | One patrolling enemy, then a small encounter, then a big one with traps |
| **Sightlines and framing** | Control what the player sees first in each space | Line a doorway up with what matters in the next room |

## Learn on your own

You can follow the same path as the class without a teacher. Finish each step before you start the next.

1. **Play the examples.** Visit all 14 rooms. For each one, write down one way you could use it in a level.
2. **Plan a story, backwards.** Decide how your level ends, then work out what the player must find or do to get there. Draw it as a flow chart.
3. **Draw it on paper.** Make a top-down map. Mark the path, the doors and keys, the fights, and what the player sees from each doorway. Changing paper is much quicker than changing a level.
4. **Pick the best part.** Choose the strongest section of your map and build only that. One polished room teaches you more than an unfinished dungeon.
5. **Block it out.** Use plain shapes, and play it often. Don't add detail until the space feels right.
6. **Light it.** Do this early, because light changes how a space feels.
7. **Add the systems.** Doors, puzzles, traps and fights. Test each one as you add it.
8. **Tell the story.** Place objects that show what happened there. Remove any that don't help the story or guide the player.
9. **Watch people play.** Ask two or three people to try it, and say nothing while they play. Fix the biggest problem, then ask someone new.
10. **Write it up.** Note what worked, what you cut and what you'd do differently.

**Check your own work.** These questions come from the course's grading criteria:

- Can a new player tell where to go without being told?
- Is there a shortcut back that feels satisfying to open?
- If you turned off half the lights, would you lose information, or only brightness?
- Can someone tell you what happened in each room from its objects alone?
- Do the fights use the space, or could they happen anywhere?
- Did you cut enough to finish what was left?

The [Assignment 3 brief](Docs/GAME356_Assignment3_Brief.md) covers steps 4 to 10 in more detail. Ignore its dates and the instructions for handing work in.

**To see how professionals do it,** look up these talks from the Game Developers Conference:

- [Fallout 4's Modular Level Design](https://gdcvault.com/play/1023202/-Fallout-4-s-Modular), Joel Burgess and Nathan Purkeypile, 2016
- [An Approach to Holistic Level Design](https://gdcvault.com/play/1024301/), Steve Lee, 2017
- [Invisible Intuition: Blockmesh and Lighting Tips to Guide Players and Set the Mood](https://gdcvault.com/play/1025179/Level-Design-Workshop-Invisible-Intuition), David Shaver and Robert Yang, 2018

Some GDC Vault videos need a subscription.

## Teach with this kit

### How the course is built

Students design on paper before they open Unreal, and each assignment feeds the next.

| Assignment | What students make | In this repo |
|---|---|---|
| 1. Story and graph (20%) | A quest designed backwards from its goal, with a design document and a flow graph, pitched to the class | Not included |
| 2. Encounter design (20%) | A paper level plan of that quest: maps, encounter sheets and storytelling plans | Not included |
| 3. Level construction (22.5%) | The strongest section of that plan, built and playable in Unreal | [Brief and rubric](Docs/GAME356_Assignment3_Brief.md) |

The rest of the grade isn't covered here. There are no slides or lecture notes in this repo, and no example student work.

### Assignment 3, session by session

It was planned for five class sessions, with a checkpoint at each one after the first.

| Session | In class | Due |
|---|---|---|
| 1 | Kit setup, modular building, blockout | |
| 2 | Painting with light. Desk crits to cut scope | Blockout and a note on what was cut |
| 3 | Combat and encounters | Lighting pass. Nothing new gets added after this |
| 4 | Environmental storytelling and polish | Encounters and interactables working |
| 5 | Presentations and critique | Playable level and process note |

Lighting and environmental storytelling are worth the most in the rubric, at 20% each. That's deliberate: lighting is taught as a design skill, not a finishing touch.

### Before the term starts

- [ ] Install Unreal Engine 5.8 and open the kit on a **classroom computer**, not only your own. Confirm that `Lvl_Examples` plays.
- [ ] Get IT to install that exact version if it isn't there. It's the most likely thing to cost you a class.
- [ ] Update the dates, weights and hand-in instructions in the Assignment 3 brief. It has the dates from its last run.
- [ ] Fill in the AI policy near the top of [CLAUDE.md](CLAUDE.md). It has placeholders for your rules. AI assistants that students point at the project are told to follow what you write there.
- [ ] Decide whether students may use art from Fab. See [Add your own art](#add-your-own-art).
- [ ] Do [Build your first level](#build-your-first-level) yourself. It covers most of the questions you'll get.
- [ ] Read [ASSETS.md](ASSETS.md) before you share the kit with your class.

### A first class that works

1. Everyone downloads the kit, extracts it to a short path and opens `Lvl_Examples`. Allow extra time for the first launch.
2. Students explore the rooms in pairs and pick three features they want to use.
3. Everyone makes their own folder and a level with the right game mode. Check these two before anyone builds.
4. Together, do steps 2 to 4 of [Build your first level](#build-your-first-level).
5. Leave the fight for a later session. It needs a NavMesh, which is easier to explain once students have a space of their own.

### During the term

- **Backups:** students should copy their `_StudentWork` folder somewhere safe after every session.
- **Kit updates:** try not to update in the middle of an assignment. If you have to, send students to [UPDATE_INSTRUCTIONS.txt](UPDATE_INSTRUCTIONS.txt), and test it on one student's level first.
- **Collecting work:** the simplest hand-in is the student's folder from `_StudentWork`. Copy it into a clean kit of the same version to play it. If they used art from Fab, you need that too.
- **Questions about settings:** point students to the matching room in `Lvl_Examples`. The sign usually has the answer.

### Fitting it to your class

- **No fantasy theme needed.** The kit's art is plain. A door can be an airlock, and a key can be a keycard.
- **Shorter course:** skip assignments 1 and 2. Have students draw a one-page map and go straight to assignment 3.
- **Beginners:** use only doors, keys, levers, torches and notes. Leave out combat.
- **Advanced students:** have them make Blueprint versions of kit pieces in their own folder. The [setup guide](Docs/GAME356_Kit_Setup_Guide.md) shows how.
- **Changing the kit itself:** the C++ source is included, along with automated tests. Start with the [maintainer notes](Docs/WORKSPACE.md) and the [build and test instructions](Tools/EditorScripts/README.md).

## Add your own art

The kit comes with plain shapes and Epic's mannequins. Nothing in it needs an art pack, so you can finish a whole level first and bring in art later.

Earlier versions included the Medieval Dungeon tile set by Infuse Studio. It isn't included any more, but it's free on Fab. [ASSETS.md](ASSETS.md) has the link, and [section 9 of the setup guide](Docs/GAME356_Kit_Setup_Guide.md#9-adding-art-from-fab) explains how to add a pack.

To use your own mesh for a working lever, door or torch, duplicate the kit Blueprint into your folder and swap its mesh. [Section 4 of the setup guide](Docs/GAME356_Kit_Setup_Guide.md#4-using-interactables) has the steps.

## When something goes wrong

| Problem | Try this |
|---|---|
| Unreal asks to rebuild modules | Choose No. You have the wrong engine version: the kit needs 5.8 |
| The wrong character appears, or there's no prompt when you look at things | Set GameMode Override to `BP_GAME356_GameMode` in World Settings |
| Enemies stand still | Add a NavMeshBoundsVolume over the floor and press P. The floor should turn green |
| A locked door won't open with its key | The door's Required Key Tag and the key's Key Tag must match exactly |
| A lever does nothing | Check that the door is in the lever's Linked Interactables, and isn't set to Decorative |
| A puzzle never finishes | Check that every lever is in the gate's Required Interactables |
| Your own Blueprint can't be used in play | Its mesh needs collision that blocks Visibility |
| Walls or floors are missing after an update | Your level uses the old dungeon tiles. See [UPDATE_INSTRUCTIONS.txt](UPDATE_INSTRUCTIONS.txt) |
| Your changes vanished after an update | They were outside `_StudentWork` |
| Unreal says a path is too long | Move the project closer to the drive root and use shorter names |

Still stuck? Find the example room that does what you want, and compare its settings with yours one at a time. Known issues are listed in the [release notes](Docs/Release_Notes_v1.8.0.md#known-issues).

The guides sometimes say to ask your professor. If you don't have one, start with that comparison.

## All the guides

| Guide | For | What's in it |
|---|---|---|
| [Setup guide](Docs/GAME356_Kit_Setup_Guide.md) | Everyone | Interactables, combat, inventory and updating, step by step |
| [Combat and dialogue guide](Docs/INTEGRATION_GUIDE.md) | Everyone | Enemies, patrols, encounters and conversations in detail |
| [CLAUDE.md](CLAUDE.md) | Everyone, and AI assistants | How every system works |
| [Assignment 3 brief](Docs/GAME356_Assignment3_Brief.md) | Students and professors | The level-building assignment and its rubric |
| [Release notes](Docs/Release_Notes_v1.8.0.md) | Anyone updating | What changed, and what it does to existing levels |
| [Update instructions](UPDATE_INSTRUCTIONS.txt) | Anyone updating | How to change versions without losing work |
| [ASSETS.md](ASSETS.md) | Everyone | Who owns what, and what you may share |
| [Maintainer notes](Docs/WORKSPACE.md) | Kit maintainers | Course background and release steps |
| [Build and test instructions](Tools/EditorScripts/README.md) | Kit maintainers | Editor scripts, tests and rebuilding the plugin |

## License and credits

Made by Tim Lindsey for GAME 356 at SCAD.

- **The plugin, kit Blueprints, examples level and guides** are Tim's original work, under the [MIT license](LICENSE). You can use, change and share them if you keep the license notice.
- **The mannequins, animations, prototype shapes and combat template** belong to Epic Games. They're covered by the Unreal Engine license, not MIT, and can only be used with Unreal Engine.

[ASSETS.md](ASSETS.md) lists which files are which. Read it before you share the kit or anything made from it.
