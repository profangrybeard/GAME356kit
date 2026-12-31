# Combat and Dialogue Guide

For GAME356 Kit 2.0.0. How to set up enemies, patrols, encounters and conversations in your level.

To see each one working first, open `_Kit/Levels/Lvl_Examples`: room 12 is dialogue, 13 is patrols and 14 is an encounter.

---

## Prerequisites

- GAME356Kit project opens in UE 5.8 without errors
- Unreal doesn't ask to rebuild modules. If it does, you have the wrong engine version: choose No and check with your professor
- The Place Actors panel shows the three **GAME356** categories

---

## 1. NavMesh Setup (Required for AI)

Enemies use NavMesh pathfinding. Without this, they stand still.

1. **Place a NavMeshBoundsVolume** — In the Place Actors panel, search "NavMeshBoundsVolume"
2. **Scale it** to cover your entire playable area (floors, corridors, rooms)
3. **Verify** — Press **P** in the viewport to toggle NavMesh visualization. Green = walkable.
4. If NavMesh doesn't appear, check that your floor meshes have collision

> **Common issue:** NavMesh only generates on surfaces with collision. If part of your floor stays uncovered, check that its mesh has collision.

---

## 2. Create Enemy Blueprints

The kit has one ready to use: place `BP_Enemy_Melee` from **GAME356: Combat**. To change its numbers for every copy, or to use your own mesh, make your own.

### Make Your Own Enemy

Keep it in `Content/_StudentWork/Lastname_F/`. The quickest way is to duplicate `BP_Enemy_Melee` into your folder. To start from nothing:

1. **Right-click** in Content Browser → Blueprint Class → search "EnemyCharacterBase" → Select
2. Name it, for example `BP_MyEnemy`
3. **Open it** and configure in the Details panel:

**Mesh Setup:**
- Select the Mesh component → assign a Skeletal Mesh (the mannequins are in `_Kit/Characters/Mannequins/Meshes/`)
- Assign an Animation Blueprint if you have one, or set an idle animation

**Combat Properties (Details panel):**
- `Melee Damage`: 10 (default)
- `Attack Range`: 150 (default)
- `Attack Cooldown`: 2.0 (default)
- `Attack Montage`: Leave blank for now (uses timer-based attack)

**Movement Properties:**
- `Patrol Speed`: 150 (walking)
- `Chase Speed`: 400 (running)

**Health (expand HealthComp):**
- `Max Health`: 100 (default)
- `Destroy On Death`: turn on to remove the body after a delay
- `Destroy Delay`: how long the body stays, in seconds

4. **Compile and Save**

### Variant Enemies (Optional)

Create additional BP children of EnemyCharacterBase with different stat configurations:
- **BP_Enemy_Heavy** — High health (200), slow (Chase 250), high damage (40)
- **BP_Enemy_Fast** — Low health (50), fast (Chase 600), low damage (10)
- **BP_Enemy_Sentinel** — No patrol path, guards a position

These are just stat variations — same base class, different numbers in Details.

**Sight** isn't set on the enemy. To change it, make a Blueprint child of `EnemyAIControllerBase` in your folder, set `Sight Range`, `Lose Sight Range` and `Peripheral Vision Angle` there, then pick it as the **AI Controller Class** in your enemy Blueprint.

---

## 3. Set Up Patrol Paths

1. **Place a PatrolPath** actor in your level (search "PatrolPath" in Place Actors)
2. In the Details panel, **add child Scene Components** as waypoints:
   - Click "Add Component" → Scene Component → name it "Point0", "Point1", etc.
3. **Drag each waypoint** to a position in the viewport
4. Configure:
   - `Loop Path`: true (loops) or false (ping-pong back and forth)
   - `Draw Debug`: true (draws lines between points in editor — helpful for setup)
5. **Assign to enemy**: Select your enemy BP instance in the level → Details → `Patrol Path` → pick the PatrolPath actor

> **Tip:** Place waypoints at positions where an NPC would naturally walk — along corridors, between guard posts, around room perimeters.

---

## 4. Set Up Encounter Triggers

EncounterTrigger is the "arena lock" system: player enters → enemies spawn → kill all → doors unlock.

1. **Place an EncounterTrigger** in your level
2. **Configure in Details:**
   - `Enemy Class`: Set to your BP_Enemy_Melee (or any enemy BP)
   - `Enemy Count`: How many enemies to spawn (default 3)
   - `Activate On Overlap`: true (starts when player enters)
   - `Trigger Extent`: Half-size of the trigger box (scale in viewport is easier)
3. **Add spawn points**: Add child Scene Components and drag them to where enemies should appear
4. **Link to doors**: add any doors that should shut during the fight to `Linked Interactables`

### What Linked Doors Do

| Setting | Default | Effect |
|---|---|---|
| `Seal Linked Doors` | On | Doors close and are barred when the encounter starts. When it's cleared, each goes back to its own lock setting |
| `Open Linked Doors On Clear` | Off | Doors also open when the encounter is cleared |

A door won't close on someone standing in the doorway. It waits until they move.

Other linked things, such as torches and traps, turn on when the encounter starts (`Activate Linked On Start`) and off when it's cleared (`Deactivate Linked On Clear`).

An enemy that falls out of the level or is destroyed counts as defeated, so the player isn't left locked in.

---

## 5. Player Character

The kit's player is ready for combat. It has health, takes damage from enemies and traps, and its attacks hurt `BP_Enemy_Melee` and other enemies based on EnemyCharacterBase. There's nothing to wire up as long as your level uses `BP_GAME356_GameMode`.

If you make your own character, base it on `PlayerCharacterBase`. It adds the Health, Key Inventory and Inventory components for you, and sends damage to its Health component by itself.

**Making your own attack or trap:** use Unreal's **Apply Damage** node on the actor you hit. Enemies and the player both respond to it.

---

## 6. Dialogue System Setup

### Option A: BP_TalkingNPC (Easiest)

1. **Place `BP_TalkingNPC`** in your level (Place Actors, GAME356: Quest, Dialogue & Inventory)
2. **Click Dialogue Component** in its Details panel and set:
   - `Speaker Name`: "Guard Captain"
   - `Body Text`: "Halt! State your business, traveler."
   - `Portrait`: Optional texture
3. **Add choices** to the `Choices` array:
   - Choice 0: `Choice Text` = "I'm here to help" / `Flag To Set` = "FriendlyToGuard"
   - Choice 1: `Choice Text` = "None of your business" / `Flag To Set` = "HostileToGuard"
   - Choice 2: `Choice Text` = "I have a letter for you" / `Required Flag` = "HasLetter" (only visible if player has this flag)
4. **Link consequences**: Drag a door into a choice's `Linked Interactable` to open/close it on selection

### Option B: DialogueComponent on Any Actor

1. **Select any actor** (enemy, NPC mesh, sign, shrine)
2. **Add Component** → search "DialogueComponent"
3. Configure the same properties as above
4. **Call StartDialogue** from your own interaction logic (Blueprint event, overlap, etc.)

### Dialogue UI

The text and choices show on screen by themselves. No widget needed.

To build your own UI instead:

1. Untick **Show Built In Panel** on the Dialogue Component
2. Bind **On Dialogue Started** and show your widget. Get the text from the component and the choices from `GetAvailableChoices`
3. Each choice button calls `SelectChoice(Index)`
4. Bind **On Dialogue Ended** and remove your widget

### Flags and KeyInventoryComponent

Dialogue flags use the same `KeyInventoryComponent` as door keys:
- The kit's player character already has one
- A choice with `Flag To Set = "HasMetGuard"` calls `AddKey("HasMetGuard")`
- A choice with `Required Flag = "HasMetGuard"` checks `HasKey("HasMetGuard")`
- This means a dialogue choice can grant a key that opens a locked door — same system

---

## 7. Quick Reference — What Goes Where

| What | Where | Notes |
|------|-------|-------|
| Your enemy Blueprints | `_StudentWork/Lastname_F/` | BP children of EnemyCharacterBase, or copies of BP_Enemy_Melee |
| PatrolPath actors | In your level | Assign to enemy's PatrolPath property |
| NavMeshBoundsVolume | In your level | Must cover all walkable areas |
| EncounterTrigger | In your level | Link to doors for arena encounters |
| HealthComponent | Built into the player and enemies | Add it to any other actor that should take damage |
| KeyInventoryComponent | On player character BP | For door keys and dialogue flags |
| DialogueComponent | On any actor BP | For NPC/object dialogue |
| InteractableDialogue | In your level | Standalone dialogue actor |
| Dialogue UI | Built in | Untick Show Built In Panel to make your own |

---

## 8. Troubleshooting

| Problem | Cause | Fix |
|---------|-------|-----|
| Enemy stands still | No NavMesh | Place NavMeshBoundsVolume, press P to verify |
| Enemy doesn't chase player | Wrong AI controller | Should auto-assign; if not, check AIControllerClass in BP defaults is EnemyAIControllerBase |
| Enemy walks through walls | NavMesh includes walls | Verify NavMesh only covers floor surfaces |
| Enemy ignores player | Perception not triggering | Check SightRange (default 1500), ensure player is a Pawn |
| EncounterTrigger doesn't fire | Overlap not set | Verify bActivateOnOverlap = true, check TriggerExtent size |
| Doors don't lock/unlock | Not linked, or Seal Linked Doors is off | Add doors to EncounterTrigger's LinkedInteractables array and check the setting |
| Dialogue choices missing | Flag not set | Check RequiredFlag — player needs that flag in KeyInventoryComponent |
| Player takes no damage | The character isn't based on PlayerCharacterBase | Use BP_CombatCharacter or a child of PlayerCharacterBase. Damage reaches its HealthComponent by itself |

---

## Version History

- **v1.3.0** — Combat AI system (EnemyCharacterBase, EnemyAIControllerBase, PatrolPath, EncounterTrigger, HealthComponent)
- **v1.4.0** — Dialogue system (DialogueComponent, InteractableDialogue), AIControllerClass bugfix
- **v2.0.0** — Quests and test commands. Encounters seal and release doors, notes and dialogue show on screen, ready-made Blueprints. See `Release_Notes_v2.0.0.md`
