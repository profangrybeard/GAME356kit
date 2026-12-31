# Play-mode checklist, v2.0.0

Checks the fixes that pass their automated tests but haven't been seen working in Play mode, plus the questions only Play mode can answer. Updated for the ready-made Blueprints (A1). IDs match `Kit_Audit_v1.7.0.md`.

Tick a box when you see the expected result. If you see something else, leave it empty and write what happened next to it.

Do the setup first. After that, the stations can be done in any order.

## Setup

**Level**

- [ ] Make a new level in your own `_StudentWork` folder with a floor and a Player Start.
- [ ] In World Settings, set GameMode Override to `BP_GAME356_GameMode`. Turn on Enable World Bounds Checks and set Kill Z to `-1000`.
- [ ] Add a NavMeshBoundsVolume over the floor. Press P: the floor should turn green.

**Interactables**

Drag them in from the GAME356 categories in the Place Actors panel: `BP_Lever`, `BP_Button`, `BP_Torch`, `BP_SpikeTrap`, `BP_Key`, `BP_Gem`, `BP_Note` and `BP_TalkingNPC`. For doors, use `doorMetal`. There's nothing to build.

**Level Blueprint keys**

- [ ] **T**: Get Player Pawn, Get Component by Class (InventoryComponent), Spawn Item. Item Tag `Gem`, location 200 units in front of the player.
- [ ] **Y**: same component, Get Item Count (`Gem`), Print String.
- [ ] **H**: Get Player Pawn, Get Component by Class (HealthComponent), print Current Health.

"Link A to B" below means: select A and add B to its Linked Interactables.

## Station G: The examples level

Open `_Kit/Levels/Lvl_Examples` and press Play. An automated test has already played every room, so this is about how it feels.

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | Gallery | Walk the hall and read a few signs. | Titles and signs are easy to read, and each room does what its sign says. |
| [ ] | B22 | Tap E on a lever ten times, some quick and some slow. | It flips exactly once per press. |
| [ ] | B23 | Fight in room 14. | **Question:** each hit now costs half what it used to. Is the fight still hard enough? ____ |
| [ ] | Gallery | Copy room 3's actors into your own level. | The lever still opens its door. |

## Station Q: Quests

Open `_Kit/Levels/Lvl_ExampleQuest`. Automated tests have played both routes, so this is about how it feels.

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | Quest | Play it by the quiet way, then again by the guards. | The objective changes as you go, and both routes end in "Quest complete". |
| [ ] | Quest | Read the journal text as each stage starts. | **Question:** does it stay long enough, and is it large enough? ____ |
| [ ] | Quest | Press ~ and try `kit.Quest`, `kit.Stage 40B` and `kit.God`. | Each prints an answer, and the quest jumps to the guards. |
| [ ] | Quest | Place a Quest in your own level. Set up two stages from the README alone. | **Question:** was anything unclear? ____ |
| [ ] | VO | Put any sound in `BP_TalkingNPC`'s Interact Sound. Talk to it. | The sound plays as the text appears. |

## Station 0: The ready-made Blueprints

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | A1 | Look through the GAME356 categories in Place Actors. | The eight Blueprints are listed. Plain Lever, Door, Dialogue and the like are gone. |
| [ ] | A1 | Place `BP_Lever` and `BP_Button` (on a wall). Use each twice. | The handle swings and swings back. The cap presses in and comes back out. |
| [ ] | A1 | Place `BP_Torch`. Use it twice. | The flame and light go out together, then come back. |
| [ ] | A1 | Place `BP_SpikeTrap`. Walk onto it. | The spikes come up, you take damage, and they go down about 3 seconds later. |
| [ ] | A1 | Look at the plate, then at the post beside it. | "Disarm" shows only at the post. |
| [ ] | A1 | Collect `BP_Key` and `BP_Gem`. | Each shows a "Pick Up" prompt, then disappears. |
| [ ] | B21 | Put a lever inside a large trigger volume. Aim at it from outside, then from inside. | The "Pull Lever" prompt shows both times. |
| [ ] | A1 | **Question:** are the sizes and heights comfortable next to the player? | ____ |

## Station 0b: Notes and dialogue

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | A2 | Read `BP_Note`. Walk around it, look away and press E. | The text shows, you can still move, and E closes it. |
| [ ] | A2 | Read it again and walk away. | It closes after a few steps. |
| [ ] | A2 | Talk to `BP_TalkingNPC`. Try the mouse, then keys 1 and 2, then E. | Each closes the panel. You can move and look around straight away. |
| [ ] | A2 | Hold W while you press E to talk, then let go. Leave the conversation. | The character stands still and doesn't keep walking afterwards. |
| [ ] | A2 | Link one of its choices to a door. Pick that choice. | The door opens. |
| [ ] | A2 | Talk while a `BP_Enemy_Melee` is chasing you. | The first hit closes the panel and you can fight. |
| [ ] | A2 | Same with a `BP_CombatEnemy`. | **Question:** does its hit close the panel too? ____ |
| [ ] | A2 | Press Escape during a conversation. | **Question:** does it close the panel, or stop Play? ____ |
| [ ] | A2 | **Question:** are the text size and panel position comfortable? | ____ |

## Station 1: Levers and doors

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | A6 | Link a lever to a door. Pull the lever, then close the door by hand. | The lever moves back to off by itself. |
| [ ] | A6 | Pull the lever once more. | The door opens on that first pull. |
| [ ] | A4 | Make a child of `doorMetal` with Event On State Changed and a Print String. Link a lever to it and pull. | The text prints and the door still opens. |
| [ ] | B10 | Place a door with Is Active ticked. Press Play. | **Question:** does it look open or closed? ____ |

## Station 2: Sequence gates

Place an InteractableSequenceGate. Add the inputs to Required Interactables and link the gate to a door.

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | B4 | Three levers, Ordered Sequence. Pull 1, then 3. | Lever 3 moves, then both drop back after about a second. |
| [ ] | B4 | Pull 1, 2, 3. | The door opens. |
| [ ] | B4 | Lower lever 2. | The door closes and the other two levers drop. |
| [ ] | B5 | Three buttons with Is Momentary on, Ordered Sequence. Press 1, 2, 3. | The door opens and stays open after the last button pops up. |
| [ ] | B6 | Two lights with Is Lit on, All Active. Press Play. | The door opens straight away. |
| [ ] | B6 | Put one light out. | The door closes. |
| [ ] | B19 | Three keys, All Active. Collect two. Wait 3 seconds, open the console with `~` and run `obj gc`. Collect the third. | The door opens. |

`obj gc` makes Unreal clear destroyed actors now. Otherwise it can take about a minute.

## Station 3: Trigger volumes

Place an InteractableTriggerVolume, make it larger than the player, tick Show Volume in Game, and link it to a door. Set Activation Delay to `2` for the B7 rows.

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | B7 | While Inside Only. Step in and out within a second. | Nothing happens. |
| [ ] | B7 | Step in and stay, then leave. | The door opens after 2 seconds and closes when you leave. |
| [ ] | B7 | Enter / Exit. Step in and out within a second. | After 2 seconds the door opens, then closes about a second later. |
| [ ] | B14 | Activation Delay `0`, Propagate Interaction to Linked on. Set the door to Locked with Required Key Tag `Iron`. Walk in without the key. | The door stays shut. |
| [ ] | B14 | Place a `BP_Key` with Key Tag `Iron`. Collect it, then walk in again. | The door opens, away from you. |

## Station 4: Traps

Use `BP_SpikeTrap`. Press **H** to read your health.

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | B8 | Trigger Delay `1.5`. Step in and straight back out. | No damage. |
| [ ] | B8 | Step in and stay until it fires. | 25 damage, once. |
| [ ] | B17 | Trigger Delay `4`. Step in, then disarm it at the post before it fires. | No damage. The prompt changes to "Arm". |
| [ ] | B17 | Wait 10 seconds and step in again. | Nothing: it's still disarmed. |
| [ ] | B17 | Trigger Delay `0`, Reset Delay `6`. Let it hit you, then disarm it before it resets. Wait 10 seconds and step in. | Nothing: the reset didn't arm it. |
| [ ] | B18 | Trigger Delay `0`, Reset Delay `2`. Step in and stand still for 10 seconds. | The spikes go down and strike you again, about every 2.6 seconds. |
| [ ] | DOT | Stand in a `BP_FireTrap`, then step out. | Small hits twice a second, then about 2 more seconds of burning. |
| [ ] | DOT | Same trap. | **Question:** does the character stagger or jerk with each small hit? ____ |
| [ ] | DOT | Disarm it at the post. | The flames go out, and walking on it is safe. |

## Station 5: Lights

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | B11 | Select a light in the editor. | Is Active is greyed out. |
| [ ] | B11 | Link a light with Is Lit on to one with it off. Press Play. | Both start lit. |
| [ ] | B11 | Turn Is Reusable off. Use the light twice. | It changes once. After that there's no prompt. |
| [ ] | B20 | Set an Activate Sound and a Deactivate Sound. Leave Interact Sound empty. Toggle the light. | You hear the matching sound each time. |
| [ ] | B20 | Turn Can Toggle off and look at the light. | No prompt. |

## Station 6: Pickups and inventory

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | B9 | `BP_Key` with Destroy on Pickup off. Collect it. | The key and its prompt disappear. |
| [ ] | B2 | `BP_Gem` with Quantity `3`. Collect it and press **Y**. | 3 |
| [ ] | B2 | Press **T** to drop one, then **Y**. | 2. The dropped item's prompt says "Pick Up Gem". |
| [ ] | B2 | Collect the dropped item and press **Y**. | 3 |

## Station 7: Encounters

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | B3 | Place an EncounterTrigger in the air just past the edge of the floor. Set Enemy Class to `BP_Enemy_Melee` and Enemy Count to `2`. Make Trigger Extent large enough to reach the floor. Link it to an open door. Walk in. | The door closes and is barred. The enemies fall. A few seconds later the door can be opened again. |
| [ ] | C1 | Place an EncounterTrigger and add two Scene Components to it. Leave Spawn Points empty. | Enemies appear at the two components. |

## Station 8: Enemies and patrols

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | C1 | Place a PatrolPath and add four Scene Components, spread out. Leave Patrol Points empty. | Green lines join them in name order. |
| [ ] | B12 | Place a second path the same way. Move the first one. | Both paths keep their green lines. |
| [ ] | B12 | Delete one path. | Only its lines disappear. |
| [ ] | B1 | Turn Loop Path off. Assign the path to a `BP_Enemy_Melee` and stay out of its sight. | It walks to the last waypoint and all the way back to the first. |
| [ ] | B1 | Assign the same path to a second enemy placed at the other end. | Both walk the full path without affecting each other. |
| [ ] | B13 | Let an enemy see you and run in a wide circle. | **Question:** does the chase look smooth, or does it stutter? ____ |

## Station 9: Reach and combat

| | ID | Do this | You should see |
|---|---|---|---|
| [ ] | C2 | Walk toward a lever until its prompt appears. Try it with the camera level, then looking down. | **Question:** is the reach comfortable, or do you have to stand too close? ____ |
| [ ] | C3 | Place a `BP_CombatEnemy` and let it hit you. Press **H** before and after. | **Question:** does your health go down? ____ |

## What I need back

- Any row that didn't match, with what happened instead.
- Answers to the questions: B10, B13, C2, C3, B23, the sizes question in station 0 and the three questions in station 0b.

Don't commit the test level. It's only for this check.
