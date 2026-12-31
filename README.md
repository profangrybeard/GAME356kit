# GAME356 Kit

An Unreal Engine 5.8 project and C++ plugin for building levels in SCAD GAME 356. You work in Blueprints and the Details panel. There's no C++ to write or compile.

**Current version:** 1.8.0. See what's new in [the release notes](Docs/Release_Notes_v1.8.0.md).

## Start here

1. On GitHub, choose **Code**, then **Download ZIP**.
2. Extract it somewhere with a short path, such as `C:\GAME356\`.
3. Open `GAME356_Kit.uproject` in Unreal Engine 5.8.
4. Open `Content/_Kit/Levels/Lvl_Examples` and press Play. It has 14 rooms, one per feature. The sign in each room lists the settings behind it.
5. Follow [the setup guide](Docs/GAME356_Kit_Setup_Guide.md) to make your own folder and first level.

## What's included

Drag items in from the three **GAME356** categories in the Place Actors panel, then set them up in the Details panel.

| Feature | What you get |
|---|---|
| Doors | Metal and wooden doors that can be locked, barred, one-way or decorative |
| Levers, buttons, torches | Link them to a door or to each other, with no Blueprint needed |
| Spike trap | Hurts the player and enemies. Can be disarmed |
| Keys and items | Keys open locked doors. Items stack in an inventory and can be put back into the world |
| Notes and dialogue | Text on screen, with choices that can open doors or remember what the player said |
| Trigger volumes and gates | Walk-in triggers, and puzzles that need several things on, or in order |
| Enemies | Patrol, chase and attack. Encounters seal the doors until every enemy is gone |
| Player character | Third person, with walk, jump, crouch, attacks and health |

## Dungeon tiles aren't included

Up to 1.7.0 the kit included the Medieval Dungeon tile set. From 1.8.0 you add it to the project yourself, from your own Fab library. It's optional: everything in the kit works without it. See [the setup guide](Docs/GAME356_Kit_Setup_Guide.md#9-adding-art-from-fab).

**If your level already uses the tiles,** read `UPDATE_INSTRUCTIONS.txt` before you update.

## Folders

```
Content/
  _Core/          Game mode, input, player. DO NOT MODIFY
  _Kit/           Kit Blueprints and examples. DO NOT MODIFY
  _StudentWork/   YOUR WORK GOES HERE, in a folder named Lastname_F
Plugins/
  GAME356Core/    The C++ plugin. DO NOT MODIFY
Docs/             Guides and assignment briefs
Tools/            For kit maintainers
```

Kit updates replace everything except `_StudentWork`.

## Guides

- [Setup guide](Docs/GAME356_Kit_Setup_Guide.md): first level, interactables, combat, inventory
- [Combat and dialogue guide](Docs/INTEGRATION_GUIDE.md): enemies, patrols, encounters and conversations in more detail
- [CLAUDE.md](CLAUDE.md): how every system works, for you and for AI assistants
- [Update instructions](UPDATE_INSTRUCTIONS.txt): move to a new version without losing your work
- [Assignment 3 brief](Docs/GAME356_Assignment3_Brief.md)

## License

Tim Lindsey's original work is under the MIT license in [LICENSE](LICENSE). The Unreal Engine template content belongs to Epic Games and keeps its own license. [ASSETS.md](ASSETS.md) says which is which.
