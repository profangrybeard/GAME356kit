# Combat & Dialogue System — Editor Setup Guide
# GAME356Kit v1.4.0

The C++ framework is compiled and ready. This guide covers the **editor-side setup** — Blueprints, NavMesh, and level configuration that can't be done in code.

---

## Prerequisites

- GAME356Kit project opens in UE 5.8 without errors
- Plugin DLL is up to date (if you see compile prompts, say Yes)
- You can see GAME356 classes in the Blueprint class picker (EnemyCharacterBase, InteractableDialogue, etc.)

---

## 1. NavMesh Setup (Required for AI)

Enemies use NavMesh pathfinding. Without this, they stand still.

1. **Place a NavMeshBoundsVolume** — In the Place Actors panel, search "NavMeshBoundsVolume"
2. **Scale it** to cover your entire playable area (floors, corridors, rooms)
3. **Verify** — Press **P** in the viewport to toggle NavMesh visualization. Green = walkable.
4. If NavMesh doesn't appear, check that your floor meshes have collision

> **Common issue:** NavMesh only generates on surfaces with collision. Modular dungeon tiles should work out of the box. If using BSP or landscape, verify collision is enabled.

---

## 2. Create Enemy Blueprints

All enemy Blueprints go in `Content/_Kit/Variant_Combat/Blueprints/AI/BOTS/`.

### BP_Enemy_Melee (Minimum Viable Enemy)

1. **Right-click** in Content Browser → Blueprint Class → search "EnemyCharacterBase" → Select
2. Name it `BP_Enemy_Melee`
3. **Open it** and configure in the Details panel:

**Mesh Setup:**
- Select the Mesh component → assign a Skeletal Mesh (use the mannequin or Medieval Dungeon character if available)
- Assign an Animation Blueprint if you have one, or set an idle animation

**Combat Properties (Details panel):**
- `Melee Damage`: 20 (default)
- `Attack Range`: 150 (default)
- `Attack Cooldown`: 2.0 (default)
- `Attack Montage`: Leave blank for now (uses timer-based attack)

**Movement Properties:**
- `Patrol Speed`: 150 (walking)
- `Chase Speed`: 400 (running)

**Health (expand HealthComp):**
- `Max Health`: 100 (default)
- `Destroy On Death`: true (removes corpse after delay)
- `Destroy Delay`: 5.0

4. **Compile and Save**

### Variant Enemies (Optional)

Create additional BP children of EnemyCharacterBase with different stat configurations:
- **BP_Enemy_Heavy** — High health (200), slow (Chase 250), high damage (40)
- **BP_Enemy_Fast** — Low health (50), fast (Chase 600), low damage (10)
- **BP_Enemy_Sentinel** — No patrol path, high sight range (2500), guards a position

These are just stat variations — same base class, different numbers in Details.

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
4. **Link to doors**: In the `Linked Interactables` array, add any doors that should lock during combat
   - `Activate Linked On Start`: true (locks doors when encounter starts)
   - `Deactivate Linked On Clear`: true (unlocks doors when all enemies dead)

### How Linking Works

- Encounter starts → `SetActive(true)` → linked doors receive `OnLinkedStateChanged(true)` → doors lock
- All enemies killed → `SetActive(false)` → linked doors receive `OnLinkedStateChanged(false)` → doors unlock

This uses the same InteractableBase linking system as levers and buttons.

---

## 5. Player Character Integration

The player needs to be able to take and deal damage.

### Add HealthComponent to Player

1. Open your **player character Blueprint** (in `_Core/ThirdPerson/` or your custom one)
2. **Add Component** → search "HealthComponent" → add it
3. Configure `Max Health` in Details (default 100)

### Player Receives Damage

The enemy's `DealMeleeDamage()` calls `UGameplayStatics::ApplyDamage()`. The player character needs to handle this:

1. In the player BP, override **Event Any Damage** (or **TakeDamage** in C++)
2. Route the damage to the player's HealthComponent: `HealthComp→ApplyDamage(Damage, DamageCauser)`
3. Optionally bind to `OnDeath` to trigger game over

### Player Deals Damage (Melee)

Wire a melee attack input to call `UGameplayStatics::ApplyDamage()` on hit actors:

1. On attack input → sphere trace or overlap check in front of player
2. For each hit actor → `Apply Damage` node (amount, causer = self)
3. Enemies automatically route damage through their `TakeDamage()` override

> **Note:** InteractableTrap also uses `ApplyDamage()` — so traps can damage both enemies and the player if both have HealthComponents.

---

## 6. Dialogue System Setup

### Option A: BP_TalkingNPC (Easiest)

1. **Place `BP_TalkingNPC`** in your level (Place Actors, GAME356: Dialogue & Inventory)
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
- Ensure the **player character has a KeyInventoryComponent** (should already have one for door keys)
- A choice with `Flag To Set = "HasMetGuard"` calls `AddKey("HasMetGuard")`
- A choice with `Required Flag = "HasMetGuard"` checks `HasKey("HasMetGuard")`
- This means a dialogue choice can grant a key that opens a locked door — same system

---

## 7. Quick Reference — What Goes Where

| What | Where | Notes |
|------|-------|-------|
| Enemy Blueprints | `_Kit/Variant_Combat/Blueprints/AI/BOTS/` | BP children of EnemyCharacterBase |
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
| Doors don't lock/unlock | Not linked | Add doors to EncounterTrigger's LinkedInteractables array |
| Dialogue choices missing | Flag not set | Check RequiredFlag — player needs that flag in KeyInventoryComponent |
| Player takes no damage | The character isn't based on PlayerCharacterBase | Use BP_CombatCharacter or a child of PlayerCharacterBase. Damage reaches its HealthComponent by itself |

---

## Version History

- **v1.3.0** — Combat AI system (EnemyCharacterBase, EnemyAIControllerBase, PatrolPath, EncounterTrigger, HealthComponent)
- **v1.4.0** — Dialogue system (DialogueComponent, InteractableDialogue), AIControllerClass bugfix
