# GAME356 Kit — Setup Guide

This guide walks you through downloading, setting up, and using the GAME356 Kit in Unreal Engine 5.8.

---

## 1. Download and Extract

1. Get the kit's ZIP file. Your professor may have posted it on your course site (Blackboard, at SCAD)
2. Or, if you have access on GitHub, open the repository and click **Code → Download ZIP**
3. Extract the ZIP to a location with a short path (e.g., `C:\GAME356\GAME356kit\`)
   - Avoid deep folder paths — Unreal has a 260-character path limit on Windows
4. Open `GAME356_Kit.uproject` by double-clicking it
   - If prompted, select **Unreal Engine 5.8**

---

## 2. Folder Structure

```
Content/
  _Core/          ← Core systems (GameMode, Input, ThirdPerson) — DO NOT MODIFY
  _Kit/           ← Example blueprints, levels, and assets — DO NOT MODIFY
  _StudentWork/   ← YOUR WORK GOES HERE
```

**Important:** Only work inside `_StudentWork/`. This keeps your work safe when updating to new kit versions.

### Create Your Folder

1. In the Content Browser, navigate to `_StudentWork/`
2. Right-click → **New Folder**
3. Name it `Lastname_F` (e.g., `Smith_J`)
4. Create your levels and Blueprints inside this folder

---

## 3. GameMode Requirement

Every level you create must use the kit's GameMode:

1. Open your level
2. Go to **Window → World Settings**
3. Under **GameMode Override**, select **BP_GAME356_GameMode**
4. This gives you the third-person character with interaction support

---

## 4. Using Interactables

The kit provides ready-to-use interactable Blueprints in `_Kit/Blueprints/`.

### Basic Workflow

1. Open the **Place Actors** panel (Window, then Place Actors) and pick **GAME356: Interactables**. The same Blueprints are in `_Kit/Blueprints/` in the Content Browser
2. Drag one into your level: a door, `BP_Lever`, `BP_Button`, `BP_Torch`, `BP_SpikeTrap`, `BP_FireTrap`, `BP_Key` or `BP_Note`. `BP_Gem` and `BP_TalkingNPC` are under **GAME356: Quest, Dialogue & Inventory**
3. Select it and configure in the **Details** panel
4. To link interactables (e.g., lever opens door):
   - Select the lever
   - In Details, find **LinkedInteractables**
   - Click **+** and use the eyedropper to pick the door

### See It Working

Open `_Kit/Levels/Lvl_Examples`. Each of its 14 rooms shows one feature, and the sign inside lists the settings to use. You can copy a room's actors into your own level.

`_Kit/Levels/Lvl_ExampleQuest` is a short quest from start to finish. To build one, see **Turn a quest into a level** in `README.md`.

### Notes and Dialogue

- **`BP_Note`:** select it and type a **Title** and **Body Text**. The text shows on screen when the player reads it
- **`BP_TalkingNPC`:** select it, click **Dialogue Component** in the Details panel, then set **Speaker Name**, **Body Text** and **Choices**

Keep the text to about a page. Longer text shrinks to fit the screen.

### Creating Custom Interactables

The quickest way to use your own art:

1. In the Content Browser, right-click a kit Blueprint such as `BP_Lever` and choose **Duplicate**. Move the copy into `_StudentWork/Lastname_F/`
2. Open the copy and swap the meshes in the **Viewport**
3. Keep the component tag on the part that moves. To check it, select the part and search the Details panel for **Component Tags**

| Tag | Use it on | What happens |
|---|---|---|
| `Moving` | A lever's handle, a button's cap, a trap's spikes | The part moves by itself. Where you place it is its resting position |
| `LitOnly` | A flame or glowing bulb on a light, or flames on a trap | The part shows only while the light is on, or the trap is armed |

To start from nothing, make a **Blueprint Class** from a plugin class such as `InteractableLever`, then add meshes and tags the same way. The mesh needs collision that blocks **Visibility**, or the player can't aim at it.

For custom behavior, use events like `OnInteract` and `OnStateChanged` in the Event Graph.

---

## 5. Combat System Setup

The combat system (v1.3.0) lets you create enemy encounters.

### NavMesh Setup (REQUIRED for enemies)

Enemies use NavMesh pathfinding. You must place a NavMeshBoundsVolume:

1. In the **Place Actors** panel, search for **NavMeshBoundsVolume**
2. Drag it into your level
3. Scale it to cover your entire playable area (enemies can only walk where NavMesh exists)
4. Press **P** to visualize the NavMesh — green areas are walkable
5. If you see gaps, make the volume larger or check for blocking geometry

### Creating an Enemy

The quickest way is to place `BP_Enemy_Melee` from **GAME356: Combat**. To make your own:

1. In your folder, create a new Blueprint based on **EnemyCharacterBase**
2. Add a Skeletal Mesh (or Static Mesh for blockout)
3. Configure in Details:
   - **MeleeDamage** — damage per hit
   - **AttackRange** — how close the enemy needs to be
   - **PatrolSpeed / ChaseSpeed** — movement speeds
   - **AttackMontage** — optional attack animation

### Setting Up a Patrol Path

1. Place a **PatrolPath** actor in your level
2. In Details, click **Add** and choose **Scene Component**. Repeat for each waypoint
3. Name them in the order to visit them: `Point1`, `Point2` and so on. Leave **PatrolPoints** empty
4. Drag each child component to a position in the viewport
5. Assign this PatrolPath to your enemy's **PatrolPath** property

### Creating an Encounter

1. Place an **EncounterTrigger** in your level
2. Configure in Details:
   - **EnemyClass** — your enemy Blueprint
   - **EnemyCount** — how many to spawn
   - **TriggerExtent** — size of the trigger volume
3. Click **Add**, choose **Scene Component** and position it where an enemy should appear. Leave **SpawnPoints** empty
4. To lock doors during combat: add doors to **LinkedInteractables**
   - **Seal Linked Doors** (on by default) closes and bars them when the encounter starts. When every enemy is gone, each door goes back to its own lock setting
   - Turn on **Open Linked Doors On Clear** if the doors should also open at the end

---

## 6. Inventory System

The inventory system (v1.6.0) lets players collect physical items in the world, carry them with quantities, and produce them back into the world when needed. Unlike key pickups (which grant invisible flags), inventory items are things players can see, count, and use.

### Quick Start — Collectible Item in 3 Minutes

In a hurry? `BP_Gem` is ready to drag in. To make your own:

1. In your `_StudentWork/Lastname_F/` folder, right-click → **Blueprint Class**
2. Search for **InteractableInventoryItem** as the parent class
3. Name it something descriptive (e.g., `BP_HealthGem`)
4. Open it and add a **Static Mesh** component in the Viewport for the visual
5. In the **Details** panel, configure:
   - **ItemTag** — a unique name like `HealthGem` (this is how the system identifies it)
   - **ItemDisplayName** — what the player sees: `Health Gem`
   - **Quantity** — how many this pickup grants (default 1)
6. Drag your `BP_HealthGem` into your level
7. Play — walk up and interact. The item disappears and goes into your inventory.

That's it. The player character already has an InventoryComponent auto-created.

### Checking if the Player Has an Item

Use this in any Blueprint where you need to gate on an inventory item:

1. Get a reference to the player (e.g., **Get Player Character**)
2. Call **Get Inventory** (returns the InventoryComponent)
3. Call **Has Item** and pass the **ItemTag** (e.g., `HealthGem`)
4. Branch on the result — true means the player is carrying it

For quantity checks (e.g., "need 3 gems"), use **Has Item Quantity** instead and set **Required Quantity** to 3.

### Linking an Item to a Door (Zero Blueprint)

You can make a door open when an item is collected — no Blueprint wiring needed:

1. Place your inventory item and a door in the level
2. Select the inventory item
3. In Details, find **LinkedInteractables**
4. Click **+** and use the eyedropper to pick the door
5. Play — collect the item, the door responds automatically

This works because collecting an item sets it to Active, which triggers the linking system (same as levers and buttons).

### Auto-Pickup on Walk-Over

If you want the item to collect automatically when the player walks over it (like a coin):

1. Select your inventory item in the level (or open the Blueprint)
2. In Details, enable **bAutoPickupOnOverlap**
3. Adjust **PickupRadius** if needed (default 50 units)

### Spawning an Item Back Into the World

The inventory can produce items back into the world. This is useful for placing a key on a pedestal, dropping an item, or any "use item at location" mechanic.

1. Get the player's **InventoryComponent** (via **Get Inventory**)
2. Call **Spawn Item**
3. Pass the **ItemTag** (e.g., `HealthGem`) and a **Spawn Transform** (location/rotation)
4. The function spawns the exact Blueprint that was originally collected and removes one from inventory
5. The spawned item is fully functional — it can be picked up again

### Stacking and Quantities

Items with the same **ItemTag** stack automatically. If the player picks up 3 separate `HealthGem` items, they'll have a single inventory entry with Quantity = 3.

Useful functions for working with quantities:
- **Get Item Count** — returns how many of a specific item the player has
- **Get All Items** — returns the full inventory array (for building an inventory UI)
- **Get Unique Item Count** — how many distinct item types the player holds

### Building a Combination System

The kit gives you collect and produce — combination logic is yours to design. Here's the pattern:

1. Check if the player has the required ingredients: **Has Item** or **Has Item Quantity**
2. Remove the ingredients: **Remove Item** (pass the tag and quantity)
3. Add the result: **Add Item** (pass the new tag, quantity, and optionally a Blueprint class for spawn-back)

Example: combining Iron Ore + Coal → Iron Ingot:
- Check **Has Item** `IronOre` AND **Has Item** `Coal`
- **Remove Item** `IronOre`, Quantity 1
- **Remove Item** `Coal`, Quantity 1
- **Add Item** `IronIngot`, Quantity 1

### Adding a Pickup Sound

Inventory items inherit the audio system from InteractableBase:

1. Open your item Blueprint
2. In Details, find the **Audio** section
3. Assign a sound to **InteractSound** — this plays automatically when collected

### Events You Can Override

Open your item Blueprint's Event Graph to override these:

- **OnCollected** — fires when the item is picked up. Use for VFX, UI popups, screen messages.
- **OnProduced** — fires when the item is spawned back into the world via SpawnItem.

On the player's InventoryComponent:
- **OnItemAdded** — fires when any item is added (tag, new quantity, amount added)
- **OnItemRemoved** — fires when any item is removed

---

## 7. Updating the Kit

When a new version is released:

1. **Back up:** copy your `Content/_StudentWork/` folder to your Desktop
2. **Keep the old project:** rename its folder, for example to `GAME356kit_old`
3. **Download** the new ZIP and extract it to the same location
4. **Restore:** copy `_StudentWork/` into the new `Content/` folder
5. **Open** the project and check your levels before you delete the old one

**Does your level use the dungeon tiles from 1.7.0 or earlier?** They aren't in the kit any more, so you need to copy them across as well. The steps are in `UPDATE_INSTRUCTIONS.txt`.

---

## 8. Common Issues

| Problem | Solution |
|---------|----------|
| No interaction prompt appears | Make sure your level uses **BP_GAME356_GameMode** in World Settings |
| Enemies don't move | Place a **NavMeshBoundsVolume** covering your level and press P to verify |
| Enemies walk through walls | NavMesh may be generating through thin walls — increase wall thickness or adjust NavMesh settings |
| Walls and floors missing after an update | Your level uses the dungeon tiles. See `UPDATE_INSTRUCTIONS.txt` |
| Path too long error | Move your project closer to the drive root (e.g., `C:\GAME356\`) |
| Blueprint can't find C++ classes | Close and reopen the project — the plugin needs to load first |
| Door doesn't respond to lever | Check that the door is in the lever's **LinkedInteractables** array |
| Item doesn't collect | Make sure your character has an **InventoryComponent** (auto-created on PlayerCharacterBase) |
| Item collects but HasItem returns false | The **ItemTag** must match exactly — check spelling and capitalization |
| SpawnItem returns None | The item's **ItemClass** may not be set — make sure the item was originally collected from an InteractableInventoryItem Blueprint (not added manually via AddItem without a class) |
| Same item doesn't stack | Both items must use the exact same **ItemTag** string to stack |

---

## 9. Adding Art from Fab

The kit doesn't include any art packs, and nothing in it needs one. You can block out a level with the shapes in `_Kit/LevelPrototyping/` and bring in art later.

To use a pack such as Medieval Dungeon (free, by Infuse Studio, linked in `ASSETS.md`):

1. Add the pack to your own Fab library
2. Add it to your project from Fab. It goes into its own folder in `Content/`
3. Use its meshes in your levels. Keep the levels and Blueprints you make in `_StudentWork/Lastname_F/`

**Before a kit update,** copy that pack's folder along with `_StudentWork`, and put both back in the same place in the new `Content/` folder. If you skip it, your level opens with those meshes missing.

To use a pack's mesh as a working lever, door or torch, duplicate the kit Blueprint and swap the mesh. See **Creating Custom Interactables** in section 4.
