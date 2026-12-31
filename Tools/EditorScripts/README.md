# Maintainer editor scripts

For kit maintainers only. Students never need these.

Run headless, with the editor closed:

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" <path>\GAME356_Kit.uproject -run=pythonscript -script=<path>\Tools\EditorScripts\<script>.py -EnablePlugins=PythonScriptPlugin -unattended -nullrhi -nosplash -stdout
```

| Script | What it does |
|---|---|
| `load_all_assets.py` | Loads every `/Game` package. Check the log for missing packages and compile errors before a release. |
| `dump_kit_bps.py` | Read-only. Writes the component trees and mesh bounds of the kit Blueprints to JSON (set the `G356_OUT` env var to choose the path). |
| `build_interactable_bps.py` | Builds the ready-made interactables (`BP_Lever`, `BP_Button`, `BP_Torch`, `BP_SpikeTrap`, `BP_FireTrap`, `BP_Key`, `BP_Gem`, `BP_Note`, `BP_TalkingNPC`) and their materials. Safe to re-run: it rebuilds them in place, replacing any hand edits to their components. |
| `build_examples_level.py` | Builds `/Game/_Kit/Levels/Lvl_Examples`. **Replaces the whole level, so hand edits to it are lost: change the script instead.** It needs a running editor for the NavMesh; see below. |
| `build_example_quest.py` | Builds `/Game/_Kit/Levels/Lvl_ExampleQuest`. Works like `build_examples_level.py`, and uses its helpers. **Replaces the whole level.** |
| `import_epic_crouch.py` | One-time 2.0.0 fix, safe to re-run. Run with `-EnablePlugins=PythonScriptPlugin,MoverExamples`. Imports Epic's Manny crouch anims from the MoverExamples engine plugin onto the kit skeleton, builds `BS_Crouch`, and rebinds the crouch state in `ABP_Manny_Combat`. |
| `fix_licensed_refs.py` | One-time 2.0.0 fix, safe to re-run. Swaps the Medieval Dungeon meshes in the kit door and prop Blueprints for Epic prototype meshes. |

To build the examples level (about half a minute; look for `nav=True saved=True`; for the quest, change the script's name):

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" <path>\GAME356_Kit.uproject -ExecCmds="py <path>/Tools/EditorScripts/build_examples_level.py" -EnablePlugins=PythonScriptPlugin -RenderOffscreen -unattended -nosplash -stdout
```

If you change a room, update its steps in `ExamplesLevelTests.cpp` too.

**If a script edits blend space samples, it must call `unreal.GAME356EditorTools.rebuild_blend_space(bs)` before saving.** Otherwise the blend space has no blend data and the character T-poses. The `GAME356.Content.BlendSpacesHaveBlendData` test catches this.

**If a script reimports animations via FBX, copy Enable Root Motion, Root Motion Root Lock and Force Root Lock from the source.** FBX drops them. Without Force Root Lock, locomotion anims walk the mesh out of the capsule, because the kit ABP uses Root Motion from Montages Only. The `GAME356.Content.BlendSpaceAnimsKeepRootInCapsule` test catches this.

Before every release, also re-run the third-party source sweep: search the `.uasset` files for import paths that aren't Epic's (see `Docs/Kit_Audit_v1.7.0.md`, section E).

## Automated tests

The C++ automation tests live in `Plugins/GAME356Core/Source/GAME356CoreEditor/Private/Tests/`. Run them after every plugin rebuild:

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" <path>\GAME356_Kit.uproject -ExecCmds="Automation RunTests GAME356; Quit" -unattended -nullrhi -nosplash -stdout -TestExit="Automation Test Queue Empty"
```

Look for `Test Completed. Result={Success}` on each `GAME356.*` test, and check that there are as many as the log's `Found N automation tests` line says. A crash ends the run early without reporting a failure.

`GAME356.TextPanel.WorksInPlayWithRealKeys` and the five `GAME356.Examples.*` tests play a level, so they need the screen drawn. The command above skips them with a warning. Run them separately: same command, with `RunTests GAME356.Examples+GAME356.TextPanel.WorksInPlay` and `-RenderOffscreen` in place of `-nullrhi`.

## Rebuilding the plugin

Close the editor first: it locks the plugin's DLLs.

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" UnrealEditor Win64 Development -Project="<path>\GAME356_Kit.uproject" -WaitMutex
```

Commit the rebuilt `Plugins/GAME356Core/Binaries/Win64/*.dll` and `UnrealEditor.modules` along with the source. Students never compile.
