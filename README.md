# GAME356 Kit

A pre-configured Unreal Engine 5.8 project with C++ plugin for SCAD GAME356 students.

**Current Version:** 1.7.0

## What's Included

- **Modular Medieval Dungeon** tile set for level building
- **Interactable System** — doors, levers, buttons, lights, traps, trigger volumes, sequence gates
- **Combat AI System** — enemies, patrol paths, encounter triggers with door linking
- **Dialogue System** — text with player choices, flag gating, and interactable consequences
- **Third-Person Character** with interaction and combat support
- **Example Levels** and Blueprints ready to study and extend

## Setup

1. Download the ZIP from the releases
2. Extract to your desired location
3. Open `GAME356_Kit.uproject` in Unreal Engine 5.8
4. See `Docs/GAME356_Kit_Setup_Guide.md` for detailed setup instructions

## Folder Structure

```
Content/
  _Core/          <- Core assets (DO NOT MODIFY)
  _Kit/           <- Example assets (DO NOT MODIFY)
  _StudentWork/   <- YOUR WORK GOES HERE
Plugins/
  GAME356Core/    <- C++ plugin (DO NOT MODIFY)
Docs/             <- Setup guides and assignment briefs
```

## Plugin Features

### Interactable System
All interactables share a common base (InteractableBase) with state management, audio, visual feedback, and linking. Place them in your level, configure in the Details panel — no C++ needed.

- **Doors** — Open/close, lock types (key, lever, button), one-way shortcut support
- **Levers & Buttons** — Toggle state, link to doors/lights/traps
- **Lights** — Controllable lights that respond to interactable state
- **Traps** — Proximity or interaction triggered, configurable damage and reset
- **Trigger Volumes** — Enter/exit activation with multiple modes
- **Sequence Gates** — Monitor multiple interactables, activate when all conditions met

### Combat AI System (v1.3.0)
Drag-and-configure combat encounters using the same workflow as doors and levers.

- **HealthComponent** — Add to any actor for health, damage, and death events
- **PatrolPath** — Place waypoints for enemy patrol routes
- **EnemyCharacterBase** — Base enemy with melee attack, configurable damage/speed
- **EnemyAIControllerBase** — Perception-driven AI with patrol, chase, and attack states
- **EncounterTrigger** — "Player enters → enemies spawn → kill them all → door unlocks"

### Dialogue System (v1.4.0)
Present text with player choices. Works as a component on any actor or as a standalone interactable.

- **DialogueComponent** — Add to any actor (NPCs, books, signs, enemies) for dialogue with choices
- **InteractableDialogue** — Convenience actor that pre-wires the component with InteractableBase
- **FDialogueChoice** — Per-choice: display text, optional required flag, flag to set, linked interactable
- Flags use **KeyInventoryComponent** — dialogue flags and door keys share the same system

### Inventory System (v1.6.0)
Physical item collection with stackable quantities and spawn-back.

- **InventoryComponent** — Add to any actor for item storage with AddItem, RemoveItem, HasItem, SpawnItem
- **InteractableInventoryItem** — World-placed collectible item, same workflow as InteractablePickup
- **Auto-created on PlayerCharacterBase** — works out of the box
- Spawn-back recreates the student's exact Blueprint class via GetClass()

### Player Character (v1.5.0)
C++ base class for the player with crouch, jump, and auto-created components.

- **PlayerCharacterBase** — Crouch, jump, configurable movement speeds, animation state variables
- **Auto-created HealthComponent** — Player takes damage from traps and enemies out of the box
- **Auto-created KeyInventoryComponent** — Locked doors and dialogue flags work without manual setup
- **Auto-created InventoryComponent** — Physical item collection works without manual setup
- Animation state: `Speed`, `bIsCrouching`, `bIsFalling`, `bIsJumping` — read from Animation Blueprints

## Updating

See `UPDATE_INSTRUCTIONS.txt` for how to update to new versions without losing your work.

## Documentation

- `Docs/GAME356_Kit_Setup_Guide.md` — Step-by-step project setup
- `Docs/GAME356_Assignment3_Brief.md` — Assignment 3 brief and rubric

---

## Third-Party Assets & Attributions

This kit includes content from Infuse Studio (Medieval Dungeon), MoCap Online (Free Animation Pack), and Epic Games (Unreal Engine templates), plus a walk cycle set whose source is still being confirmed. See `ASSETS.md` for exactly which folders came from where and the license on each.

The Fab packs are free. Add Medieval Dungeon and the MoCap Online Free Animation Pack to your own Fab library at the start of the quarter.

---

## License

Tim Lindsey's original work in this kit (the GAME356Core plugin, the kit Blueprints and levels, and the docs) is under the MIT license in `LICENSE`.

Third-party content is not covered by the MIT license. It keeps its own license. See `ASSETS.md`.
