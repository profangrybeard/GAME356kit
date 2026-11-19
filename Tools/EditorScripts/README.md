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
| `import_epic_crouch.py` | One-time 1.8.0 fix, safe to re-run. Run with `-EnablePlugins=PythonScriptPlugin,MoverExamples`. Imports Epic's Manny crouch anims from the MoverExamples engine plugin onto the kit skeleton, builds `BS_Crouch_Strafe`, and rebinds the crouch states in `ABP_Manny_Combat`. |
| `fix_licensed_refs.py` | One-time 1.8.0 fix, safe to re-run. Swaps the Medieval Dungeon meshes in the kit door, prop and torch Blueprints for Epic prototype meshes. |

Before every release, also re-run the third-party source sweep: search the `.uasset` files for import paths that aren't Epic's (see `Docs/Kit_Audit_v1.7.0.md`, section E).
