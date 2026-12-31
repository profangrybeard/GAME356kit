# GAME356 Kit: Maintainer Notes

> Background for Tim Lindsey (profangrybeard) and for AI sessions working on the kit itself: the course, the teaching ideas behind the kit, and how to maintain it.
> For how the kit's systems work, read `CLAUDE.md` in the repo root. It's the one to keep current, and the one students' assistants read.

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

An Unreal Engine 5.8 teaching kit for SCAD GAME 356 students. They build their levels in a protected folder (`_StudentWork/`) and receive kit updates without losing their work.

**Current version:** 2.0.0

The kit contains only Tim's work and Epic's Unreal Engine content. The Fab packs were removed in 2.0.0, and students add those themselves. Kit Blueprints must never depend on a Fab pack.

## Where Things Are Described

| For | Read |
|---|---|
| How every system works, and its settings | `CLAUDE.md` |
| Every property and function | The headers in `Plugins/GAME356Core/Source/GAME356Core/Public/` |
| What changed in 2.0.0 | `Docs/Release_Notes_v2.0.0.md` |
| Known issues, and why things were fixed the way they were | `Docs/Kit_Audit_v1.7.0.md` |
| Building, testing, and the editor scripts | `Tools/EditorScripts/README.md` |
| What's in the kit and who owns it | `ASSETS.md` |
| How students update | `UPDATE_INSTRUCTIONS.txt` |

Students don't use Git. They download a ZIP from GitHub, so no file may be stored with Git LFS: the ZIP would contain only a pointer to it.

---

## Course Structure and Assignment Arc

> **This section describes the Winter 2026 course.** The Winter 2027 course has a new structure: see `Docs/GAME356_Assignment_Briefs.md`. That file is built from the course schedule, with session numbers in place of dates. If the briefs change on Blackboard, update it too.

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

## Releasing a Version

1. Run every automated test, including the ones that play a level (`Tools/EditorScripts/README.md`).
2. Go through the Play-mode checklist in `Docs/`.
3. Repeat the third-party source sweep (`Docs/Kit_Audit_v1.7.0.md`, section E). A folder's name isn't proof of where its contents came from.
4. Bump the version in all of these, then rebuild the plugin:
   - `Plugins/GAME356Core/Source/GAME356Core/Public/GAME356Version.h`
   - `Plugins/GAME356Core/GAME356Core.uplugin` (`Version` and `VersionName`)
   - `README.md`, `CLAUDE.md`, `Docs/INTEGRATION_GUIDE.md` and this file
5. Write the release notes in `Docs/`.
6. Tag the release on GitHub.

### Left to Do for 2.0.0

- [ ] Play-mode checklist: `Docs/PlayMode_Checklist_v2.0.0.md`
- [x] Traps hit again on every reset (B18), and a damage-over-time mode
- [ ] Check enemy and trap damage. The player now takes half as much as before (B23)
- [ ] Tim to approve the AI policy in `CLAUDE.md`, drafted from his Epistemic Stewardship template
- [x] Remove the `_test` Blueprints in `_Kit/Blueprints/`. `DoorBase_test` stays: it's a redirector that sends old levels to `DoorBase`
- [x] Bump the plugin's version number and rebuild
- [x] Put this repo in the old GAME356kit repo's place. The 1.x repo, which still has the Fab packs, is now `GAME356kit-v1-archive`
- [x] Quest actor, on-screen tracker and test commands
- [ ] Tag v2.0.0 once the playtest is done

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
- .gitattributes marks binary files (uasset, umap and so on) as binary. No LFS, so ZIP downloads work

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

**Claude Code (this repo):** File creation, C++ development, git operations, repo maintenance. Reads `CLAUDE.md` for how the kit works, and this file for background.

When documents are finalized in the chat, Tim copies them into the repo's `Docs/` folder and uses Claude Code to commit and manage them.

When C++ work is needed (combat system, plugin extensions), Claude Code works directly in the repo with full context from this file.

**This file is the bridge between the two. Keep it current.**
