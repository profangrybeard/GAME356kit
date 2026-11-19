# Bug Fix Context — v1.5.1 Session Notes

> Written 2026-03-05. Pick up from here next session.

---

## Status Summary

Three bugs were identified in v1.5.0 (PlayerCharacterBase). Two were fixed in C++, one requires Blueprint/ABP work in-editor.

**The plugin DLL has been rebuilt** with the C++ fixes. The editor is ready to open and test.

---

## Bug 1 — Crouch "Fighting the Capsule"

**Symptom:** Pressing crouch makes the character jitter or rapidly toggle between crouched and standing, as if fighting the collision capsule.

**Root Cause (most likely):** The `IA_Crouch` Input Action mapping in `IMC_Default` has no explicit trigger set, or uses a `Down` trigger. Enhanced Input's default behavior for `Triggered` with no trigger is to fire **every frame** while the key is held. This calls `ToggleCrouch()` 60+ times per second — toggling crouch on/off each frame.

**C++ side:** The crouch setup in PlayerCharacterBase is correct. `NavAgentProps.bCanCrouch = true`, `SetCrouchedHalfHeight(44.0f)`, all wired properly. No C++ fix needed.

**Blueprint wiring:** The Event Graph wiring is correct — `IA_Crouch Triggered` -> `ToggleCrouch`, `IA_Jump Triggered` -> `DoJump`. No duplicate crouch logic was visible, but the rest of the Event Graph should be checked for leftover Third Person template nodes.

**Fix:** Set IA_Crouch's trigger to `Pressed` in the IMC_Default mapping. See Steps doc.

---

## Bug 2 — Jump Does Nothing

**Symptom:** Pressing jump does nothing, even when wired correctly in Blueprint.

**Root Cause:** Two compounding issues in the original C++ code:

1. `DoJump()` checked `IsCrouching()` and called `UnCrouch(); return;` — the jump never fired. If crouch was bugged (Bug 1), the CMC might think the character is always crouching, so every jump attempt just tried to uncrouch and returned.

2. UE5's `ACharacter::CanJumpInternal_Implementation()` checks `!bIsCrouched`. Since `UnCrouch()` is deferred (CMC processes it next tick), `bIsCrouched` is still `true` in the same frame. So even without the early return, `CanJump()` would fail.

**C++ Fix (DONE — already rebuilt):**
- Removed the `return` after `UnCrouch()` in `DoJump()` — now falls through to `Jump()`
- Added `CanJumpInternal_Implementation()` override that removes the `!bIsCrouched` check
- `Jump()` sets `bPressedJump`; by next tick when `CheckJumpInput` runs, the uncrouch will have processed

**Files changed:**
- `Plugins/GAME356Core/Source/GAME356Core/Public/PlayerCharacterBase.h` — added `CanJumpInternal_Implementation` override in protected section
- `Plugins/GAME356Core/Source/GAME356Core/Private/PlayerCharacterBase.cpp` — rewrote `DoJump()`, added `CanJumpInternal_Implementation()`

---

## Bug 3 — Stagger Animation Sticks Permanently

**Symptom:** After the player gets hit by an enemy melee attack, a hit react / stagger animation plays and never stops. The character "sloshes around" from that point on — the additive stagger pose blends with locomotion permanently.

**Root Cause:** This is entirely in the Blueprint/ABP layer. The C++ `TakeDamage` -> `OnPlayerDamaged` chain is clean — it fires the event and that's it. Something in either BP_CombatCharacter's Event Graph or ABP_Manny_Combat is playing a hit react that never blends out.

Likely causes (check in order):
1. The hit react montage's **Blend Out Time is 0** — the montage ends but the pose never fades
2. The ABP_Manny_Combat state machine has a HitReact state with an exit transition whose condition is never met (e.g., a `bIsHit` bool that's set to true but never reset to false)
3. The montage slot in the ABP uses "Keep Pose" on completion instead of blending back to base

**C++ side:** No changes needed. The damage routing is correct.

**Fix:** Requires editor work in ABP_Manny_Combat and/or BP_CombatCharacter. See Steps doc.

---

## Files Modified This Session (Uncommitted)

These are on top of the existing v1.5.0 uncommitted changes:

- `Plugins/GAME356Core/Source/GAME356Core/Public/PlayerCharacterBase.h` — added `CanJumpInternal_Implementation` override
- `Plugins/GAME356Core/Source/GAME356Core/Private/PlayerCharacterBase.cpp` — fixed `DoJump()`, added `CanJumpInternal_Implementation()`, reverted to `SetCrouchedHalfHeight()` (UE 5.6 deprecated direct property access)
- `Plugins/GAME356Core/Binaries/Win64/UnrealEditor-GAME356Core.dll` — rebuilt

---

## What's Left Before Commit

1. Fix IA_Crouch trigger in IMC_Default (Bug 1 — editor)
2. Fix hit react stagger in ABP_Manny_Combat / BP_CombatCharacter (Bug 3 — editor)
3. Test all three fixes in PIE
4. Bump version to 1.5.1, commit
