// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/HealthComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/KeyInventoryComponent.h"
#include "PlayerCharacterBase.generated.h"

/**
 * Base class for the player character.
 *
 * Provides crouch, jump, animation state variables, and auto-created
 * components (KeyInventoryComponent, HealthComponent, InventoryComponent).
 *
 * Animation: Exposes Speed, bIsCrouching, bIsFalling, bIsJumping
 * for Animation Blueprints. Use "Get Owning Actor -> Cast to
 * PlayerCharacterBase -> Get Speed/bIsCrouching" in your ABP.
 *
 * Input: This class does NOT bind input. Wire your Input Actions
 * to StartCrouch/StopCrouch/ToggleCrouch/DoJump in your Blueprint's
 * Event Graph.
 *
 * Students: Your BP_CombatCharacter is already parented to this
 * class. Configure movement speeds and crouch/jump settings in the
 * Details panel. Override BlueprintImplementableEvents for custom
 * behavior.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API APlayerCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	APlayerCharacterBase();

	// ============================================
	// MOVEMENT PROPERTIES
	// ============================================

	/** Normal walking speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Movement", meta = (ClampMin = "0"))
	float WalkSpeed = 500.0f;

	/** Walking speed while crouching */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Movement", meta = (ClampMin = "0"))
	float CrouchSpeed = 250.0f;

	// ============================================
	// CROUCH PROPERTIES
	// ============================================

	/** Can this character crouch? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Crouch")
	bool bCanPlayerCrouch = true;

	/** Capsule half-height when crouching (standing default is ~88) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Crouch", meta = (ClampMin = "20", ClampMax = "88"))
	float CrouchedHalfHeight = 44.0f;

	/** If true, press once to toggle crouch on/off. If false, hold to crouch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Crouch")
	bool bToggleCrouch = true;

	// ============================================
	// JUMP PROPERTIES
	// ============================================

	/** Can this character jump? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Jump")
	bool bCanPlayerJump = true;

	/** Vertical velocity applied when jumping */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Jump", meta = (ClampMin = "0"))
	float JumpStrength = 500.0f;

	// ============================================
	// COMPONENTS
	// ============================================

	/** Key/flag inventory (auto-created). Works with locked doors and dialogue flags. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Components")
	UKeyInventoryComponent* KeyInventoryComp;

	/** Health component (auto-created). Configure MaxHealth in Details panel. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Components")
	UHealthComponent* HealthComp;

	/** Item inventory (auto-created). Stores physical items with quantities and spawn-back. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Components")
	UInventoryComponent* InventoryComp;

	// ============================================
	// ANIMATION STATE (Read from Animation Blueprint)
	// ============================================

	/**
	 * Current movement speed (updated every tick).
	 * Use this in your Animation Blueprint to drive a blend space.
	 * 0 = idle, ~250 = crouching, ~500 = walking.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Player|Animation")
	float Speed = 0.0f;

	/** Is the character currently crouching? */
	UPROPERTY(BlueprintReadOnly, Category = "Player|Animation")
	bool bIsCrouching = false;

	/** Is the character currently in the air (falling or jumping)? */
	UPROPERTY(BlueprintReadOnly, Category = "Player|Animation")
	bool bIsFalling = false;

	/** Is the character ascending from a jump? False when falling down. */
	UPROPERTY(BlueprintReadOnly, Category = "Player|Animation")
	bool bIsJumping = false;

	// ============================================
	// FUNCTIONS (Call from Blueprint Input Events)
	// ============================================

	/** Begin crouching. Call from IA_Crouch Started (hold mode). */
	UFUNCTION(BlueprintCallable, Category = "Player|Crouch")
	void StartCrouch();

	/** Stop crouching. Call from IA_Crouch Completed (hold mode). */
	UFUNCTION(BlueprintCallable, Category = "Player|Crouch")
	void StopCrouch();

	/** Toggle crouch on/off. Call from IA_Crouch Started (toggle mode). */
	UFUNCTION(BlueprintCallable, Category = "Player|Crouch")
	void ToggleCrouch();

	/** Perform a jump. If crouching, uncrouches first. Call from IA_Jump Started. */
	UFUNCTION(BlueprintCallable, Category = "Player|Jump")
	void DoJump();

	/** Get the key inventory component */
	UFUNCTION(BlueprintPure, Category = "Player|Components")
	UKeyInventoryComponent* GetKeyInventory() const { return KeyInventoryComp; }

	/** Get the health component */
	UFUNCTION(BlueprintPure, Category = "Player|Components")
	UHealthComponent* GetHealthComponent() const { return HealthComp; }

	/** Get the item inventory component */
	UFUNCTION(BlueprintPure, Category = "Player|Components")
	UInventoryComponent* GetInventory() const { return InventoryComp; }

	// ============================================
	// EVENTS (Override in Blueprint)
	// ============================================

	/** Called when the character starts crouching */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Events")
	void OnCrouchStarted();

	/** Called when the character stops crouching */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Events")
	void OnCrouchEnded();

	/** Called when a jump begins */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Events")
	void OnJumpStarted();

	/** Called when the character lands after being airborne */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Events")
	void OnPlayerLanded(const FHitResult& Hit);

	/** Called when the player takes damage (routes through HealthComponent) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Events")
	void OnPlayerDamaged(float Amount, AActor* DamageCauser);

	/** Called when the player dies */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Events")
	void OnPlayerDeath(AActor* Killer);

	// ============================================
	// DAMAGE RECEPTION
	// ============================================

	/** Routes engine damage (from ApplyDamage) to HealthComponent */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	/** Allow jumping while crouched — DoJump handles uncrouch before jumping */
	virtual bool CanJumpInternal_Implementation() const override;

private:
	UFUNCTION()
	void OnHealthCompDeath(AActor* DeadActor, AActor* Killer);
};
