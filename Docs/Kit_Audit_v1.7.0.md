# GAME356 Kit v1.7.0 Audit

Date: 2026-11-19. Engine: UE 5.8.4. Test copy: `C:\SCAD\Projects\GAME365kit_test`.

Written for Tim and for future Claude sessions picking up the "test every feature and build examples" work. Status column gets updated as items are fixed or verified.

## How this audit was done

- Read all of the GAME356Core runtime and editor C++ (about 6,000 lines), the docs, and the launch log from the first 5.8.4 open.
- Checked Blueprint parent classes by scanning the `.uasset` files for class references.
- Nothing was run in PIE yet. Items marked **Needs PIE** are reasoned from the code, not seen happening.

The launch log is clean: the plugin and editor module loaded, no Blueprint path warnings. Two small warnings:
- `InteractableBase_Prop`: inherited component `DefaultSceneRoot` not found for `SM_Statue_Hooded`.
- `MedievalDungeon/Maps/Demonstration` has no BuiltData (lighting never built). It is the startup map.

## What exists today

| Area | C++ class | Kit Blueprint example | UI for it |
|---|---|---|---|
| Door | InteractableDoor | DoorBase, doorMetal, doorWooden_left/right | n/a |
| Lever | InteractableLever | none | n/a |
| Button | InteractableButton | none | n/a |
| Light | InteractableLight | `lightBase_test` only | n/a |
| Trap | InteractableTrap | none | n/a |
| Key pickup | InteractablePickup | none | none |
| Readable | InteractableReadable | BP_Note | built in |
| Dialogue | InteractableDialogue + DialogueComponent | BP_TalkingNPC | built in |
| Inventory item | InteractableInventoryItem + InventoryComponent | none | none |
| Trigger volume | InteractableTriggerVolume | none (works raw) | n/a |
| Sequence gate | InteractableSequenceGate | none (works raw) | n/a |
| Encounter | EncounterTrigger | none (works raw) | n/a |
| Enemy | EnemyCharacterBase | BP_Enemy_Melee | UI_LifeBar? |
| Player | PlayerCharacterBase | BP_CombatCharacter (via BP_GAME356_GameMode → BP_CombatGameMode) | UI_reticle (InteractionWidget) |

Also shipped: the UE Combat Variant template's own enemy (`BP_CombatEnemy`, StateTree + EQS, parent is plain `Character`), its spawner and activation volume (`BPI_Activatable`). That is a second, separate enemy and encounter system sitting next to the plugin's. Test assets (`DoorBase_test`, `InteractableBase_test`, `Interactable_test`, `lightBase_test`) ship inside `_Kit`.

The Setup Guide says "drag any Blueprint into your level (doors, levers, buttons, lights, traps)" from `_Kit/Blueprints`. Only doors exist there.

## Findings, most serious first

### A. Things the docs promise that the code doesn't do

| # | Finding | Where | Status |
|---|---|---|---|
| A1 | **Raw C++ classes in the Place Actors panel have no mesh and no blocking collision.** Door, Lever, Button, Light, Pickup, Readable, Dialogue, InventoryItem and EnemyCharacterBase drop in as invisible actors. The interaction trace (Visibility channel) can't hit them, so the player can't use them. The "drag a plugin actor in, configure, done" workflow only works for TriggerVolume, SequenceGate, Trap (overlap only) and EncounterTrigger. | `GAME356CoreEditor.cpp:99-136` | **Fixed** (2.0.0). New `BP_Lever`, `BP_Button`, `BP_Torch`, `BP_SpikeTrap`, `BP_Key` and `BP_Gem` replace the meshless classes in the panel. DoorBase (no mesh either), the plain door, EnemyCharacterBase, Readable and Dialogue are no longer listed. The plugin now moves parts tagged `Moving` and shows parts tagged `LitOnly` while a light is on, so no Event Graph is needed; untagged Blueprints behave as before. The Blueprints use only engine shapes and are built by `Tools/EditorScripts/build_interactable_bps.py`. Tests: `GAME356.Parts.*` (4), `GAME356.Content.ReadyMadeInteractablesWork`, `InteractionTraceHitsReadyMadeInteractables` and `PanelItemsAreUsable`, all proven to fail with the old code. Needs PIE check. |
| A2 | **Dialogue and Readable have no UI.** `OnDialogueOpened` and `OnReadableOpened` are Blueprint events with nothing listening in the kit. A placed InteractableDialogue freezes the player (movement disabled by default), shows nothing, and choices can never be picked because only a UI calls `SelectChoice`. Pressing interact again cancels it. | `DialogueComponent.cpp:38-48`, `InteractableReadable.cpp:39-55` | **Fixed** (2.0.0): the plugin shows a text panel for every note and dialogue, with nothing to set up. Dialogue takes the mouse and keyboard: click a choice or press 1 to 9, and Interact leaves. Notes leave the player in control and close with Interact or by walking away. `TextPanelSubsystem` allows one at a time and always gives control back: after a hit, a death, or the note, speaker or player being destroyed. Show Built In Panel turns it off for a custom UI. New `BP_Note` and `BP_TalkingNPC`, both in Place Actors. **Also fixed:** a disabled dialogue could be used; a dialogue with no choices never counted as completed; opening one in mid-air left the player hanging, and closing always forced walking; a note's custom Interaction Prompt was replaced by "Read" after one use; Is Reusable off did nothing on notes. Tests `GAME356.TextPanel.*`, `GAME356.Dialogue.*` and `GAME356.Readable.OpensAndCloses`, proven to fail with the old behavior. One of them plays the kit's player character with simulated keys and mouse. Needs a PIE look. |
| A3 | **Doors never report their state.** Door open/close sets `bIsActive` directly at the end of the animation. It never calls `SetActive`, so `OnStateChanged`, `OnActiveStateChanged` and linking never fire. A SequenceGate watching doors never updates, and a door's own LinkedInteractables never react. | `InteractableDoor.cpp:411, 429` | **Fixed** (2.0.0): a door reports through `SetActive` when it's **fully** open or **fully** closed, not while moving. It forces the report even if a mirror-mode master already set the flag, because the physical state is the truth. Doors are the first interactable whose state changes after a delay, so the old same-call recursion guard couldn't stop a lever↔door pair (both propagating) from toggling each other. New `LinkMaster` in `InteractableBase`: an interactable doesn't propagate back to the master that drove it, and a direct player interaction clears it. Tests `GAME356.Door.ReportsStateToSequenceGate`, `GAME356.Door.UpdatesLinkedInteractables` and `GAME356.Linking.MutualPropagateDoesNotLoop` pass. Each was confirmed to fail without its fix. Verified in PIE by Tim (2026-11-19) with a door that propagates to a second door. |
| A4 | **Encounter "locks doors on start, unlocks on clear" doesn't work with InteractableDoor.** The encounter calls `SetActive(true/false)`. In default link mode the door's `bIsActive` flips but the door doesn't move or lock (Door doesn't override OnStateChanged). With `bPropagateInteractionToLinked`, the door *toggles*: an open door closes at start (good), but a closed door **opens** at start, and nothing ever sets LockType. There's also no "activate linked on clear" option, so "kill everyone, then the door opens" needs Blueprint. **Needs PIE**, in case DoorBase's Blueprint handles this itself. | `EncounterTrigger.cpp:90-93, 182-185` | **Fixed** (2.0.0): a door treats "on" as open. Anything linked in default mode (lever, sequence gate, dialogue choice, Blueprint SetActive) opens or closes it, bypassing Locked/Barred (not Decorative); a blocked close retries until the doorway is clear (`CloseWhenClear`). Encounters skip doors in on/off linking (`ShouldSyncLinked`) and instead get **Seal Linked Doors** (default on: close + bar at start, restore each lock on clear) and **Open Linked Doors On Clear** (default off). Tests: `GAME356.Encounter.SealsAndReleasesDoors`, `GAME356.Door.CloseWaitsForClearDoorway`, proven to fail with the fix disabled. Verified in PIE by Tim (2026-11-20). |
| A5 | **Dialogue choice → door doesn't open the door.** A choice's LinkedInteractable gets `SetActive`, which only state-syncs (see A4). "Choose to open the gate" fails silently with a door. | `DialogueComponent.cpp:77-80` | **Fixed** by the A4 door rule: SetActive on a door opens/closes it, and the choice passes the player along so the door swings away from them. Test: `GAME356.Door.SetActiveOpensAndCloses`. Verified in PIE by Tim (2026-11-20). |
| A6 | **CLAUDE.md says a lever "operates a door" with propagate ticked.** True, but it's a toggle relay, not a state mirror. If the player also opens the door directly, or flips the lever inside the door's 0.3 s cooldown, the lever and door end up out of sync for good (lever up, door shut). | `InteractableBase.cpp:114-121`, `InteractableDoor.cpp:208-214` | **Fixed** by the A4 door rule: link a lever to a door in default mode (propagate off) and the door mirrors the lever, so they can't drift apart. Propagate mode is unchanged (still a toggle relay) for key-checking setups. CLAUDE.md updated. Test: `GAME356.Door.FollowsLinkedLever`. **Follow-up (2026-12-28 review):** they could still drift when the door moved some other way (closed by hand, Auto Close, encounter seal), leaving a lever pull that did nothing. Levers now listen to their linked doors and move to match when a door finishes (`bFollowLinkedDoors`, default on, mirror mode only); the lever's other links follow. Test `GAME356.Door.LeverFollowsDoorUsedByHand`. Needs PIE check. |

### B. Logic bugs

| # | Finding | Where | Status |
|---|---|---|---|
| B1 | **Ping-pong patrol bounces between the last two waypoints forever.** `PingPongDirection` is never changed (the function is `const`), so A→B→C→D→C→D→C... | `PatrolPath.cpp:41-51` | **Fixed** (2.0.0): new `AdvanceIndex(CurrentIndex, Direction)` turns around at both ends, and each enemy's AI controller keeps its own `CurrentPatrolDirection`, so several enemies can share one ping-pong path (the old direction lived on the path and would have been shared). `GetNextIndex` still works for Blueprints. Test `GAME356.Patrol.VisitsWaypointsInOrder`, proven to fail with the old behavior ("1 2 3 2 3 2..."). Needs PIE check. |
| B2 | **Inventory spawn-back duplicates items and loses the tag.** SpawnItem spawns the class defaults. An item placed as the raw C++ class with ItemTag set on the instance comes back with ItemTag None and can't be collected. An item with Quantity 5 removes 1 on spawn but gives 5 when picked up again. Instance overrides on a Blueprint item are lost the same way. | `InventoryComponent.cpp:136-176` | **Fixed** (2.0.0): SpawnItem now spawns deferred and fills in the item from the inventory entry before BeginPlay: ItemTag, DisplayName and Icon from the entry, Quantity 1 (one unit left the inventory). Dropping and picking back up now round-trips exactly. Other per-instance level edits (a swapped mesh, say) still are not kept, since the drop spawns from ItemClass; documented on SpawnItem. Test `GAME356.Inventory.SpawnBackRoundTrip`, proven to fail with the old code (tag None, picked-up drop lost). Needs PIE check. |
| B3 | **Encounter never clears if an enemy is destroyed without dying.** Falling out of the world (KillZ) or any `Destroy()` skips `OnActorDied`, so linked doors stay locked forever. | `EncounterTrigger.cpp:137-140` | **Fixed** (2.0.0): the encounter also listens to each enemy's OnDestroyed, and counts each enemy once however it leaves (killed, fell out of the world, Destroy()). The once-only check matters because a killed enemy's body is destroyed after its DestroyDelay; without it that enemy would count twice and the fight could clear early. OnEnemyKilled now fires for removed enemies too (tooltip says so). Test `GAME356.Encounter.ClearsWhenEnemiesRemoved`, proven to fail with the old code (2 left after two removals, never clears). Needs PIE check. |
| B4 | **Ordered SequenceGate with levers breaks after a wrong step.** Reset sets the index back to 0 but leaves the levers up. The next event then counts the old lever as step 1. It also only advances one step per event. It works with momentary buttons. Either reset the inputs on a wrong step or document "use momentary buttons". | `InteractableSequenceGate.cpp:81-123, 179-191` | **Fixed** (2.0.0): only an input that was just turned on counts as a step, so an old raised lever is never mistaken for step 1. When an ordered sequence resets (wrong step, or a lever lowered after solving), its inputs also turn back off after `InputResetDelay` (default 0.75 s, so the wrong lever is seen to move first); one-use inputs become usable again. `bResetInputs` (default on) turns this off. Momentary buttons are left to pop up by themselves. Inputs that start on have to be turned off and on again to count as a step. Tests `GAME356.Sequence.OrderedLeversResetAfterWrongStep` (proven to fail with the old code) and `GAME356.Sequence.OrderedMomentaryButtons`. Needs PIE check. |
| B5 | **Ordered gate plus bResetOnDeactivation (default on) plus momentary buttons:** the gate solves, then un-solves about 1 s later when the last button pops back up. | `InteractableSequenceGate.cpp:126-146` | **Fixed** (2.0.0): once an ordered gate is solved, momentary buttons popping up no longer un-solve it. The same goes for Enter / Exit and While Inside Only trigger volumes being left. Turning off a lever or toggle button still un-solves it (bResetOnDeactivation). All Active and Minimum Count are unchanged: there, a momentary button still counts only while it is down. Test `GAME356.Sequence.OrderedStaysSolvedAfterRelease`, proven to fail with the old code. Needs PIE check. |
| B6 | **SequenceGate doesn't check at BeginPlay.** If the inputs start active (lights lit), the gate stays unsolved until something changes. | `InteractableSequenceGate.cpp:12-16` | **Fixed** (2.0.0): one tick after BeginPlay, All Active and Minimum Count gates check their inputs, so inputs that start on can solve the gate and open its linked door right away. In Ordered Sequence, starting on is not a step (see B4). Test `GAME356.Sequence.ChecksInputsThatStartOn`, proven to fail with the old code. Needs PIE check. |
| B7 | **TriggerVolume with ActivationDelay:** if the player leaves before the delay ends, the volume still turns on and stays on with nobody inside. "While Inside Only" behaves exactly like "Enter / Exit". | `InteractableTriggerVolume.cpp:82-98, 187-215` | **Fixed** (2.0.0), design chosen by Tim: **While Inside Only** now needs the pawn to stay inside for the whole ActivationDelay; leaving early cancels it. **Enter / Exit** commits on entry: the delayed activation still fires, the volume stays on for `MinimumOnTime` (default 1 s, added after the 2026-12-28 review because on-and-off in the same instant showed nothing on a linked door or torch), then turns off if nobody is inside. Neither mode stays on with an empty volume. A second pawn entering no longer restarts a pending delay. Tooltips and CLAUDE.md updated. Test `GAME356.Trigger.ActivationDelayNeedsSomeoneInside` drives a real character in and out of the volume; proven to fail with the old code in both modes. Needs PIE check. |
| B8 | **Trap with TriggerDelay** still damages the first pawn after it has left the trap, and never damages anyone else standing in it. | `InteractableTrap.cpp:78-134` | **Fixed** (2.0.0): when the trap fires it hurts every pawn inside at that moment, so stepping out during TriggerDelay is safe and walking in is not. With no delay, others already standing in the trap are hurt too. A Blueprint call to `TriggerTrap` still hurts the victim it names, wherever they are. Test `GAME356.Trap.HurtsWhoeverIsInsideWhenItFires`, proven to fail with the old code. Needs PIE check. |
| B9 | **Pickup with bDestroyOnPickup off** stays visible with a "Pick Up" prompt that does nothing (`bHasBeenUsed` is never set). InventoryItem hides itself in this case; Pickup doesn't. | `InteractablePickup.cpp:100-106` | **Fixed** (2.0.0): a collected pickup always hides, turns off its collision and drops its prompt. With bDestroyOnPickup off the hidden actor stays in the level, the same as InventoryItem. Test `GAME356.Pickup.HidesWhenCollected`, proven to fail with the old code. Needs PIE check. |
| B10 | **A pre-opened door (bIsActive ticked) is logically open but looks closed.** No `OnDoorAngleChanged` fires at BeginPlay. **Needs PIE** with DoorBase. | `InteractableDoor.cpp:27-32` | Open |
| B11 | **Light:** `bIsLit` silently overrides the `bIsActive` checkbox. Linked lights aren't synced at BeginPlay, so a lit master and an unlit slave start out of sync. Light ignores bIsReusable. | `InteractableLight.cpp:10-35` | **Fixed** (2.0.0): bIsLit is the one starting setting; bIsActive follows it and is greyed out on lights. At the start of play, lights linked to a light match it (also down a chain), whichever begins play first. Propagate mode keeps different starting states, since linked lights toggle there. With bIsReusable off, the player can use the light once; links and Blueprint still work. Tests `GAME356.Light.LinkedLightsStartInSync` and `GAME356.Light.SettingsAreHonored`, both proven to fail with the old code. Needs PIE check. |
| B16 | **InteractableLight never turned any light on or off.** It only fired OnLightOn/OnLightOff for a Blueprint to handle, and the only kit light (`lightBase_test`) has no graph, so Is Lit changed nothing visible. That broke the "drag in, set Details, done" promise for lights. Found by Tim in PIE. | `InteractableLight.cpp` | **Fixed** (2.0.0): new "Toggle Lights Automatically" (`bAutoToggleComponents`, default on) shows and hides the actor's light components and starts and stops its effect components (Niagara or Cascade) with Is Lit: at BeginPlay, on interaction, and when a linked master changes it. Is Lit also previews in the editor (OnConstruction). The BeginPlay next-tick lambda now holds a weak pointer. Tests `GAME356.Light.TogglesOwnComponents` and `GAME356.Light.FollowsLinkedDoor` pass and were confirmed to fail without the fix. Verified in PIE by Tim (2026-11-19). |
| B12 | **PatrolPath debug lines:** `FlushPersistentDebugLines` wipes every path's lines, so only the last-moved path shows. | `PatrolPath.cpp:64` | **Fixed** (2.0.0): each path clears and redraws only its own lines. Turning bDrawDebug off or deleting a path now also removes its lines, which used to stay behind. Test `GAME356.Patrol.EachPathKeepsItsDebugLines`, proven to fail with the old code. Needs a look in the editor viewport. |
| B13 | **Enemy chase re-issues MoveToActor every tick.** May cause stutter. **Needs PIE.** | `EnemyAIControllerBase.cpp:205` | Open |
| B14 | **Propagate links from things that aren't the player** (trigger volume, gate, encounter, pickup) pass a null interactor. A linked Locked door then always refuses, and Away From Player falls back to a fixed direction. | `InteractableBase.cpp:117` | **Fixed** (2.0.0): trigger volumes, pickups, inventory items and traps pass along whoever set them off, so a linked Locked door checks that character for its key and opens away from them. When nobody is known (gates, encounters, a Blueprint SetActive), links fall back to the player. An enemy walking into a trigger volume is checked itself, so it cannot use the player's key. Test `GAME356.Linking.LockedDoorChecksWhoeverSetItOff`, proven to fail with the old code. Needs PIE check. |
| B15 | **Left-hand doors open toward the player.** The swing math assumed every panel extends to local −Y from its hinge, so doors whose panel extends to +Y (kit `doorWooden_left`, and the original Medieval Dungeon left door too) swung the wrong way for Away/Toward/Forward/Backward, and the blocked-door check looked on the wrong side. Found by Tim in PIE. | `InteractableDoor.cpp` CalculateOpenDirection | **Fixed** (2.0.0): the door measures which side of the hinge its meshes are on when it opens from closed, and picks the yaw sign to match. Adds `bInvertSwing` for odd meshes and `GetSwingSideSign()`. The blocked check uses the real swing side. Test `GAME356.Door.SwingDirection` covers 11 cases on both panel orientations. Verified in PIE by Tim (2026-11-19). |
| B17 | **Pressing "Disarm" on a trap that has just gone off arms it.** Going off sets `bIsArmed` to false but leaves the prompt on "Disarm", so interacting during TriggerDelay or ResetDelay runs ArmTrap instead: the trap can go off again early, and a pending hit isn't cancelled. Found by reading the code during B8. | `InteractableTrap.cpp` OnInteract, TriggerTrap | **Fixed** (2.0.0): a trap that is going off or resetting counts as armed, so Disarm disarms it. During TriggerDelay that cancels the hit, and a reset no longer arms a trap that was disarmed. Arming during a reset finishes the reset at once. The prompt now also starts as "Arm" on a trap placed disarmed, and changes to "Arm" on a spent trap with bCanReset off. Test `GAME356.Trap.DisarmAlwaysDisarms`, proven to fail with the old code. Needs PIE check. |
| B18 | **Standing in a trap when it resets doesn't set it off again.** It only triggers on stepping in, so a player can stand on spikes after the first hit. The same goes for arming a trap with someone inside. Found by reading the code during B8. May be intended: design call. | `InteractableTrap.cpp` ResetTrap, ArmTrap | **Fixed** (2.0.0), decided by Tim: a trap hits again on every reset while someone is inside, after its spikes have gone down. Arming one under someone also sets it off, and a dead body doesn't. New Continuous mode (Damage Interval, Linger Time) and `BP_FireTrap` for teaching damage over time. Tests `GAME356.Trap.HitsAgainOnEveryReset` and `ContinuousDamageOverTime`, proven to fail with the code broken. |
| B19 | **"Collect all three" gates can fail with pickups that destroy themselves.** With bDestroyOnPickup on (default), a collected pickup is destroyed 2 s later. Once Unreal clears the dead reference, a SequenceGate no longer counts it as active but still counts its slot in the total, so All Active can never be met. Applies to Pickup and InventoryItem. An already solved gate could un-solve the same way. Found by reading the code during B9, then reproduced in a test. | `InteractableSequenceGate.cpp` EvaluateGateCondition | **Fixed** (2.0.0): the gate remembers the last state of each input, so a collected pickup keeps counting after it is destroyed. An input destroyed before it was used does not count. Test `GAME356.Sequence.CountsCollectedPickups`, proven to fail with the old code. Not covered: pickups in an Ordered Sequence. Collecting one out of order resets the gate, and a collected pickup cannot be collected again. Needs PIE check. |
| B21 | **Trigger volumes, encounters, traps and auto-collect pickups block the player's aim.** Their zones use the `OverlapOnlyPawn` collision profile, which still blocks Visibility. The interaction trace stops at the zone, so nothing inside or behind it can be used, including while the player's camera is inside it. Found by a test during A1. | `EncounterTrigger.cpp`, `InteractableTriggerVolume.cpp`, `InteractableTrap.cpp`, `InteractablePickup.cpp`, `InteractableInventoryItem.cpp` (constructors) | **Fixed** (2.0.0): the zones ignore Visibility. A trap is now armed and disarmed by aiming at its mesh, not anywhere in its zone. Test `GAME356.Interaction.ZonesDontBlockAim`, proven to fail with the old code. Needs PIE check. |
| B22 | **Holding E interacts every frame.** `IA_Interact` had no Pressed trigger, so an ordinary tap, which lasts several frames, flipped a lever, torch or button several times and left it on or off at random. Doors hid it with their cooldown. Found by the examples level's Play test. | `_Core/Input/Actions/IA_Interact` | **Fixed** (2.0.0): added the Pressed trigger, as on `IA_Jump`. One press, one interaction. Tests `GAME356.Examples.*` failed without it. |
| B23 | **Every hit cost the player double.** `BP_CombatCharacter` passes Event Any Damage to the Health component, and `PlayerCharacterBase` then did it again. The life bar also ran one hit behind. Found by the examples level's Play test. | `PlayerCharacterBase.cpp`, `EnemyCharacterBase.cpp` TakeDamage | **Fixed** (2.0.0): if the Blueprint has already applied the hit, the plugin doesn't. **The player now survives twice as many hits**, so enemy and trap damage may need retuning. Test `GAME356.Damage.EachHitCountsOnce`, proven to fail with the old code. |
| B20 | **Lights ignore their sounds, and a light the player can't toggle still offers a prompt.** Interact, Activate and Deactivate sounds never play on an InteractableLight, because it replaces the base functions that play them. With bCanToggle off, the light still shows its "Light" or "Extinguish" prompt as usable, and pressing it does nothing. Found by reading the code during B11. | `InteractableLight.cpp` OnInteract, OnStateChanged | **Fixed** (2.0.0): lights play ActivateSound and DeactivateSound whenever they change, linked changes included, and InteractSound when the player uses them. A light the player cannot use (bCanToggle off, or a one-use light already used) shows no prompt. Changing bCanToggle in Blueprint updates the prompt. Test `GAME356.Light.PlaysSoundsAndClearsPrompt`, proven to fail with the old code. Needs PIE check. |

Review follow-up (2026-12-28): the "door treats on as open" logic sat in the door's `OnStateChanged` Blueprint event, so a student Blueprint door overriding that event without calling the parent would silently stop following levers, gates and Set Active. It now lives in a C++-only hook (`NativeOnStateChanged` on `InteractableBase`, called just before the Blueprint event). Test `GAME356.Door.FollowsLinkWhenBlueprintOverridesOnStateChanged`. InteractableLight and InteractableLever still do their work inside `OnStateChanged`, so the same override switches off a light's switching or a lever's movement; CLAUDE.md now says to call the parent. Other review notes not yet acted on: a link-driven door plays its Activate/Deactivate sound twice; a lever or gate can open an encounter-sealed door; a sealed door still waiting on a blocked doorway closes after the fight is cleared; SpawnItem at the player's feet with auto pickup on is collected during the spawn and the item vanishes two seconds later.

### C. Usability risks to check in the editor

| # | Question | Status |
|---|---|---|
| C1 | Can students actually fill `PatrolPoints` and `SpawnPoints`? They're raw `TArray<USceneComponent*>` on placed actors. The Details panel often won't let you pick instance components there. If not, PatrolPath and Encounter can't be set up with zero Blueprint. | **Sidestepped** (2.0.0): an empty list now uses the Scene Components added to the actor, in name order, so nothing has to be picked. Test `GAME356.Patrol.UsesAddedComponents`, proven to fail with the old code; also used in rooms 13 and 14 of `Lvl_Examples`. |
| C2 | Interaction reach: the trace is 500 units from the **camera**. With a third-person boom that leaves maybe 100 to 200 units past the player. | Needs PIE |
| C3 | Does BP_CombatCharacter's attack damage plugin enemies (HealthComponent via ApplyDamage), or only template enemies (BPI_Damageable)? Do template enemies damage the player's HealthComponent? Two health systems may not talk. | Partly answered: the player's attacks do kill `BP_Enemy_Melee` (Play test, room 14). Whether `BP_CombatEnemy` hurts the player still needs PIE. |
| C4 | Is `EnemyCharacterBase` placeable raw? It isn't Abstract, but it has no mesh (see A1). | Closed by A1: it's no longer in the panel. `BP_Enemy_Melee` and `BP_CombatEnemy` are. |
| C5 | Enemy sight settings live on the controller class. Students need a Blueprint child controller plus AIControllerClass on their enemy to change them. Not explained in the docs. | **Fixed** (2.0.0): explained in `INTEGRATION_GUIDE.md`, section 2. |

### D. Docs and housekeeping

- `Docs/WORKSPACE.md` still says UE 5.6, kit version 1.6.0, and has old dates and course details. It also describes `AEnemyCharacterBase` as Abstract, which it isn't. **Done** (2.0.0): now maintainer notes. Its copy of the class reference was removed in favor of `CLAUDE.md` and the headers.
- `INTEGRATION_GUIDE.md` is headed v1.4.0. **Done** (2.0.0). It also told students to build enemies inside `_Kit` and to accept rebuild prompts; both corrected.
- The "Forward (Fixed)" and "Backward (Fixed)" door options say local Y in their comments, but the code uses the actor's forward (X) vector.
- `_test` assets ship in `_Kit`. **Done** (2.0.0): removed `lightBase_test` (replaced by `BP_Torch`), `InteractableBase_test` (empty; `InteractableBase_Prop` is now built on the plugin class directly) and its redirector `Interactable_test`. `DoorBase_test` is a redirector to `DoorBase` and stays, so old levels keep their doors.
- `Content/__ExternalActors__` and `__ExternalObjects__` exist at the Content root (One File Per Actor data). Check they belong to `_Kit` maps only.
- Two parallel combat systems (template StateTree enemy vs plugin enemy) will confuse students. Pick one to teach and label the other.

## E. Licensed content removal

Tim's decision (2026-11-19): the kit will no longer include Fab packs. Students add them to their own Fab library and install them themselves.

### What goes

| Content | Size | Why |
|---|---|---|
| `Content/_Kit/MedievalDungeon/` | 1.8 GB, 408 files | Infuse Studio, Fab Standard License |
| `Content/_Kit/MCO_Mocap_Basics/` | 46 MB | MoCap Online, Fab Standard License |
| `Source/` (FBX, Maya, MotionBuilder, mannequin re-poses, readmes) | 93 MB | MoCap Online pack source files |
| `MCO_Mocap_Basics.png` (repo root) | 56 KB | MoCap Online |
| `Content/_Kit/Walk_cycle_AnimsSet/` | 361 MB | Source and license unknown, so it can't be redistributed |

Epic template content (`_Kit/Characters`, `_Kit/Variant_Combat`, `_Kit/LevelPrototyping`, `_Core/ThirdPerson`, `_Core/Input`, `__ExternalActors__`, `__ExternalObjects__`) is under the Unreal Engine EULA, not Fab. Whether it stays is Tim's call (open question).

### What breaks if those folders are just deleted

These are the only references from the rest of the kit into the licensed packs:

| Referencing asset | Uses | Fix |
|---|---|---|
| `_Kit/Blueprints/Doors/doorMetal` | MedievalDungeon `SM_Cell_Door` | Swap the mesh for an Epic/LevelPrototyping or engine mesh |
| `_Kit/Blueprints/Doors/doorWooden_left` | `SM_DoorWay_Large_Door_Left` | Same |
| `_Kit/Blueprints/Doors/doorWooden_right` | the matching right-hand door mesh | Same |
| `_Kit/Blueprints/Interactables/InteractableBase_Prop` | `SM_Statue_Hooded` + material | Swap, or retire it |
| `_Kit/Blueprints/Interactables/lightBase_test` | `SM_Torch`, torch particle, light function | Rebuild as a real `BP_Torch` from Epic content, then delete the test asset |
| `_Kit/Variant_Combat/Anims/ABP_Manny_Combat` | 4 MCO crouch anims + Walk-cycle `BS_Crouch` | **Crouch animation breaks.** Needs replacement anims or a fallback |
| `Config/DefaultEngine.ini` | Startup and default map = MedievalDungeon `Demonstration` | Point to `Lvl_ThirdPerson` for now, then the new Examples level |

The Lvl_ThirdPerson and Lvl_Combat external actors don't touch the licensed packs.

### Hidden Medieval Dungeon copies (found and removed 2026-11-19)
12 meshes in `Content/_Kit/LevelPrototyping/Meshes/` were imported from `G:/InfuseP4New/Medieval_Dungeon_Source/...`. They were Infuse geometry re-skinned with the prototype grid material, in a folder ASSETS.md labels as Epic content:

`SM_DoorWay1`, `SM_DoorWay_Large_Door_Left1`, `SM_DoorWay_Large_Door_Right1`, `SM_Dungeon_Wall1`, `SM_Dungeon_Wall_Half1`, `SM_Floor1`, `SM_Half_Arch1`, `SM_Large_Window_Half1`, `SM_Pillar1`, `SM_Small_Window_Half1`, `SM_Stairs_11`, `SM_Stairs_6`

- `Tileset_Warehouse` was built from 8 of them. Tim decided to **retire** it. The new Examples gallery replaces it as the working example level. Docs that mention Tileset_Warehouse get updated in Phase 5.
- All 12 meshes and the level were removed, and the baseline commit was rewritten so they never appear in the GAME356kit-next history.
- A source-path sweep of every remaining asset found no other third-party fingerprints:
  - Characters come from Epic's depot (Lyra and Mannequin art source).
  - `MM_Dash`, imported from a personal desktop path, is part of the UE5 Third Person template.
  - `SM_Ramp`, `SM_Cube`, `SM_ChamferCube`, `SM_Cylinder` and `SM_QuarterCylinder` are Epic.
- **Lesson:** a folder's label isn't proof of where its contents came from. Re-run the source-path sweep before every release.

### Removal procedure
1. Back up, or commit, the current state.
2. Retarget the 6 referencing assets in the editor (or with a headless Python script) and resave.
3. Change the startup and default maps.
4. Delete the folders with the editor closed. Also clear `DerivedDataCache/`, `Saved/` and `Intermediate/`, which can hold cooked copies.
5. Reopen. Check the log for missing-package warnings. Run Map Check and Reference Viewer on `_Kit`.
6. Update ASSETS.md, LICENSE (third-party notice), README, the Setup Guide (new "install these Fab packs" section) and CLAUDE.md.
7. **Git history:** deleting files doesn't remove them from earlier commits. Anyone who clones the canonical repo still receives the packs in its history. Either rewrite history (`git filter-repo`) or start a fresh repo for 2.0.0.

### Decisions and progress (2026-11-19)
- Epic template content **stays**. Only the Fab packs, the MoCap source files and the walk-cycle set go.
- **Fresh repo for 2.0.0.** Seeded at `C:\SCAD\Projects\GAME356kit_v18` from the v1.7.0 tree minus the licensed folders, the hidden Infuse meshes, Tileset_Warehouse and generated caches. Baseline commit pushed to the private `profangrybeard/GAME356kit-next`.
- Crouch: use **Epic-licensed** crouch anims, retargeted onto Manny. The likely source is Epic's Game Animation Sample. Confirm its license terms before shipping.
- The old local clone `C:\SCAD\Projects\GAME356kit` is stale (v1.6.1, dirty, with untracked `Content/Fab`, `SciFiSoldier02`, `SoulCity`). GitHub `main` and tag v1.7.0 are at `b1bbfd5` and contain the packs in their history.
- **References fixed (2026-11-19)** with a headless editor Python script. The commandlet runs with `-EnablePlugins=PythonScriptPlugin`, so the project file is unchanged.
  - **Doors** (`doorMetal`, `doorWooden_left`, `doorWooden_right`): the inherited `Door` mesh is cleared. A new `Panel` component (Epic `SM_Cube`, which pivots at its corner) is attached under `Door`, sized and offset to the original door's dimensions. DoorBase rotates `Door` with `SetRelativeRotation`, so the hinge is unchanged. **Needs PIE** to confirm the swing looks right.
  - **`InteractableBase_Prop`**: the statue is now a prototype cylinder (80 x 80 x 200). The leftover `DefaultSceneRoot` load warning is gone.
  - **`lightBase_test`**: the torch is now a thin cylinder. The Infuse particle and light function are cleared, so there's no flame. A proper torch Blueprint comes in Phase 3.
  - **Startup and default map**: `Lvl_ThirdPerson` until the Examples level exists.
  - A headless load of all 233 `/Game` packages shows no missing packages. The only errors are the 5 crouch nodes in `ABP_Manny_Combat`.
- **`ABP_Manny_Combat` fixed (2026-11-19).** UE 5.8 ships Manny crouch anims in Epic's **MoverExamples** engine plugin (`Engine/Plugins/Experimental/MoverExamples`). That's Epic engine content under the UE EULA, the same terms as the template content we keep. No Fab involved.
  - `Tools/EditorScripts/import_epic_crouch.py` exports the 5 anims to FBX and reimports them onto the kit's `SK_Mannequin`, into `_Kit/Characters/Mannequins/Anims/Unarmed/Crouch/`.
  - It builds `BS_Crouch`: both axes are Ground Speed (0 to 250, the default CrouchSpeed), with crouch idle at rest and crouch-walk-forward at full speed.
  - It rebinds the `BS_Crouch` state (the only crouch state the machine can reach) and, for completeness, the 4 orphaned `MOB1_*` sequence states.
  - **T-pose bug and fix (2026-11-19).** Tim saw a T-pose in PIE. There were two causes:
    1. The first blend space, `BS_Crouch_Strafe`, had samples but **no blend triangles**. Setting samples from Python doesn't run `ResampleData`, and a blend space with no triangles outputs nothing. That's now fixed by `UGAME356EditorTools::RebuildBlendSpace` (editor module, callable from Python), which the script calls.
    2. The `BS_Crouch` state feeds Ground Speed into **both** blend inputs. The original v1.7.0 blend space was built around that (one sneak-walk anim, two samples), but Epic's Direction/Speed layout would have shown walking backward. The new `BS_Crouch` is laid out for that wiring.
  - **Root motion bug and fix (2026-11-19).** Next PIE run: the mesh slid forward out of the capsule, then snapped back. The FBX round trip had dropped all three root settings. Epic's crouch walks carry about 530 cm of forward travel on the root bone. The first fix restored "Enable Root Motion" only, which didn't help. Under the ABP's **"Root Motion from Montages Only"**, UE never extracts root motion from sequence or blend space players (`UAnimInstance::ShouldExtractRootMotion`), so **Force Root Lock** is the only thing holding the root at the capsule. The kit's own `MF_Unarmed_Walk_*`/`Jog_*` anims and Epic's originals all have it on. The script now copies Enable Root Motion, Lock Type and Force Root Lock from the source anims. New test `GAME356.Content.BlendSpaceAnimsKeepRootInCapsule` fails for any blend space sample whose root travels more than 5 cm without Force Root Lock. It was confirmed to fail on the broken anims ("travels 540 cm") and pass on the fixed ones. It also sets the walk samples' rate to 0.85, calculated from the anim's native 294 cm/s against CrouchSpeed 250, so the feet don't slide.
  - New automation test `GAME356.Content.BlendSpacesHaveBlendData` fails if any `/Game` blend space has samples but no blend data (it checks grid data for "Use Grid" ones). It passes.
  - A full load **without** MoverExamples enabled: 239 packages, zero Blueprint errors, no references to the plugin or any removed pack. **Every dangling reference is resolved.**
  - **Verified in PIE by Tim (2026-11-19):** crouch idle and crouch walking stay in the capsule. Strafing and backing up play the forward crouch walk because the graph doesn't feed in direction, as in v1.7.0. A direction-aware crouch (using the imported Bwd/Left/Right anims) would mean wiring Direction into the graph in the editor. That's optional polish. The orphaned `MOB1_*` states can be deleted in the editor.
  - ASSETS.md credits the crouch anims to Epic (MoverExamples).

### Design choice: kit content vs Fab packs
Kit Blueprints should use only Epic/engine content, so the kit runs and every example works with **zero** Fab installs. Fab packs become set dressing students add themselves. The alternative, pointing kit Blueprints at the packs' default Fab install paths, means every example breaks for any student who skipped an install. That's not bulletproof.

## Plan

### Phase 0: decisions and baseline
- Decide where C++ fixes land (canonical repo vs this test copy) and how releases are cut.
- Put this test copy under git (or work in the canonical repo) so every change is reviewable.
- Confirm how we drive the editor (see "Tooling" below).

### Phase 1: fix the confirmed C++ bugs
Each fix gets a one-line release note and an automated test. Suggested order: A3, B1, B2, B3, B7, B4/B5/B6, B8, B9, B11, B12, B14. Then the design calls for A4/A5/A6. One option: a `LinkResponse` setting per link (Mirror / Toggle / Activate-only / Deactivate-only), and doors that treat "active" as open-and-unlocked so linking means what students expect.

### Phase 2: automated tests
A new editor-only module `GAME356CoreTests`, never shipped to students or kept out of their builds. It holds UE Automation specs that spawn actors in a test world and check logic headlessly:
- linking (both modes, no chaining, cycles)
- door state machine and event firing
- each SequenceGate mode
- each TriggerVolume mode
- trap timing
- inventory add/remove/spawn
- key flags
- dialogue choice filtering
- patrol index sequence
- encounter clear paths

Run with `UnrealEditor-Cmd ... -ExecCmds="Automation RunTests GAME356; Quit"`.

### Phase 3: example content (the student-facing part)

**Done** (2.0.0): the eight Blueprints, the text panel, and `Content/_Kit/Levels/Lvl_Examples`, built by `Tools/EditorScripts/build_examples_level.py`. `GAME356.Examples.*` plays all 14 rooms.

- One finished, mesh-bearing kit Blueprint per interactable type. Lever, button, torch, spike trap, key, note, NPC-dialogue stand-in, gem, plus the doors that already exist.
- A minimal Dialogue/Readable UI widget so those systems work out of the box.
- An **Examples gallery level** (`_Kit/Levels/Examples`). One small room per feature, each showing one setup, with a readable sign saying exactly which Details settings make it work. Rooms: basic door, locked door + key, lever→door, button momentary, linked torches, trap, trigger volume modes, sequence gate (all / ordered / min count), inventory item→door, dialogue with flag gating, patrol (loop + ping-pong), encounter lock-in.
- Build the level with an editor Python script, so it can be rebuilt after every fix.

### Phase 4: play-test pass
A PIE checklist per gallery room (expected vs actual). Tim runs it, or Claude drives the editor. Failures loop back to Phase 1.

### Phase 5: docs
Bring CLAUDE.md, the Setup Guide, the Integration Guide and the README in line with what actually works. Archive or refresh WORKSPACE.md. Release notes for 2.0.0.

**Done** (2.0.0), apart from the open items under "Left to Do" in `WORKSPACE.md`.

**Updating a level built with the dungeon tiles** was tested in a throwaway copy of the 2.0.0 project, using the old `Tileset_Warehouse`. Without the old files, 24 of its 28 mesh components were empty. Copying back `MedievalDungeon` alone changed nothing, because that level uses the 12 meshes that sat in `LevelPrototyping/Meshes`. With both copied back, only the three kit doors' `Door` components were empty, and those are meant to be: their panel is now a separate mesh.

## Tooling options for driving the editor

1. **Headless commandlets (recommended for build and test):** Python editor scripts and Automation tests run from the command line. Reproducible and logged. Needs the Python Editor Script Plugin, which is on by default in recent UE.
2. **Computer use on the open editor:** Claude clicks through PIE. Slow, but the only way to check feel, visuals and the Details-panel questions (C1).
3. **Tim does PIE checks** from a written checklist and reports back.

Probably a mix: 1 for building and logic, 2 or 3 for feel.
