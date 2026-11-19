# CLAUDE.md — GAME356 Kit Project Context

> This file is read automatically by Claude Code at the start of every session.
> It provides full context so that any task can be picked up without a cold start.
> Maintained by Tim Lindsey (profangrybeard) and updated as the project evolves.

---

## Who Is Working On This

**Tim Lindsey** — Instructor, GAME 356: Applied Principles: Game Design, SCAD.
Former level designer at Bethesda Game Studios on *The Elder Scrolls IV: Oblivion*.

Tim's professional background directly informs this course. The design patterns taught — one-way shortcut back, Deny/Reveal/Reward, environmental storytelling through object placement — were developed collaboratively by the Oblivion level design team. Tim didn't invent these techniques alone; they emerged from a team culture of pushing each other, riffing on ideas, and iterating together. That collaborative origin is part of the teaching philosophy.

Key colleagues referenced in course materials:
- **Joel Burgess** — Bethesda level designer, GDC speaker. Tim maintains an active connection. Joel's talks are assigned viewing.
- **Istvan Pely** — Bethesda art director on Oblivion. His approach to "painting with light" is a core lesson in Assignment 3.

---

## What This Project Is

An Unreal Engine 5.6 teaching kit for SCAD GAME 356 students. The kit provides:
- A modular Medieval Dungeon tile set (Infuse Studio, via Fab)
- A C++ plugin with interactable systems (doors, levers, buttons, lights, traps)
- A third-person character with interaction support
- A combat AI system with enemy characters, patrol paths, perception-driven AI, and encounter triggers
- A dialogue system with configurable choices, flag-based gating, and interactable consequences
- Example levels and blueprints

Students download the kit, build their levels in a protected folder (`_StudentWork/`), and receive kit updates without losing their work.

**Current Version:** 1.6.0

---

## Repository Structure

```
GAME356kit/
├── Config/
├── Content/
│   ├── _Core/                          ← DO NOT MODIFY (GameMode, Input, ThirdPerson)
│   │   ├── Blueprints/GameMode/
│   │   │   └── BP_GAME356_GameMode     ← Required GameMode for all student levels
│   │   ├── Input/
│   │   └── ThirdPerson/
│   ├── _Kit/                           ← DO NOT MODIFY (examples and assets)
│   │   ├── Blueprints/
│   │   │   ├── Doors/                  ← Example door blueprints
│   │   │   └── Interactables/          ← Example interactable blueprints
│   │   ├── Characters/Mannequins/
│   │   ├── LevelPrototyping/
│   │   ├── Levels/
│   │   │   └── Tileset_Warehouse.umap  ← Working example level
│   │   ├── MedievalDungeon/            ← Tile set (Infuse Studio)
│   │   ├── UI/HUD/
│   │   └── Variant_Combat/             ← Combat system (enemies, encounters, examples)
│   └── _StudentWork/                   ← Student workspace (preserved across updates)
├── Docs/                               ← Course documents (assignment briefs, guides)
├── Plugins/
│   └── GAME356Core/                    ← C++ plugin (precompiled binaries included)
│       ├── Binaries/Win64/
│       ├── Source/GAME356Core/
│       │   ├── Public/
│       │   │   ├── AI/
│       │   │   │   ├── EnemyCharacterBase.h
│       │   │   │   ├── EnemyAIControllerBase.h
│       │   │   │   ├── EncounterTrigger.h
│       │   │   │   └── PatrolPath.h
│       │   │   ├── Components/
│       │   │   │   ├── DialogueComponent.h
│       │   │   │   ├── HealthComponent.h
│       │   │   │   └── InventoryComponent.h
│       │   │   ├── Interactables/
│       │   │   │   ├── InteractableBase.h
│       │   │   │   ├── InteractableButton.h
│       │   │   │   ├── InteractableDoor.h
│       │   │   │   ├── InteractableLever.h
│       │   │   │   ├── InteractableLight.h
│       │   │   │   ├── InteractableDialogue.h
│       │   │   │   ├── InteractableInventoryItem.h
│       │   │   │   └── InteractableTrap.h
│       │   │   ├── UI/
│       │   │   ├── GAME356CoreBlueprintLibrary.h
│       │   │   ├── GAME356Version.h
│       │   │   └── PlayerCharacterBase.h
│       │   └── Private/
│       └── GAME356Core.uplugin
├── .gitignore
├── .gitattributes
├── GAME356_Kit.uproject
├── LICENSE
├── README.md
├── UPDATE_INSTRUCTIONS.txt
└── CLAUDE.md                           ← You are here
```

---

## C++ Plugin API (InteractableBase)

Students work entirely in Blueprints. The C++ provides the framework they extend.

### AInteractableBase (Abstract)

**Interaction Interface:**
- `OnInteract(AActor*)` — BlueprintNativeEvent. Override in BP to define behavior.
- `CanInteract(AActor*)` — BlueprintNativeEvent. Override in BP to add conditions.

**State Management:**
- `bIsActive` (bool) — Current active state (lever pulled, button pressed, etc.)
- `bIsEnabled` (bool) — Can be interacted with. Set false to disable temporarily.
- `bIsReusable` (bool) — Can be used multiple times.
- `bHasBeenUsed` (bool) — Read-only tracking.
- `OnStateChanged(bool)` — BlueprintNativeEvent callback when state changes.
- `SetActive(bool)` / `ToggleActive()` — State setters.

**Visual Feedback:**
- `OnFocused(AActor*)` / `OnUnfocused(AActor*)` — For highlight/outline effects.

**UI:**
- `InteractionPrompt` (FText) — Text shown to player (e.g., "Press E to Pull Lever").
- `InteractionIcon` (UTexture2D*) — Optional icon.

**Linking System:**
- `LinkedInteractables` (TArray<AInteractableBase*>) — Linked objects mirror state.
- `bPropagateInteractionToLinked` (bool) — If true, calls OnInteract on linked objects. If false (default), only syncs active state.
- `SyncLinkedInteractables()` — Propagates state to all linked.
- `OnLinkedStateChanged(Master, bNewActive)` — BlueprintImplementableEvent.

### Subclasses (ready to use or extend):
- **InteractableDialogue** — Text with player choices (pre-wires DialogueComponent)
- **InteractableDoor** — Door with lock types
- **InteractableInventoryItem** — Collectible item with quantity and spawn-back
- **InteractableLever** — Pull lever
- **InteractableButton** — Press button
- **InteractableLight** — Controllable light
- **InteractableTrap** — Triggered trap

Students drag Kit blueprint examples into their levels, configure via Details panel, or create their own Blueprint children of these classes in `_StudentWork/`.

### Combat AI System (v1.3.0)

The combat system uses AI Perception and NavMesh pathfinding. Students place enemies and encounters the same way they place doors and levers — drag, configure in Details, done. Requires a NavMeshBoundsVolume covering the playable area.

#### UHealthComponent (ActorComponent)
Add to any actor for health, damage, and death.

- `MaxHealth` (float) — Configure in Details. Default 100.
- `CurrentHealth` (float) — Read-only at runtime.
- `bIsDead` (bool) — Read-only.
- `bDestroyOnDeath` (bool) — Auto-destroy after death.
- `DestroyDelay` (float) — Seconds before destruction.
- `ApplyDamage(Amount, DamageCauser)` — Deal damage. Returns remaining health.
- `Heal(Amount)` — Restore health. Returns new health.
- `Kill(Killer)` — Instant kill.
- `GetHealthPercent()` — Returns 0–1.
- `OnDamaged(Amount, NewHealth, DamageCauser)` — BlueprintImplementableEvent.
- `OnHealed(Amount, NewHealth)` — BlueprintImplementableEvent.
- `OnDeath(Killer)` — BlueprintImplementableEvent.
- `OnHealthChanged(NewHealth, NewMaxHealth)` — BlueprintImplementableEvent.
- `OnActorDied` — Delegate. EncounterTrigger binds to this.

Works with `UGameplayStatics::ApplyDamage()` — the same system InteractableTrap uses, so traps can damage enemies.

#### AEnemyCharacterBase (Character, Abstract)
Base class for all enemies. Has HealthComponent auto-created.

**Combat Properties:**
- `MeleeDamage` (float) — Damage per attack. Default 10.
- `AttackRange` (float) — Melee reach distance. Default 150.
- `AttackCooldown` (float) — Seconds between attacks. Default 2.
- `AttackMontage` (UAnimMontage*) — Optional attack animation.

**Movement Properties:**
- `PatrolSpeed` (float) — Walking speed on patrol. Default 150.
- `ChaseSpeed` (float) — Running speed chasing player. Default 400.

**References:**
- `PatrolPath` (APatrolPath*) — Assign a patrol route in Details.
- `HealthComp` (UHealthComponent*) — Auto-created, configure MaxHealth in Details.

**Functions:**
- `PerformMeleeAttack()` — Start attack. Plays montage if set.
- `DealMeleeDamage()` — Apply damage to targets in range. Call from AnimNotify or auto-fires via timer.
- `IsInAttackRange(Target)` — Distance check.

**Events (BlueprintImplementableEvent):**
- `OnAttackStarted()`, `OnAttackHit(Victim, DamageDealt)`, `OnAttackMissed()`
- `OnEnemyDeath()`, `OnEnemyDamaged(Amount, DamageCauser)`

#### AEnemyAIControllerBase (AIController)
Perception-driven AI with states: Idle, Patrolling, Chasing, Attacking, Dead. Auto-assigned to EnemyCharacterBase.

**Perception Properties:**
- `SightRange` (float) — Detection distance. Default 1500.
- `LoseSightRange` (float) — Lose-target distance. Default 2000.
- `PeripheralVisionAngle` (float) — Half-angle of vision cone. Default 60.

**Behavior Properties:**
- `AcceptanceRadius` (float) — Arrival tolerance. Default 50.
- `PatrolPointWaitTime` (float) — Pause at each waypoint. Default 2.

**Runtime State (Read-Only):**
- `CurrentState` (EEnemyAIState) — Idle/Patrolling/Chasing/Attacking/Dead.
- `CurrentTarget` (AActor*) — Usually the player.
- `CurrentPatrolIndex` (int32) — Current waypoint.

**Functions:**
- `SetState(NewState)` — Manual state override.
- `ReturnToPatrol()` — Clear target, resume patrol.
- `SetTarget(NewTarget)` — Manual chase target.

**Events (BlueprintImplementableEvent):**
- `OnStateChanged(OldState, NewState)`, `OnPlayerDetected(Player)`, `OnPlayerLost(Player)`
- `OnPatrolPointReached(PointIndex)`, `OnMoveFailed()`

#### APatrolPath (Actor)
Waypoint holder for enemy patrol routes.

- `PatrolPoints` (TArray<USceneComponent*>) — Add child Scene Components as waypoints.
- `bLoopPath` (bool) — True = loop, false = ping-pong. Default true.
- `bDrawDebug` (bool) — Draw lines between waypoints in editor.
- `GetPatrolPoint(Index)` — World location of a waypoint.
- `GetNumPatrolPoints()` — Total count.
- `GetNextIndex(CurrentIndex)` — Next index respecting loop/ping-pong.

#### AEncounterTrigger (extends InteractableBase)
"Player enters → enemies spawn → kill all → door unlocks." Plugs into the linking system.

**Configuration:**
- `EnemyClass` (TSubclassOf<AEnemyCharacterBase>) — The enemy BP to spawn.
- `EnemyCount` (int32) — How many to spawn. Default 3.
- `SpawnPoints` (TArray<USceneComponent*>) — Add child components as spawn positions.
- `bActivateOnOverlap` (bool) — Start on player overlap. Default true.
- `TriggerExtent` (FVector) — Half-size of trigger box.
- `bActivateLinkedOnStart` (bool) — Activate linked interactables when encounter starts (e.g., lock doors).
- `bDeactivateLinkedOnClear` (bool) — Deactivate linked interactables when cleared (e.g., unlock doors).

**Runtime State (Read-Only):**
- `bEncounterActive` (bool) — Is encounter in progress.
- `EnemiesRemaining` (int32) — Alive enemy count.
- `SpawnedEnemies` (TArray) — All spawned enemies.

**Functions:**
- `StartEncounter()` — Manual trigger.
- `GetEnemiesRemaining()` — Alive count.

**Events (BlueprintImplementableEvent):**
- `OnEncounterStarted()`, `OnEnemySpawned(Enemy)`, `OnEnemyKilled(Enemy, Remaining)`, `OnEncounterCleared()`

### Dialogue System (v1.4.0)

Text presentation with player choices. Works on any actor via component, or use the convenience InteractableDialogue actor. Choices can optionally set flags (via KeyInventoryComponent) and activate/deactivate linked interactables.

#### FDialogueChoice (Struct)
Configured per-entry in the Choices array in Details panel.

- `ChoiceText` (FText) — Text shown to the player.
- `RequiredFlag` (FName) — Flag the initiator must have (in KeyInventoryComponent) to see this choice. Blank = always visible.
- `FlagToSet` (FName) — Flag added to the initiator's KeyInventoryComponent when chosen.
- `LinkedInteractable` (AInteractableBase*) — Interactable to activate/deactivate when chosen.
- `bDeactivateLinked` (bool) — If true, deactivate instead of activate.

#### UDialogueComponent (ActorComponent)
Add to any actor — NPCs, books, signs, shrines, enemies.

**Content:**
- `SpeakerName` (FText) — Speaker name or title.
- `BodyText` (FText) — Main text body shown to player.
- `Portrait` (UTexture2D*) — Optional portrait/illustration.
- `Choices` (TArray<FDialogueChoice>) — Configure in Details panel.

**Config:**
- `bDisableMovementDuringDialogue` (bool) — Freeze player during dialogue. Default true.
- `bIsRepeatable` (bool) — Can be triggered again after completion. Default true.

**Runtime State (Read-Only):**
- `bIsDialogueActive` (bool) — Is dialogue currently showing.
- `bHasBeenCompleted` (bool) — Has been completed at least once.

**Functions:**
- `StartDialogue(Initiator)` — Open dialogue. Filters choices by initiator's flags.
- `CancelDialogue()` — Close without choosing.
- `SelectChoice(ChoiceIndex)` — Pick a choice. Applies consequences and closes.
- `GetAvailableChoices(Initiator)` — Returns filtered choices array.

**Events (BlueprintImplementableEvent):**
- `OnDialogueOpened(SpeakerName, BodyText, Portrait, AvailableChoices)` — UI binds here.
- `OnChoiceSelected(ChoiceIndex, SelectedChoice)` — Fires after choice.
- `OnDialogueClosed()` — Fires on close.

**Delegate:**
- `OnDialogueChoiceMade` — Broadcast for external binding (SequenceGate, quests).

#### AInteractableDialogue (extends InteractableBase)
Convenience actor. Pre-wires DialogueComponent. Inherits linking, audio, prompts. Interact → dialogue opens → choose → consequences fire.

### Inventory System (v1.6.0)

Physical item collection with quantities and spawn-back. Unlike KeyInventoryComponent (abstract flags), this handles items students can see, collect, count, and produce back into the world. Students write their own combination logic.

#### FInventoryEntry (Struct)
Configured per-entry in the Items array or created at runtime.

- `ItemTag` (FName) — Unique identifier (e.g., "HealthPotion", "IronOre").
- `Quantity` (int32) — Stack count. Default 1.
- `ItemClass` (TSubclassOf<AActor>) — BP class for spawn-back. Auto-set from GetClass() on collect.
- `DisplayName` (FText) — UI label.
- `Icon` (UTexture2D*) — UI icon.

#### UInventoryComponent (ActorComponent)
Add to any actor. Auto-created on PlayerCharacterBase.

**Storage:**
- `Items` (TArray<FInventoryEntry>) — All held items. Pre-populate in Details panel for starting inventory.

**Functions:**
- `AddItem(ItemTag, Quantity, ItemClass, DisplayName, Icon)` — Add to inventory. Stacks if exists.
- `RemoveItem(ItemTag, Quantity)` — Remove quantity. Quantity=0 removes all. Returns bool.
- `HasItem(ItemTag)` — Simple existence check (mirrors HasKey).
- `HasItemQuantity(ItemTag, RequiredQuantity)` — Quantity-aware gating ("need 3 gems").
- `GetItemCount(ItemTag)` — Current quantity (0 if not held).
- `GetAllItems()` — Returns full Items array.
- `GetUniqueItemCount()` — Number of distinct item types.
- `FindItem(ItemTag, OutEntry)` — Returns bool + fills FInventoryEntry output.
- `ClearInventory()` — Remove everything.
- `SpawnItem(ItemTag, SpawnTransform)` — Spawn item back into world, remove 1 from inventory. Returns spawned AActor*.

**Events (BlueprintImplementableEvent):**
- `OnItemAdded(ItemTag, NewQuantity, AmountAdded)`
- `OnItemRemoved(ItemTag, NewQuantity, AmountRemoved)`
- `OnInventoryCleared()`

**Delegate:**
- `OnInventoryChanged` — Broadcasts (ItemTag, NewQuantity, Delta). Delta positive for add, negative for remove.

#### AInteractableInventoryItem (extends InteractableBase)
World-placed collectible item. Mirrors InteractablePickup pattern but grants physical items instead of key flags. Inherits linking, audio, prompts, state.

**Item Properties:**
- `ItemTag` (FName) — Identifier (must match when checking HasItem).
- `Quantity` (int32) — How many granted on pickup. Default 1.
- `ItemDisplayName` (FText) — UI label. Default "Item".
- `ItemIcon` (UTexture2D*) — UI icon.

**Pickup Properties:**
- `bAutoPickupOnOverlap` (bool) — Auto-collect on walk-over. Default false.
- `PickupRadius` (float) — Overlap radius. Default 50.
- `bDestroyOnPickup` (bool) — Destroy after collection. Default true.

**Functions:**
- `ResetCollectionState()` — Reset for re-collection (called by SpawnItem automatically).

**Events (BlueprintImplementableEvent):**
- `OnCollected(Collector)` — When item is picked up.
- `OnProduced(Producer)` — When item is spawned back via SpawnItem.

**Collect Flow:** Player interacts → item finds InventoryComponent → AddItem(tag, qty, GetClass()) → plays sound → SetActive(true) → hides/destroys. GetClass() captures the student's BP class for spawn-back.

**Linking Integration:** SetActive(true) on collect triggers the linking system. Link a door to an inventory item → collect gem → door opens. Zero Blueprint needed.

### Player Character (v1.5.0)

C++ base class for the player character. Provides crouch, jump, animation state, and auto-created components. Mirrors the EnemyCharacterBase pattern. Input is NOT bound in C++ — wire Input Actions to the functions below in your Blueprint's Event Graph.

#### APlayerCharacterBase (Character)
Re-parent BP_CombatCharacter to this class. All existing Blueprint logic remains intact.

**Movement Properties:**
- `WalkSpeed` (float) — Normal walking speed. Default 500.
- `CrouchSpeed` (float) — Speed while crouching. Default 250.

**Crouch Properties:**
- `bCanPlayerCrouch` (bool) — Enable/disable crouch. Default true.
- `CrouchedHalfHeight` (float) — Capsule half-height when crouching. Default 44.
- `bToggleCrouch` (bool) — Press-to-toggle vs hold-to-crouch. Default true.

**Jump Properties:**
- `bCanPlayerJump` (bool) — Enable/disable jump. Default true.
- `JumpStrength` (float) — Vertical velocity when jumping. Default 500.

**Components (auto-created):**
- `KeyInventoryComp` (UKeyInventoryComponent*) — Works with locked doors and dialogue flags.
- `HealthComp` (UHealthComponent*) — Player takes damage from traps and enemies.
- `InventoryComp` (UInventoryComponent*) — Physical item storage with quantities and spawn-back.

**Animation State (Read-Only, updated every tick):**
- `Speed` (float) — Current movement speed. 0 = idle.
- `bIsCrouching` (bool) — Currently crouching.
- `bIsFalling` (bool) — Currently in the air.
- `bIsJumping` (bool) — Ascending from a jump.

**Functions (call from Blueprint Input Events):**
- `StartCrouch()` — Begin crouching (hold mode).
- `StopCrouch()` — Stop crouching (hold mode).
- `ToggleCrouch()` — Toggle crouch on/off (toggle mode).
- `DoJump()` — Jump. If crouching, uncrouches first.
- `GetKeyInventory()` — Returns KeyInventoryComponent.
- `GetHealthComponent()` — Returns HealthComponent.
- `GetInventory()` — Returns InventoryComponent.

**Events (BlueprintImplementableEvent):**
- `OnCrouchStarted()`, `OnCrouchEnded()`
- `OnJumpStarted()`, `OnPlayerLanded(FHitResult)`
- `OnPlayerDamaged(Amount, DamageCauser)`, `OnPlayerDeath(Killer)`

**Damage:** Routes `UGameplayStatics::ApplyDamage()` to HealthComponent, same as EnemyCharacterBase.

---

## Student Update Workflow

Students do NOT use Git. They download ZIP files from GitHub.

1. **BACKUP:** Copy `Content/_StudentWork/` to Desktop
2. **DELETE:** Remove old GAME356kit folder
3. **DOWNLOAD:** Get new ZIP from GitHub (Code → Download ZIP)
4. **EXTRACT:** To same location
5. **RESTORE:** Copy `_StudentWork/` back into `Content/_StudentWork/`
6. **REOPEN:** Launch .uproject in UE 5.6

This works because student work is isolated in `_StudentWork/` and instructor updates only touch `_Core/`, `_Kit/`, and `Plugins/`.

---

## Course Structure and Assignment Arc

**GAME 356 — Applied Principles: Game Design**
SCAD, Winter 2025. Tuesdays/Thursdays → transitioned to Mondays/Wednesdays.
Section A01, CRN 22642, FORTY5 263.

### Assignment Sequence

| # | Title | Weight | Status |
|---|-------|--------|--------|
| 1 | Story Telling and Graphing — Malifaux Faction Quest (Written Backwards) | 20% | COMPLETE |
| 2 | Encounter Design — Level Planning Package (Paper Maps) | 20% | COMPLETE |
| 3 | Level Construction — Blockout, Light, and Encounters (Unreal) | 22.5% | IN PROGRESS |
| 4 | TBD | TBD | Not yet planned |

**The pedagogical arc:** Quest design on paper → spatial planning on paper → building in engine. Each assignment feeds the next. "Drawing is the cheapest form of building."

### Assignment 1 — Malifaux Faction Quest
Students chose a Malifaux faction (Wyrd Games IP, educational use), defined a quest goal, worked backwards to build clues/beats/branches, produced a quest design document and flow graph. Delivered with a 5-minute pitch and class critique.

### Assignment 2 — Encounter Design Level Planning Package
Students translated their Assignment 1 quest into professional level design planning documents — the kind you'd hand a level designer before opening Unreal. Paper maps, encounter detail sheets, environmental storytelling plans with specific "what happened here?" callouts and object placement.

Design principles applied:
- Deny / Reveal / Reward
- One-Way Shortcut Back
- Rule of Threes
- Snack / Meal / Feast pacing
- Sightlines and Framing
- Environmental Storytelling (heaviest weight — Tim's specialty)
- Designing for the Kit (anticipating modular constraints)

### Assignment 3 — Level Construction (CURRENT)
**Due:** Friday, February 27, 2026 at 11:59 PM
**Weight:** 22.5%
**Sessions:** 5 (Wed Feb 11 through Wed Feb 25)

Students build the strongest section of their paper plan as a playable level in Unreal.

| Session | Date | Focus |
|---------|------|-------|
| 1 | Wed Feb 11 | Kit setup, modular building, blockout |
| 2 | Mon Feb 16 | Painting with light (Pely approach), scope-down desk crit |
| 3 | Wed Feb 18 | Combat kit update lands, encounter integration |
| 4 | Mon Feb 23 | Environmental storytelling pass, polish |
| 5 | Wed Feb 25 | Presentations and critique |

**Key milestones:**
- D1 (Session 2): Blockout + Scope Note
- D2 (Session 3): Lighting Pass + Scope Lock
- D3 (Session 4): Encounters + Interactables
- D4 (Session 5): Final Playable Level + Process Note
- D5 (Session 5): Presentation + Crit

**Rubric weights:** Spatial Design 15, Painting with Light 20, Environmental Storytelling 20, Encounters 15, Scope Management 10, Presentation 10, Process 10.

Lighting is weighted as heavily as environmental storytelling — this is deliberate. "Painting with light" is a design skill, not a polish pass.

---

## Design Philosophy and Teaching Principles

These aren't just rubric items — they're the design language of the course.

### Environmental Storytelling
Every space answers "what happened here?" through placed objects, not text. A skeleton reaching for a locked door. A table set for dinner with chairs knocked over. Claw marks on the inside of a container. This is design, not decoration. Heaviest-weighted element in both Assignment 2 and 3.

### Deny / Reveal / Reward
Control what the player sees and when. Deny them the full picture. Reveal it at the right moment. Reward their attention. Works at every scale. Tim's first Oblivion Gate used this structure.

### One-Way Shortcut Back
Loop the player back to the entrance through a one-way path — a door that only opens from one side, a drop-down, an unlocked gate. Respects the player's time. Creates closure. Developed collaboratively on the Oblivion team.

### Painting with Light
Light is a design tool, not a utility. It guides the player forward, hides what should be hidden, reveals what should be revealed, and shifts mood to signal changes in tone or danger. Named for Istvan Pely's approach on Oblivion. Students in this course are artists — this lesson connects their art skills to level design.

### Rule of Threes
Three points of interest visible at decision points.

### Snack / Meal / Feast
Pacing model — small pickups, medium encounters, big setpieces.

### Modular Kit Design
All building is done with modular tile pieces. Spaces must align to the kit's grid and constraints. Organic freeform shapes are expensive; kit-friendly shapes are cheap. Joel Burgess's GDC 2016 talk "The Building Blocks of Exploration" covers this in depth.

---

## Current Work and Upcoming Tasks

### COMPLETE: Combat AI System (v1.3.0)
Delivered before Session 3. C++ classes in `Plugins/GAME356Core/Source/GAME356Core/Public/AI/` and `Components/`. Enemy characters with perception-driven AI, patrol paths, encounter triggers that plug into the interactable linking system. Students drag, configure, done — same workflow as doors and levers.

### COMPLETE: Dialogue System (v1.4.0)
UDialogueComponent in `Components/` and AInteractableDialogue in `Interactables/`. Single-page text with configurable choices. Each choice can require flags, set flags (via KeyInventoryComponent), and activate/deactivate linked interactables. Works on any actor or as a standalone interactable.

### COMPLETE: Inventory System (v1.6.0)
UInventoryComponent in `Components/` and AInteractableInventoryItem in `Interactables/`. Physical item collection with stackable quantities and spawn-back. Students collect items by interacting with world-placed InteractableInventoryItem actors, query with HasItem/GetItemCount, and spawn items back with SpawnItem. GetClass() on collect captures the student's BP class so spawn-back recreates their exact Blueprint. Combination logic is student-driven via RemoveItem + AddItem.

### Docs to Maintain
All course documents live in `Docs/` at the repo root:
- `Docs/GAME356_Kit_Setup_Guide.md` — Step-by-step Blackboard guide for project setup
- `Docs/GAME356_Assignment3_Brief.md` — Assignment 3 brief
- (Future) `Docs/GAME356_Assignment3_Companion.md` — Extended teaching content for Assignment 3 (painting with light, Pely philosophy, modular building principles)

### Version Bumping
Version is tracked in `Plugins/GAME356Core/Source/GAME356Core/Public/GAME356Version.h`.
When pushing updates, bump the version number and update README.md to match.

---

## Conventions

### Code Style (C++)
- Unreal Engine conventions (prefix A for Actors, U for UObjects, F for structs, b for bools)
- All new interactable classes inherit from AInteractableBase
- BlueprintNativeEvent for functions students override
- BlueprintImplementableEvent for pure BP callbacks
- EditAnywhere + BlueprintReadWrite for properties students configure in Details panel
- ClassGroup=(GAME356) on all plugin classes

### File Naming
- Student folders: `_StudentWork/Lastname_F/`
- Student levels: Short names (path length matters in UE)
- Documents: `GAME356_[Topic].md`

### Commit Messages
- Format: `v[X.Y.Z]: Brief description of what changed`
- Example: `v1.1.3: Add door lock types, interactable linking, and press animation`

### Git
- Main branch only. No branching workflow — students don't use Git.
- .gitignore is configured for UE5 (Intermediate/, Saved/, DerivedDataCache/, etc.)
- .gitattributes handles binary files (uasset, umap tracked as LFS or binary)

---

## Reference Materials

### GDC Talks (assigned viewing)
- **Joel Burgess — "Level Design in a Day: Sense of Place"** (GDC 2017)
- **Joel Burgess — "Level Design in a Day: Processes and Experiences"** (GDC 2014)
- **Joel Burgess — "The Building Blocks of Exploration: Modular Level Design in Fallout 4"** (GDC 2016)

### Supplementary
- **Steve Lee — "Level Design Workshop: Designing Memorable Moments"** (GDC 2017)
- **Naughty Dog — "Uncharted 4: Building Worlds in a Day"** (GDC 2016)

### Course Textbooks (recommended)
- *Game Balance* — Schreiber & Romero (CRC Press, 2021)
- *Rules of Play* — Salen Tekinbaş & Zimmerman (MIT Press, 2003)
- *Games, Design and Play* — Macklin & Sharp (Addison-Wesley, 2016)
- *Video Game Level Design* — Salmond (Bloomsbury, 2021)

---

## Planning Pipeline

This project uses a split workflow:

**Claude.ai (Project chat):** Planning, curriculum design, assignment drafting, pedagogical decisions, iterative discussion. This is where documents are authored and refined.

**Claude Code (this repo):** File creation, C++ development, git operations, repo maintenance. Reads this CLAUDE.md for context on every session.

When documents are finalized in the chat, Tim copies them into the repo's `Docs/` folder and uses Claude Code to commit and manage them.

When C++ work is needed (combat system, plugin extensions), Claude Code works directly in the repo with full context from this file.

**This file is the bridge. Keep it current.**
