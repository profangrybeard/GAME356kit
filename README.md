# GAME356 Kit

A level design kit for Unreal Engine 5.8, made for SCAD's GAME 356, Applied Principles: Game Design. It gives you working doors, levers, traps, puzzles, dialogue and enemies, so you can spend your time designing a level instead of programming one.

You drag pieces into a level and set them up in the Details panel. There's no code to write or compile.

**Current version:** 2.0.0 ([release notes](Docs/Release_Notes_v2.0.0.md))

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
6. [Turn a quest into a level](#turn-a-quest-into-a-level)
7. [Design ideas, and how to build them](#design-ideas-and-how-to-build-them)
8. [Learn on your own](#learn-on-your-own)
9. [Teach with this kit](#teach-with-this-kit)
10. [Add your own art](#add-your-own-art)
11. [When something goes wrong](#when-something-goes-wrong)
12. [All the guides](#all-the-guides)
13. [License and credits](#license-and-credits)

## Get it running

**You need**

- A Windows PC that runs Unreal Engine 5.8. The plugin is built for Windows only.
- Unreal Engine **5.8**, installed from the Epic Games Launcher. Other versions won't open the kit properly.
- Basic Unreal skills: moving around the viewport, and placing, moving and scaling actors. If those are new to you, do one of Epic's beginner tutorials first.

**Install it**

1. Get the kit as a ZIP. If someone gave you the ZIP, or posted it on your course site, use that. If you have access on GitHub, choose **Code**, then **Download ZIP**. You don't need Git.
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
Docs/             Guides and the assignment briefs
Tools/            For kit maintainers
```

Updates replace everything except `_StudentWork`, so changes made anywhere else are lost. To change a kit Blueprint, right-click it, choose **Duplicate**, move the copy to your folder and edit the copy.

## Tour the examples

`Lvl_Examples` has 14 rooms, one per feature. (A second level, `Lvl_ExampleQuest`, puts them together: see [Turn a quest into a level](#turn-a-quest-into-a-level).) Each room has a sign that tells you what to try and which settings make it work. Walk through it before you build anything.

| Room | Shows you |
|---|---|
| 1. Doors | Opening direction, closing by itself, double doors |
| 2. Locked Door | A door that needs a matching key |
| 3. Lever and Door | A lever that opens a door, and one that still needs the key |
| 4. Buttons | A button that pops back, and one that stays on |
| 5. Torches | One torch that lights four others |
| 6. Traps | An instant trap, one with a warning delay, one that burns over time, and disarming them |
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
| Encounter | The fight started. A Quest waits until it's won |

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
| `BP_SpikeTrap` | Danger the player can read and avoid. It hits again each time it resets | Damage, Trigger Delay, Reset Delay |
| `BP_FireTrap` | Damage over time: a little, again and again | Damage, Damage Interval, Linger Time |
| `BP_Key` | Opening locked doors | Key Tag, Item Name |
| `BP_Gem` | Things to collect and count | Item Tag, Quantity |
| `BP_Note` | Notes, books and signs | Title, Body Text |
| `BP_TalkingNPC` | Conversations with choices | On its Dialogue Component: Speaker Name, Body Text, Choices |
| InteractableTriggerVolume | Reacting when someone walks in | Activation Mode, Activation Delay |
| InteractableSequenceGate | Puzzles with several parts | Sequence Mode, Required Interactables |
| `BP_Enemy_Melee` | An enemy that patrols, chases and attacks | Melee Damage, Chase Speed, Patrol Path |
| PatrolPath | The route an enemy walks | Loop Path. Add Scene Components as waypoints |
| Quest | Stages, objectives and branches | Stages. In each one: Objective, Finished By |
| EncounterTrigger | A fight the player walks into | Enemy Class, Enemy Count, Seal Linked Doors |

There are also a few pieces from Epic's templates, such as a jump pad, a training dummy and a second enemy, `BP_CombatEnemy`. **Use `BP_Enemy_Melee` for your levels.** Patrol paths and encounters work only with it and other enemies based on EnemyCharacterBase.

[CLAUDE.md](CLAUDE.md) explains every system in full. It's written for AI assistants and for people.

## Turn a quest into a level

In the course, you design a quest as numbered stages, each with an objective, a place and a journal entry. The kit's **Quest** works the same way. You list your stages, pick what finishes each one, and the current objective shows on screen by itself.

**See one first.** Open `Content/_Kit/Levels/Lvl_ExampleQuest` and play it twice, once by each route. Then stop, and select `Quest_WardensLetter` in the Outliner to see how it's set up.

**Make your own**

1. Build the level first: the characters, doors, keys and fights your quest needs.
2. From **GAME356: Quest, Dialogue & Inventory**, place a **Quest** anywhere in the level. Type its **Quest Name**.
3. Under **Stages**, add one entry per stage. Type the **Stage** number (10, 20, 30), the **Objective** and the **Journal Entry**.
4. Under **Finished By**, pick the **Interactable** that finishes the stage. Leave **Go To Stage** empty: the quest goes to the next number.
5. Press Play and do what the objective says.

**What finishes a stage**

| The player has to | Pick |
|---|---|
| Collect something | The key or gem |
| Use a lever or button, read a note, open a door | That object |
| Reach a place | A trigger volume |
| Talk to someone | The character. Walking away before the end doesn't count |
| Win a fight | The encounter trigger. It counts when every enemy is gone |
| Do several things | A sequence gate that has them all in Required Interactables |
| Pick a certain answer | Leave Interactable empty. Type the same word in **Flag** here and in the choice's **Flag To Set** |

**The branch.** Say Tom offers two ways at stage 30:

1. Give each of Tom's choices its own **Flag To Set**, such as `QuietWay` and `GuardsWay`.
2. Number the two routes `40A` and `40B`.
3. In stage 30, add two entries to **Finished By**. One has Flag `QuietWay` and Go To Stage `40A`. The other has `GuardsWay` and `40B`.

After that, 40A goes to 50A if there is one, or to 50, where both routes meet again.

**When a stage starts,** it can also change the level:

- **Turn On** opens doors, lights torches and starts fights. **Turn Off** does the opposite.
- **Show** makes something appear. It's hidden until then. Use it to bring in a character later in the quest.
- **Hide** makes something disappear.

**Voice lines.** Put a sound in a character's **Interact Sound**. It plays when the conversation opens. Each character has one page of text and one sound, so to give someone a second line later, place another copy of them and bring it in with **Show**.

### Test it quickly

While playing, press **~** to open the console and type one of these:

| Command | What it does |
|---|---|
| `kit.Quest` | Lists the stages, where the quest is, and any mistakes in its setup |
| `kit.Stage 30A` | Jumps to a stage. The ones in between are skipped |
| `kit.Next` | Finishes the current stage |
| `kit.Reset` | Starts the quest again |
| `kit.God` | You take no damage. Type it again to turn it off |
| `kit.KillAll` | Kills every enemy |

If an orange message about setup problems appears when you press Play, `kit.Quest` tells you what they are. Before you hand anything in, play every route from start to finish without these commands.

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

### Try it: two kinds of danger

A spike and a fire can do the same total damage and feel completely different. Put a `BP_SpikeTrap` and a `BP_FireTrap` side by side and compare them.

| | Single hit (spikes) | Damage over time (fire) |
|---|---|---|
| What it asks | "Can you time this?" | "Is it worth crossing?" |
| A mistake costs | One big, clear hit | More the longer you hesitate |
| Settings to change | Damage, Trigger Delay, Reset Delay | Damage, Damage Interval, Linger Time |

To compare them fairly, work out **damage per second**. For the fire, divide Damage by Damage Interval: 4 every 0.5 seconds is 8 per second. For the spikes, divide Damage by the time between strikes: Reset Delay plus Trigger Delay, plus about half a second for the spikes to go down.

Then change only **Linger Time**. At 0, the fire is a place to avoid. At 3, it's something that follows the player out, and escaping it is no longer enough.

## Learn on your own

You can follow the same path as the class without a teacher. Finish each step before you start the next.

1. **Play the examples.** Visit all 14 rooms. For each one, write down one way you could use it in a level.
2. **Plan a quest, backwards.** Decide how it ends, then work out what the player must find or do to get there. Give it 3 to 6 stages and one choice that changes the route. Draw it as a flow chart.
3. **Draw it on paper.** Make a top-down map. Mark the path, the doors and keys, the fights, and what the player sees from each doorway. Changing paper is much quicker than changing a level.
4. **Cut it down.** Keep only the stages and spaces the quest can't work without. A short quest that's finished teaches you more than a long one that isn't.
5. **Block it out.** Use plain shapes, and play it often. Don't add detail until the space feels right.
6. **Light it.** Do this early, because light changes how a space feels.
7. **Add the systems.** Doors, puzzles, traps and fights. Test each one as you add it.
8. **Tell the story.** Place objects that show what happened there. Remove any that don't help the story or guide the player.
9. **Watch people play.** Ask two or three people to try it, and say nothing while they play. Fix the biggest problem, then ask someone new.
10. **Write it up.** Note what worked, what you cut and what you'd do differently.

**Check your own work.** These questions are based on the course's goals:

- Can a new player tell where to go without being told?
- Is there a shortcut back that feels satisfying to open?
- If you turned off half the lights, would you lose information, or only brightness?
- Can someone tell you what happened in each room from its objects alone?
- Can someone reach every ending with no help from you?
- Can the player see each trap coming before it hits?
- Do the fights use the space, or could they happen anywhere?
- Did you cut enough to finish what was left?

The [assignment briefs](Docs/GAME356_Assignment_Briefs.md) go into more detail and include full rubrics. Quest Foundations and Quest Design Package cover steps 2 to 4, and the three gates cover the rest. Skip the instructions for handing work in. The class builds in teams of two, so give yourself more time or a smaller quest.

**To see how professionals do it,** look up these talks from the Game Developers Conference:

- [Fallout 4's Modular Level Design](https://gdcvault.com/play/1023202/-Fallout-4-s-Modular), Joel Burgess and Nathan Purkeypile, 2016
- [An Approach to Holistic Level Design](https://gdcvault.com/play/1024301/), Steve Lee, 2017
- [Invisible Intuition: Blockmesh and Lighting Tips to Guide Players and Set the Mood](https://gdcvault.com/play/1025179/Level-Design-Workshop-Invisible-Intuition), David Shaver and Robert Yang, 2018

Some GDC Vault videos need a subscription.

## Teach with this kit

### How the course is built

The course runs for 20 sessions, two a week for 10 weeks. Students spend four weeks designing a quest on paper, five building it in Unreal, and one shipping it. They design alone, pitch, then build in teams of two: a **designer**, who owns the quest, its characters and its dialogue, and a **level designer**, who owns the space and its art.

| Brief | What students make | Type | Points | Due |
|---|---|---|---|---|
| Quest Foundations | A quest written backwards from its ending: beat sheet, stages, flow diagram | Individual | 15 | Session 4 |
| Quest Design Package | A design document, characters and dialogue, a paper map and a pitch | Individual | 25 | Session 8 |
| Playable Blockout Gate | The quest playable to every ending in plain shapes, with first lighting | Team | 20 | Session 12 |
| Content Complete Gate | Final art, traps, characters and every line of dialogue in | Team | 20 | Session 16 |
| Ship | Relit, voiced, tested by another team, fixed and presented | Team | 20 | Session 20 |

**[All five briefs](Docs/GAME356_Assignment_Briefs.md)** are in this repo, with their timelines and full rubrics. Slides, lecture notes and sample student work are not.

### Session by session

| Session | In class | Kit |
|---|---|---|
| 1 | How a quest gets built | |
| 2 | Quests written backwards | |
| 3 | Stages, objectives and branching | |
| 4 | Consequence and fail states | |
| 5 | Characters and dialogue | |
| 6 | The quest as a space, and the paper map | |
| 7 | The quest design document | Play `Lvl_ExampleQuest` together, and look at how its Quest is set up |
| 8 | Pitch day. Teams form | |
| 9 | Team launch. Blocking starts | Everyone installs the kit and makes a first level |
| 10 | Blocking and quest wiring | [Turn a quest into a level](#turn-a-quest-into-a-level) |
| 11 | Lighting and wiring | Rooms 5 and 12, and [the test commands](#test-it-quickly) |
| 12 | **Playable Blockout Gate:** an outside player, in silence | |
| 13 | Swap plain shapes for a tileset | [Add your own art](#add-your-own-art) |
| 14 | Traps and special interactions | Rooms 6 and 14, and [two kinds of danger](#try-it-two-kinds-of-danger) |
| 15 | Work session and desk crits | |
| 16 | **Content Complete Gate** | |
| 17 | Relighting over final art | |
| 18 | Test day: every team plays another team's quest | |
| 19 | Voice, effects and feedback | |
| 20 | **Ship and present** | |

The three team gates all test the same thing: can someone who has never seen the quest finish it without help? That's why teams wire the whole quest in plain shapes before any art goes in.

### Before the term starts

- [ ] Install Unreal Engine 5.8 and open the kit on a **classroom computer**, not only your own. Confirm that `Lvl_Examples` plays.
- [ ] Get IT to install that exact version if it isn't there. It's the most likely thing to cost you a class.
- [ ] Copy the briefs into your own course site. Add your dates, and change the hand-in rules to suit your school.
- [ ] Pick a setting. The briefs use Malifaux, a tabletop game world by Wyrd Games. Tim's [Malifaux reference site](https://profangrybeard.github.io/Malifaux4eDB/) helps students learn it, or you can swap in another world. This course is unofficial fan work, not made or endorsed by Wyrd Games.
- [ ] Read the AI policy near the top of [CLAUDE.md](CLAUDE.md), and replace it with your own if you teach this differently. AI assistants that students point at the project are told to follow what it says.
- [ ] Decide how students get the kit. Post the ZIP on your course site, invite them on GitHub, or do both. Make the ZIP from a fresh download, not from a project you've been working in.
- [ ] Have students add the Medieval Dungeon pack to their own Fab library before session 13. See [Add your own art](#add-your-own-art).
- [ ] Do [Build your first level](#build-your-first-level) yourself. It covers most of the questions you'll get.
- [ ] Read [ASSETS.md](ASSETS.md). Everyone you share the kit with needs their own Unreal Engine license, which they accept when they install it.

### The first class with the kit

1. Everyone downloads the kit, extracts it to a short path and opens `Lvl_Examples`. Allow extra time for the first launch.
2. Students explore the rooms in pairs and pick three features they want to use.
3. Everyone makes their own folder and a level with the right game mode. Check these two before anyone builds.
4. Together, do steps 2 to 4 of [Build your first level](#build-your-first-level).
5. Leave the fight for a later session. It needs a NavMesh, which is easier to explain once students have a space of their own.

### During the term

- **Backups:** students should copy their `_StudentWork` folder somewhere safe after every session.
- **Working in pairs:** have each person work in their own sublevel, so nobody overwrites anyone. Test how your school's shared drive handles this before session 9.
- **Kit updates:** try not to update once teams have started building. If you have to, send students to [UPDATE_INSTRUCTIONS.txt](UPDATE_INSTRUCTIONS.txt), and test it on one student's level first.
- **Collecting work:** the simplest hand-in is the student's folder from `_StudentWork`. Copy it into a clean kit of the same version to play it. If they used art from Fab, you need that too.
- **Questions about settings:** point students to the matching room in `Lvl_Examples`. The sign usually has the answer.

### Fitting it to your class

- **Working alone:** cut the quest to three stages, and let each student take both roles.
- **No fantasy theme needed.** The kit's art is plain. A door can be an airlock, and a key can be a keycard.
- **Shorter course:** have students draw a one-page map of a three-stage quest, then go straight to the Playable Blockout Gate.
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
| The quest doesn't move on | Type `kit.Quest` in the console (~) while playing. It shows the current stage and any setup mistakes |
| A puzzle never finishes | Check that every lever is in the gate's Required Interactables |
| Your own Blueprint can't be used in play | Its mesh needs collision that blocks Visibility |
| Walls or floors are missing after an update | Your level uses the old dungeon tiles. See [UPDATE_INSTRUCTIONS.txt](UPDATE_INSTRUCTIONS.txt) |
| Your changes vanished after an update | They were outside `_StudentWork` |
| Unreal says a path is too long | Move the project closer to the drive root and use shorter names |

Still stuck? Find the example room that does what you want, and compare its settings with yours one at a time. Known issues are listed in the [release notes](Docs/Release_Notes_v2.0.0.md#known-issues).

The guides sometimes say to ask your professor. If you don't have one, start with that comparison.

## All the guides

| Guide | For | What's in it |
|---|---|---|
| [Setup guide](Docs/GAME356_Kit_Setup_Guide.md) | Everyone | Interactables, combat, inventory and updating, step by step |
| [Combat and dialogue guide](Docs/INTEGRATION_GUIDE.md) | Everyone | Enemies, patrols, encounters and conversations in detail |
| [CLAUDE.md](CLAUDE.md) | Everyone, and AI assistants | How every system works |
| [Assignment briefs](Docs/GAME356_Assignment_Briefs.md) | Students and professors | The five graded briefs, with timelines and rubrics |
| [Winter 2026 level brief](Docs/GAME356_Assignment3_Brief.md) | Professors | An older, solo version of the level-building assignment, with a lighting and storytelling rubric |
| [Release notes](Docs/Release_Notes_v2.0.0.md) | Anyone updating | What changed, and what it does to existing levels |
| [Update instructions](UPDATE_INSTRUCTIONS.txt) | Anyone updating | How to change versions without losing work |
| [ASSETS.md](ASSETS.md) | Everyone | Who owns what, and what you may share |
| [Maintainer notes](Docs/WORKSPACE.md) | Kit maintainers | Course background and release steps |
| [Build and test instructions](Tools/EditorScripts/README.md) | Kit maintainers | Editor scripts, tests and rebuilding the plugin |

## License and credits

Made by Tim Lindsey for GAME 356 at SCAD.

- **The plugin, kit Blueprints, examples level and guides** are Tim's original work, under the [MIT license](LICENSE). You can use, change and share them if you keep the license notice.
- **The mannequins, animations, prototype shapes and combat template** belong to Epic Games. They're covered by the Unreal Engine license, not MIT, and can only be used with Unreal Engine.

Anyone with Unreal Engine may use this kit, in a class or on their own. [ASSETS.md](ASSETS.md) lists which files are whose, and what that means if you share it.
