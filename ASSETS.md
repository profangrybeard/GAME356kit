# What's in this kit, and who owns it

Anyone who has Unreal Engine may use this kit: students, professors and people learning on their own. Installing Unreal Engine means accepting Epic's license, and the Epic content below depends on that.

It contains two kinds of content: Tim Lindsey's original work, and Unreal Engine content from Epic Games. From version 2.0.0 there are no Fab packs in it.

The MIT license in `LICENSE` covers only the original work. Epic's content keeps its own license, and you cannot relicense it.

## Original work (MIT, Tim Lindsey)

- `Plugins/GAME356Core/` (C++ plugin source and binaries)
- `Content/_Kit/Blueprints/` (doors, interactables and their materials)
- `Content/_Kit/Levels/` (`Lvl_Examples`, `Lvl_ExampleQuest` and their glass material)
- `Content/_Kit/UI/`
- `Content/_Core/Blueprints/GameMode/BP_GAME356_GameMode.uasset`
- `Docs/`, `Tools/`, `README.md`, `CLAUDE.md`, `AGENTS.md`, `UPDATE_INSTRUCTIONS.txt`

These Blueprints and levels use Unreal's basic shapes and Epic's prototype meshes and materials. The Blueprint logic is MIT. The Epic meshes and materials it points to are not.

## Epic Games content (Unreal Engine EULA)

| Where | From |
|---|---|
| `Content/_Kit/Characters/` | Manny and Quinn mannequins and their animations, from the Unreal Engine templates |
| `Content/_Kit/Characters/Mannequins/Anims/Unarmed/Crouch/` | Manny crouch animations from the MoverExamples plugin that comes with Unreal Engine 5.8. `BS_Crouch` was built for the kit from them |
| `Content/_Kit/Variant_Combat/` | Third Person template, combat variant, with additions for the kit |
| `Content/_Kit/LevelPrototyping/` | Prototype meshes, materials, door frame, jump pad and target from the Unreal Engine templates |
| `Content/_Core/ThirdPerson/`, `Content/_Core/Input/` | Third Person template, with additions for the kit |
| `Content/__ExternalActors__/`, `Content/__ExternalObjects__/` | The actors placed in `Lvl_ThirdPerson` and `Lvl_Combat` |

**License:** [Unreal Engine EULA](https://www.unrealengine.com/eula). You can use this content in Unreal Engine projects, including your coursework. Don't use it outside Unreal Engine.

**If you share the kit:** give it to people who have Unreal Engine, for use in Unreal Engine. Epic's license treats two kinds of content differently. Content from the engine's Templates folder can be passed on to anyone. Other engine content can go only to people who have accepted the license themselves. The crouch animations are the only files here of the second kind. This is a summary, not legal advice: the license itself is what counts.

## Removed in 2.0.0

These came with version 1.7.0 and earlier:

| Pack | By | What to do |
|---|---|---|
| [Medieval Dungeon](https://www.fab.com/listings/c13bd0dc-ac4d-4595-b284-f81386b2e6ef) | Infuse Studio | Add it to your own Fab library if you want to use it. Fab Standard License |
| [Free Animation Pack](https://www.fab.com/listings/64c53af0-dcb7-4483-9d65-5cbc84bd9a93) | MoCap Online | Same |
| Walk cycle animation set | Unknown | Don't use it in anything you share or ship. Nobody has confirmed its source or license |

If you kept a copy of a Fab pack from an older kit, you may use it only if that pack is in your own Fab library.

## Content you add yourself

Anything you bring into your project keeps its own license. Check it before you share or ship your work, and keep a list of what you used and where it came from.
