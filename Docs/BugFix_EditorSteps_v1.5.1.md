# Editor Steps — v1.5.1 Bug Fixes

> Open the project in UE 5.6 and follow these steps in order.
> The C++ plugin has already been rebuilt. These are the Blueprint/ABP fixes.

---

## Step 1 — Fix Crouch (IMC_Default Trigger)

This fixes the crouch "fighting the capsule" bug. The input fires every frame instead of once per press.

1. Open `Content/_Core/Input/IMC_Default`
2. Find the **IA_Crouch** mapping row
3. Click the **Triggers** column for that row (or expand the mapping)
4. If there is no trigger, or it says `Down`:
   - Remove the existing trigger (if any)
   - Click **+** to add a trigger
   - Select **Pressed**
5. Save `IMC_Default`

**Why:** Without an explicit `Pressed` trigger, Enhanced Input fires `Triggered` every frame while the key is held. `ToggleCrouch()` toggles crouch on/off each frame — that's the "fighting" feeling.

**Also check IA_Jump:** Verify `IA_Jump` also has a `Pressed` trigger. If it uses `Down`, jump would fire every frame too (less noticeable but wasteful).

---

## Step 2 — Check BP_CombatCharacter for Leftover Logic

Make sure there's no duplicate crouch/jump logic from the original template.

1. Open `Content/_Kit/Variant_Combat/Blueprints/BP_CombatCharacter`
2. Open the **Event Graph**
3. Scroll through the entire graph
4. Look for any nodes that call:
   - `Crouch` / `UnCrouch` directly (NOT our `ToggleCrouch` / `StartCrouch` / `StopCrouch`)
   - `Jump` / `StopJumping` directly (NOT our `DoJump`)
   - Any direct references to `Character Movement -> bWantsToCrouch`
5. If you find any of these, **delete them**. Our C++ functions handle everything.
6. Save `BP_CombatCharacter`

---

## Step 3 — Fix Stagger Animation (Hit React)

This fixes the permanent stagger after being hit by an enemy.

### 3a. Check BP_CombatCharacter's OnPlayerDamaged event

1. In `BP_CombatCharacter`'s Event Graph, find the **OnPlayerDamaged** event node
2. Look at what it does — it likely calls **Play Anim Montage** with a HitReact montage
3. Check: does it set a variable (like `bIsHit` or `bIsStaggered`) to `true`?
   - If yes: make sure that variable gets reset to `false`. Add a **Delay** node (0.3-0.5s) followed by **Set bIsHit = false**, or use the montage's **On Completed** / **On Blend Out** delegate
4. If it plays a montage directly, check the montage asset (step 3b)

### 3b. Check the HitReact montage asset

1. The montage is likely one of the assets in `Content/_Kit/Characters/Mannequins/Anims/Rifle/HitReact/`
2. Open whichever montage is being used (e.g., `MM_HitReact_Front_Med_01`)
3. In the montage editor, check:
   - **Blend Out** section (bottom of Details panel): **Blend Time** should be > 0. Set to **0.25** if it's 0
   - **Loop** should be **unchecked**
4. Save the montage

### 3c. Check ABP_Manny_Combat

1. Open `Content/_Kit/Variant_Combat/Anims/ABP_Manny_Combat`
2. Open the **AnimGraph**
3. Look for a **DefaultSlot** or **Slot** node — this is where montages play
4. If there's a state machine with a **HitReact** state:
   - Check the **transition OUT** of HitReact — what condition does it check?
   - If it checks a bool variable, make sure that variable gets reset (see step 3a)
   - If the transition checks `Time Remaining`, make sure the ratio/threshold is correct
5. If the Slot node has **Always Update** enabled but the montage blend-out isn't working, try checking the **Blend Option** settings on the slot
6. Save `ABP_Manny_Combat`

---

## Step 4 — Test

1. Open any level with enemies (e.g., `Tileset_Warehouse` or a combat test level)
2. PIE and test:
   - **Crouch:** Press crouch key once — character should smoothly crouch and stay crouched. Press again — should stand up. No jittering.
   - **Jump:** Press jump — character should jump. Press jump while crouched — should uncrouch and jump in one motion.
   - **Stagger:** Let an enemy hit you — hit react should play briefly and then the character should return to normal locomotion. Getting hit multiple times should not accumulate stagger.
3. If all three work, you're done.

---

## Step 5 — After Testing

Once everything works, come back to Claude Code to:
- Bump version to 1.5.1
- Commit all changes (C++ source, DLL, Blueprint assets, IMC_Default)
