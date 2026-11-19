# GAME356 Kit — v1.7.0 Release Notes

> Delta from v1.6.2. Written for Tim and for future Claude Code sessions picking up this branch.
> Date: 2026-11-07.

## Summary

Two independent changes in one release:

1. **Engine upgrade: UE 5.6 → UE 5.8.** No code API breakage — the plugin compiled clean against 5.8 with zero deprecation warnings.
2. **New editor module `GAME356CoreEditor`** that registers kit actors (C++ classes + Blueprint assets) into three dedicated categories in the Place Actors panel. The Add Actor dropdown and the viewport right-click context menu read from the same registry, so entries appear in all three UIs.

Version bumped `1.6.2 → 1.7.0`.

---

## Engine upgrade — UE 5.6 → UE 5.8

### Files changed

| File | Change |
|------|--------|
| `GAME356_Kit.uproject` | `EngineAssociation: "5.6"` → `"5.8"` |
| `Plugins/GAME356Core/GAME356Core.uplugin` | `Version: 162` → `170`; `VersionName: "1.6.2"` → `"1.7.0"`; added second module entry (see below) |
| `Plugins/GAME356Core/Source/GAME356Core/Public/GAME356Version.h` | Macros bumped to `1 / 7 / 0` / `"1.7.0"` |
| `CLAUDE.md` (this folder) | "Kit version: 1.7.0. Unreal Engine 5.8." |
| `README.md` | Header, current version, setup step 3 |
| `Docs/GAME356_Kit_Setup_Guide.md` | Title line, prompt-to-select UE version |
| `Docs/INTEGRATION_GUIDE.md` | "opens in UE 5.8 without errors" |

### Not changed (intentional)

- `Docs/BugFix_Context_v1.5.1.md`, `Docs/BugFix_EditorSteps_v1.5.1.md` — retrospective fix notes; their references to UE 5.6 are historical.
- Root project `CLAUDE.md` at `C:\SCAD\Projects\GAME365Kit\CLAUDE.md` — Tim's upstream workspace file, not shipped with the kit.

### Build verification

Clean build against UE 5.8 with:

```
"C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" UnrealEditor Win64 Development -Project="C:/SCAD/Projects/GAME365Kit/162/GAME356kit-1.6.2/GAME356_Kit.uproject"
```

All 23 runtime .cpp files + the new editor module compiled with no warnings. DLLs produced at:

- `Plugins/GAME356Core/Binaries/Win64/UnrealEditor-GAME356Core.dll`
- `Plugins/GAME356Core/Binaries/Win64/UnrealEditor-GAME356CoreEditor.dll`

### Headless smoke test

```
UnrealEditor.exe <uproject> -log -stdout -unattended -nullrhi -ExecCmds="Quit"
```

Exit code 0. Only warning was `LogNavigation: Recreating dtNavMesh instance ... due mismatch in number of bytes` on the `Tileset_Warehouse` example level — benign navmesh re-serialization (tile packing changed between 5.6 and 5.8). If it's annoying, open that level once in the editor and save; it'll rebuild and the warning stops.

### Student impact

Students now need **UE 5.8** installed. This is a hard break — opening the project in 5.6 will prompt to rebuild for 5.6 and will fail without the engine installed. The setup guide and README already reflect 5.8.

---

## New feature — Place Actors panel categories

### Files added

```
Plugins/GAME356Core/Source/GAME356CoreEditor/
    GAME356CoreEditor.Build.cs
    Public/GAME356CoreEditor.h
    Private/GAME356CoreEditor.cpp
```

### Module shape

- **Name:** `GAME356CoreEditor`
- **Type:** `Editor`
- **LoadingPhase:** `PostEngineInit` (ensures `GEditor` and the PlacementMode module are ready)
- **Dependencies:** `Core`, `CoreUObject`, `Engine`, `GAME356Core`, `Slate`, `SlateCore`, `UnrealEd`, `PlacementMode`, `Projects`

Registered in the `.uplugin` as a second module entry alongside the runtime module.

### Categories registered

Three top-level categories in the Place Actors panel, sort orders 100/101/102 (just past the engine built-ins):

| Category handle | Display name | C++ classes | Kit Blueprints |
|---|---|---|---|
| `GAME356_Interactables` | **GAME356: Interactables** | AInteractableDoor, Lever, Button, Light, Trap, Pickup, Readable, TriggerVolume, SequenceGate | DoorBase, doorMetal, doorWooden_left, doorWooden_right, InteractableBase_Prop, BP_DoorFrame, BP_JumpPad, BP_WobbleTarget |
| `GAME356_Combat` | **GAME356: Combat** | APatrolPath, AEncounterTrigger, AEnemyCharacterBase | BP_CombatEnemy, BP_Enemy_Melee, BP_Combat_EnemySpawner, BP_Combat_ActivationVolume, BP_Combat_CheckpointVolume, BP_Combat_DamageableBox, BP_Combat_Dummy, BP_Combat_LavaFloor |
| `GAME356_DialogueInventory` | **GAME356: Dialogue & Inventory** | AInteractableDialogue, AInteractableInventoryItem | *(none yet)* |

### Design notes

- `AInteractableBase` is `UCLASS(Abstract)` and intentionally **not** registered.
- `APlayerCharacterBase` intentionally not registered — the GameMode spawns it at PlayerStart; students shouldn't drag it into levels.
- `UActorFactoryBlueprint` used for BP assets, `GEditor->FindActorFactoryForActorClass()` for C++ classes (nullptr fallback is fine for drag-drop).
- MedievalDungeon decorative BPs from Infuse Studio (candles, chandeliers, torches, cell doors) are **intentionally excluded** — they're third-party content, not GAME356 systems.
- Blueprint paths that fail to resolve log a `UE_LOG(LogTemp, Warning, ...)` and are skipped — the module doesn't crash on a renamed/moved BP.

### Known limitations

1. **No nested sub-section UI.** UE's placement system doesn't render nested categories. Sub-sections are faked with the "GAME356:" display-name prefix and adjacent sort orders. Students see three sibling tabs, not one collapsible parent.
2. **Hardcoded BP list.** Each new kit Blueprint requires a line in `GAME356CoreEditor.cpp`. A future refactor could scan `/Game/_Kit/` via the asset registry and auto-include anything deriving from `AInteractableBase` or `AEnemyCharacterBase`.
3. **One-direction maintenance.** Renaming or moving a kit BP will silently drop it from the panel (with a log warning on editor boot). Verify after any kit asset reorganization.

### Smoke-test evidence

Log line confirming the editor module loaded on boot (from `Saved/Logs/GAME356_Kit.log`):

```
LogModuleManager: InternalLoadLibrary: 'GAME356CoreEditor' (.../UnrealEditor-GAME356CoreEditor.dll)
```

No `GAME356CoreEditor: Blueprint not found at ...` warnings — all 16 Blueprint paths resolved on first load.

---

## Where we left off

**Done:**
- 5.8 upgrade (code, docs, build, smoke test)
- Version bump to 1.7.0
- New `GAME356CoreEditor` module with three placement categories
- Build clean, smoke test green

**Not done (open questions for Tim):**
- **Visual verification in the editor.** Open UE 5.8, check Window → Place Actors, confirm the three categories appear with the expected entries, drag one into the level to confirm placement works end-to-end. Nothing in the automated smoke test actually exercises the drag-drop path.
- **Should MedievalDungeon decorative BPs get their own fourth category** (e.g. "GAME356: Dungeon Props")? Currently they're only findable via the content browser.
- **Should the BP list become asset-registry-driven** so new kit BPs auto-appear? Low priority but worth considering before 2.0.
- **Dialogue & Inventory kit Blueprints.** The dialogue/inventory category has only C++ classes right now — if we ship example BPs for these systems, they should be added to the registration list in `GAME356CoreEditor.cpp`.
- **Tag git / release.** No tag or GitHub release created yet.

**Uncommitted file predating this session:**
- `Content/_Kit/Blueprints/Interactables/InteractableBase_test.uasset` — shows as modified in `git status`. Unrelated to this release; left alone.

---

## Pickup instructions for a fresh Claude Code session

1. `git status` to see what's staged vs working-tree.
2. Read this file first, then `CLAUDE.md`.
3. If asked to add a new kit Blueprint to the Place Actors panel: edit `Plugins/GAME356Core/Source/GAME356CoreEditor/Private/GAME356CoreEditor.cpp`, add a `RegisterBlueprintItem(...)` line in the right category, rebuild with the `Build.bat UnrealEditor ...` command above.
4. If asked to bump the version again: update `GAME356Version.h`, `GAME356Core.uplugin` (both `Version` integer and `VersionName`), and whatever current-version banners exist in `README.md` / `CLAUDE.md`. Historical "feature shipped in vX.Y.Z" references don't change.
5. If asked to bump the engine again: update `GAME356_Kit.uproject` `EngineAssociation`, sweep docs for the old version string, rebuild, smoke test.
