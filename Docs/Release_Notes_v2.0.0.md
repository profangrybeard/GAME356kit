# GAME356 Kit 2.0.0 Release Notes

Changes since 1.7.0. Unreal Engine 5.8, the same as before.

## The short version

- **Everything in the Place Actors panel now works as soon as you place it.** There are new ready-made levers, buttons, torches, traps, keys, gems, notes and a talking character.
- **New examples level.** `Lvl_Examples` has 14 rooms, one per feature, with signs that list the settings.
- **Quests.** List your stages in one place, pick what finishes each one, and the objective shows on screen.
- **Test commands.** Jump to any quest stage, or turn off damage, while you play.
- **Notes and dialogue show on screen** without building any UI.
- **Links work with doors.** Link a lever, button, gate or dialogue choice to a door and it opens.
- **The Fab art packs are no longer included.** If your level uses the dungeon tiles, read the next section before you update.
- **More than 20 bugs fixed.**

## Before you update

Follow `UPDATE_INSTRUCTIONS.txt`. These changes can affect a level you've already built:

| If your level has | What changes | What to do |
|---|---|---|
| Medieval Dungeon tiles | They're no longer in the kit, so walls and floors go missing | Copy two folders from your old project. The steps are in `UPDATE_INSTRUCTIONS.txt` |
| MoCap Online or walk cycle animations | No longer in the kit | Add the MoCap Online pack from your own Fab library. Replace the walk cycle set: its source and license were never confirmed |
| `lightBase_test` | It was removed, so those lights disappear | Place `BP_Torch` where each one was, set Is Lit, and link it again |
| A Blueprint made from `InteractableBase_test` | That empty Blueprint was removed | Before you update, open yours and use File, Reparent Blueprint to change its parent to InteractableBase |
| Kit doors | They work the same, but have plain prototype panels instead of dungeon doors | Nothing, or duplicate one and swap its mesh |
| Fights or traps | Each hit used to cost the player double. Now it counts once, so the player survives twice as many hits | Play your fights again. Raise the damage if they're too easy |
| Traps | Someone who stands still in a trap is hit again every time it resets, not just once | Play your traps again. Raise Reset Delay to hit less often, or untick Can Reset for a trap that fires once |
| Doors linked to a lever, gate, button or dialogue choice | The door now opens when the link turns on, even if it's locked | To make a locked door still need its key, tick Propagate Interaction to Linked on the lever |
| Doors linked to an encounter | They now close and bar when the fight starts, then go back to their own lock setting | Untick Seal Linked Doors if you don't want that. Tick Open Linked Doors On Clear to open them at the end |
| Your own dialogue or note UI | The built-in panel shows as well | Untick Show Built In Panel |
| A light with your own Blueprint for switching it | The kit now switches the light itself | Remove your version, or untick Toggle Lights Automatically |

## New

- **Quest:** place one, then list its stages with an objective, a journal entry and what finishes each one. Stages can branch (30A and 30B), open doors, start fights and bring in characters. It reports its own setup mistakes. `Lvl_ExampleQuest` is a complete example.
- **Test commands:** during Play, press ~ and type `kit.Quest`, `kit.Stage 30A`, `kit.Next`, `kit.Reset`, `kit.God` or `kit.KillAll`.
- **Ready-made Blueprints:** `BP_Lever`, `BP_Button`, `BP_Torch`, `BP_SpikeTrap`, `BP_FireTrap`, `BP_Key`, `BP_Gem`, `BP_Note` and `BP_TalkingNPC`. The versions with nothing to see are gone from the Place Actors panel. Any already in your level still work.
- **Damage over time:** set a trap's Damage Mode to Continuous and it hurts every Damage Interval. With Linger Time, it keeps burning after the player steps out. `BP_FireTrap` is ready to use.
- **Use your own meshes without Blueprint code:** duplicate a kit Blueprint, swap the mesh, and tag the moving part `Moving`. On lights, tag the flame `LitOnly`.
- **Examples level:** `Content/_Kit/Levels/Lvl_Examples`. It replaces `Tileset_Warehouse`.
- **Text on screen:** notes and dialogue have a built-in panel. Pick choices with the mouse or keys 1 to 9. Getting hurt closes a conversation.
- **Encounters** can seal doors during a fight and open them afterwards.
- **Levers follow their doors:** close a linked door by hand and the lever moves to match.
- **Waypoints and spawn points** are easier to set up. Add Scene Components to the PatrolPath or EncounterTrigger and leave the list empty.
- **Crouch animations** are now Epic's own.

## Fixed

**Interacting**
- One press of E now counts once. Before, a tap could flip a lever or torch several times.
- Trigger volumes, traps and encounters no longer block the player from aiming at things inside or behind them.

**Doors, levers and links**
- Doors tell gates and linked objects when they open or close.
- Left-hand doors swing the right way.
- A locked door linked to a trigger volume or pickup now checks whoever set it off for the key.

**Puzzles and triggers**
- Ordered puzzles recover from a wrong step: the levers drop back so the player can try again.
- Ordered puzzles stay solved after the last button pops back up.
- Gates count inputs that start switched on, and keep counting keys and items after they've been collected.
- A trigger volume with a delay no longer stays on after the player has left.

**Traps and lights**
- A trap hurts whoever is inside when it fires. Step out during the delay and you're safe.
- Standing still in a trap no longer makes you safe: it hits again each time it resets.
- Disarm always disarms, even while the trap is going off.
- Lights really switch on and off, play their sounds, and start in step with the lights they're linked to.
- Lights the player can't use no longer show a prompt.

**Items**
- Collected keys always disappear.
- An item put back into the world keeps its name and tag, and counts as one.

**Enemies**
- Back-and-forth patrols walk the whole path, not just the last two points.
- An encounter clears even if an enemy falls out of the level.
- Moving one patrol path no longer erases the lines of the others.

## Known issues

- `kit.Reset` doesn't bring back collected keys or fights that have been won. Stop and press Play for a fresh level.
- In an ordered puzzle, use levers or buttons, not pickups. A pickup collected out of order can't be collected again.
- Crouching sideways or backward plays the forward crouch walk.
- Overriding On State Changed on a lever or light turns off its built-in movement or switching, unless you also call the parent event.

---

## For maintainers

- The repository was started fresh from 1.7.0 without the Fab packs, so they aren't in its history either.
- The plugin now has automated tests, including some that play the examples level. How to run them: `Tools/EditorScripts/README.md`.
- The reason for each fix, and what's still open: `Docs/Kit_Audit_v1.7.0.md`.
- Release steps: `Docs/WORKSPACE.md`.
