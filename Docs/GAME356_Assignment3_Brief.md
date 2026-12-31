# GAME 356 — Assignment 3: Level Construction

> **From Winter 2026.** The course now uses the briefs in [GAME356_Assignment_Briefs.md](GAME356_Assignment_Briefs.md). This one is kept for reference.

**Weight:** 22.5%
**Due:** Friday, February 27, 2026 at 11:59 PM
**Sessions:** 5 (Wednesday Feb 11 through Wednesday Feb 25)

---

## Overview

Build the strongest section of your Assignment 2 paper plan as a playable level in Unreal Engine using the GAME356 Kit. This is where your planning meets the engine — translate your spatial design, environmental storytelling, and encounter ideas into a real, walkable, lightable, playable space.

You are not building your entire dungeon. Pick the section that best demonstrates your design skills and build it well.

---

## Session Schedule

| Session | Date | Focus |
|---------|------|-------|
| 1 | Wed Feb 11 | Kit setup, modular building, blockout |
| 2 | Mon Feb 16 | Painting with light (Pely approach), scope-down desk crit |
| 3 | Wed Feb 18 | Combat kit update, encounter integration |
| 4 | Mon Feb 23 | Environmental storytelling pass, polish |
| 5 | Wed Feb 25 | Presentations and critique |

---

## Milestones

### D1 — Blockout + Scope Note (Session 2)
- Complete architectural blockout of your chosen section
- Written scope note: what you're building, what you cut, why

### D2 — Lighting Pass + Scope Lock (Session 3)
- Lighting pass complete — light is being used as a design tool
- Scope is locked — no more additions, only polish from here

### D3 — Encounters + Interactables (Session 4)
- Combat encounters placed and functional
- Doors, levers, traps, and other interactables configured
- Environmental storytelling objects placed

### D4 — Final Playable Level + Process Note (Session 5)
- Complete, playable level
- Written process note: what worked, what didn't, what you learned

### D5 — Presentation + Crit (Session 5)
- 5-minute walkthrough of your level
- Class critique and feedback

---

## Rubric

| Criterion | Weight | What We're Looking For |
|-----------|--------|----------------------|
| **Spatial Design** | 15% | Kit-friendly modular construction, clear player flow, decision points with sightlines, one-way shortcut back |
| **Painting with Light** | 20% | Light as a design tool — guiding the player, setting mood, revealing and hiding. Not just "making it bright enough to see." This is Istvan Pely's approach. |
| **Environmental Storytelling** | 20% | Every space answers "what happened here?" through placed objects. A skeleton reaching for a door. A table set for dinner with chairs knocked over. Design, not decoration. |
| **Encounters** | 15% | Combat encounters that integrate with spatial design. Enemies that use the space. Doors that lock and unlock. Pacing (snack/meal/feast). |
| **Scope Management** | 10% | Did you scope appropriately? Did you cut early and polish what remained? Ambition without completion is not rewarded. |
| **Presentation** | 10% | Clear walkthrough, ability to articulate design decisions, response to critique |
| **Process** | 10% | Process note quality, evidence of iteration, honest reflection on what worked and didn't |

---

## Design Principles to Apply

These are the principles from the course. Your level should demonstrate them:

- **Deny / Reveal / Reward** — Control what the player sees and when
- **One-Way Shortcut Back** — Loop the player back to a familiar space through a one-way path
- **Rule of Threes** — Three points of interest visible at decision points
- **Snack / Meal / Feast** — Pacing model for encounter intensity
- **Sightlines and Framing** — Guide the player's eye to what matters
- **Environmental Storytelling** — Every space tells a story through objects
- **Painting with Light** — Light guides, hides, reveals, and sets mood

---

## Combat Encounter Setup

See `GAME356_Kit_Setup_Guide.md` for detailed instructions on:
- Setting up NavMesh (required for enemy pathfinding)
- Creating enemy Blueprints from EnemyCharacterBase
- Setting up patrol paths
- Using EncounterTrigger to spawn enemies and link to doors

Quick reminder: the encounter flow is **Player enters trigger → enemies spawn → doors lock → kill all enemies → doors unlock**. Link your EncounterTrigger to doors via the LinkedInteractables array.

---

## Submission

Submit through Blackboard by **Friday, February 27 at 11:59 PM**:

1. **Playable level** — Package or provide project files as instructed in class
2. **Process Note** — Written reflection (PDF or text), covering:
   - What section of your paper plan you chose and why
   - What you cut during scope-down and why
   - What worked well in the transition from paper to engine
   - What was harder than expected
   - What you would change if you had more time
3. **Screenshots** — At least 5 screenshots showing key moments in your level

---

## Tips

- **Start with the blockout.** Get the space right before adding details.
- **Light early.** Lighting changes how spaces feel — don't leave it for the end.
- **Scope down aggressively at D2.** A polished room is better than an unfinished dungeon.
- **Test your encounters.** Walk through the combat flow multiple times. Does it feel right?
- **Place objects with intent.** Every object should serve the story or guide the player. If it's just filling space, remove it.
- **Use the one-way shortcut.** It's one of the most satisfying design patterns when done right.
