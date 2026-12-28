// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "InteractableDoor.generated.h"

/**
 * Door open direction relative to the interacting actor.
 * Determines which way the door swings when opened.
 */
UENUM(BlueprintType)
enum class EDoorOpenDirection : uint8
{
	/** Door always opens away from the player (most common, prevents clipping) */
	AwayFromPlayer UMETA(DisplayName = "Away From Player"),

	/** Door always opens toward the player */
	TowardPlayer UMETA(DisplayName = "Toward Player"),

	/** Door always swings toward its front side (the side its forward/X arrow points to) */
	Forward UMETA(DisplayName = "Forward (Fixed)"),

	/** Door always swings toward its back side */
	Backward UMETA(DisplayName = "Backward (Fixed)"),

	/** Door opens both ways (swinging door) */
	BothWays UMETA(DisplayName = "Both Ways")
};

/**
 * Current state of the door for animation and logic.
 */
UENUM(BlueprintType)
enum class EDoorState : uint8
{
	Closed,
	Opening,
	Open,
	Closing
};

/**
 * Type of lock/restriction on a door.
 * Determines both behavior and the prompt shown to the player.
 */
UENUM(BlueprintType)
enum class EDoorLockType : uint8
{
	/** Door is not locked and can be opened normally */
	None UMETA(DisplayName = "Unlocked"),

	/** Door is locked but can be opened with a key. Prompt: "Locked" */
	Locked UMETA(DisplayName = "Locked (Requires Key)"),

	/** Door is barred/blocked and requires force or alternate method. Prompt: "Barred" */
	Barred UMETA(DisplayName = "Barred (Requires Force)"),

	/** Door is decorative only and cannot be opened. Prompt: "Will not open" */
	Decorative UMETA(DisplayName = "Decorative (Cannot Open)")
};

/**
 * Robust base class for doors in games.
 *
 * Handles the many edge cases that make doors notoriously difficult:
 * - Direction-aware opening (away from player to prevent clipping)
 * - Interrupt handling (changing direction mid-animation)
 * - Lock/unlock mechanics with optional key requirements
 * - Blocked detection (something in the way)
 * - Auto-close with configurable delay
 * - Double doors (synchronized pairs)
 * - Sound and VFX hooks at key moments
 *
 * Students: Override the Blueprint events to add meshes, sounds, and animations.
 * The base class handles all the state logic - you just respond to events.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableDoor : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableDoor();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

public:
	// ============================================
	// DOOR CONFIGURATION
	// ============================================

	/** How should the door determine which direction to open? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Config")
	EDoorOpenDirection OpenDirection = EDoorOpenDirection::AwayFromPlayer;

	/**
	 * Flip the swing if this door opens the wrong way.
	 * You usually don't need this: the door works out which side of the hinge its
	 * meshes are on, so left-hand and right-hand doors both open the way you picked.
	 * Tick it only for unusual custom meshes.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Config")
	bool bInvertSwing = false;

	/** Rotation angle when fully open (degrees). Positive = counter-clockwise from above. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Config", meta = (ClampMin = "0", ClampMax = "180"))
	float OpenAngle = 90.0f;

	/** Time to fully open or close (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Config", meta = (ClampMin = "0.1"))
	float OpenDuration = 0.8f;

	/** Animation curve for open/close. Leave empty for linear. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Config")
	UCurveFloat* AnimationCurve;

	// ============================================
	// BLOCKING DETECTION
	// ============================================

	/** Should the door check for blocking actors before closing? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Blocking")
	bool bCheckForBlocking = true;

	/** Radius of the blocking check sphere (centered on door) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Blocking", meta = (EditCondition = "bCheckForBlocking", ClampMin = "0"))
	float BlockingCheckRadius = 100.0f;

	/** Offset from door origin for blocking check (local space, typically toward swing area) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Blocking", meta = (EditCondition = "bCheckForBlocking"))
	FVector BlockingCheckOffset = FVector(50.0f, 0.0f, 50.0f);

	/** Minimum time between interactions to prevent spam-induced state confusion */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Blocking", meta = (ClampMin = "0"))
	float InteractionCooldown = 0.3f;

	// ============================================
	// AUTO-CLOSE
	// ============================================

	/** Should the door automatically close after being opened? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Auto Close")
	bool bAutoClose = false;

	/** Time before auto-close triggers (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Auto Close", meta = (EditCondition = "bAutoClose", ClampMin = "0"))
	float AutoCloseDelay = 3.0f;

	/** Should auto-close be blocked if a player is nearby? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Auto Close", meta = (EditCondition = "bAutoClose"))
	bool bAutoCloseRequiresClear = true;

	/** Radius to check for blocking actors before auto-close */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Auto Close", meta = (EditCondition = "bAutoClose && bAutoCloseRequiresClear", ClampMin = "0"))
	float AutoCloseClearRadius = 150.0f;

	// ============================================
	// LOCK SYSTEM
	// ============================================

	/** Type of lock/restriction on this door */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock", meta = (ExposeOnSpawn = true))
	EDoorLockType LockType = EDoorLockType::None;

	/** Tag that the key item must have to unlock this door (for Locked type) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock", meta = (EditCondition = "LockType == EDoorLockType::Locked"))
	FName RequiredKeyTag;

	/** Should the door stay unlocked after first unlock? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock", meta = (EditCondition = "LockType == EDoorLockType::Locked"))
	bool bStayUnlocked = true;

	// ============================================
	// LOCK PROMPTS
	// ============================================

	/** Prompt shown when door is locked (default: "Locked") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock")
	FText LockedPrompt = FText::FromString("Locked");

	/** Prompt shown when door is barred (default: "Barred") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock")
	FText BarredPrompt = FText::FromString("Barred");

	/** Prompt shown when door is decorative (default: "Will not open") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock")
	FText DecorativePrompt = FText::FromString("Will not open");

	/** Prompt shown when door can be opened (default: "Open") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock")
	FText OpenPrompt = FText::FromString("Open");

	/** Prompt shown when door can be closed (default: "Close") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock")
	FText ClosePrompt = FText::FromString("Close");

	// ============================================
	// DOUBLE DOOR SUPPORT
	// ============================================

	/** Reference to paired door (for double doors). They will open/close together. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Double Door")
	AInteractableDoor* PairedDoor;

	/**
	 * For double doors: force the rotation direction. 1 = positive yaw, -1 = negative yaw.
	 * Overrides OpenDirection and bInvertSwing. Leave at 0 to use OpenDirection
	 * (which already handles left-hand and right-hand doors).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Double Door", meta = (ClampMin = "-1", ClampMax = "1"))
	int32 FixedOpenDirection = 0;

	// ============================================
	// RUNTIME STATE (Read Only in BP)
	// ============================================

	/** Current state of the door */
	UPROPERTY(BlueprintReadOnly, Category = "Door|State")
	EDoorState DoorState = EDoorState::Closed;

	/** Current rotation progress (0 = closed, 1 = fully open) */
	UPROPERTY(BlueprintReadOnly, Category = "Door|State")
	float CurrentOpenProgress = 0.0f;

	/** Rotation direction of the current swing (1 = positive yaw, -1 = negative yaw). GetCurrentAngle applies it. */
	UPROPERTY(BlueprintReadOnly, Category = "Door|State")
	int32 CurrentOpenDirectionSign = 1;

	/** The actor who last interacted with this door */
	UPROPERTY(BlueprintReadOnly, Category = "Door|State")
	AActor* LastInteractingActor;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Open the door. Direction determined by OpenDirection setting and InteractingActor position. */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void OpenDoor(AActor* InteractingActor = nullptr);

	/** Close the door. */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void CloseDoor();

	/**
	 * Close the door, and if something is standing in the way, keep trying until it can.
	 * Used when a linked lever, gate, dialogue choice or encounter closes the door. Opening the door cancels it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void CloseWhenClear();

	/** Toggle between open and closed. */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void ToggleDoor(AActor* InteractingActor = nullptr);

	/** Set the door's lock type */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void SetLockType(EDoorLockType NewLockType);

	/** Unlock the door (sets LockType to None) */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void UnlockDoor();

	/** Lock the door (sets LockType to Locked) */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void LockDoor();

	/** Bar the door (sets LockType to Barred) */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void BarDoor();

	/** Try to unlock with a key. Returns true if successful. */
	UFUNCTION(BlueprintCallable, Category = "Door")
	bool TryUnlockWithKey(AActor* KeyHolder);

	/** Check if door can currently be operated (not locked/barred/decorative) */
	UFUNCTION(BlueprintPure, Category = "Door")
	bool CanOperate() const { return LockType == EDoorLockType::None; }

	/** Get the current lock type */
	UFUNCTION(BlueprintPure, Category = "Door")
	EDoorLockType GetLockType() const { return LockType; }

	/** Check if the door is fully open */
	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsFullyOpen() const { return DoorState == EDoorState::Open; }

	/** Check if the door is fully closed */
	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsFullyClosed() const { return DoorState == EDoorState::Closed; }

	/** Check if the door is currently animating */
	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsAnimating() const { return DoorState == EDoorState::Opening || DoorState == EDoorState::Closing; }

	/** Get the current door angle in degrees */
	UFUNCTION(BlueprintPure, Category = "Door")
	float GetCurrentAngle() const;

	/** Which side the door swings to: 1 = its front (forward/X) side, -1 = its back side. */
	UFUNCTION(BlueprintPure, Category = "Door")
	int32 GetSwingSideSign() const { return -PanelSideSign * CurrentOpenDirectionSign; }

	// ============================================
	// BLUEPRINT EVENTS
	// ============================================

	/** Called when door starts opening. Use to play sound/animation. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorStartOpen();

	/** Called when door finishes opening. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorFullyOpen();

	/** Called when door starts closing. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorStartClose();

	/** Called when door finishes closing. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorFullyClosed();

	/** Called every tick while animating. Use to update mesh rotation. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorAngleChanged(float NewAngle, float Progress);

	/** Called when player tries to open a locked door. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorLocked(AActor* InteractingActor);

	/** Called when player tries to open a barred door. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorBarred(AActor* InteractingActor);

	/** Called when player tries to open a decorative door. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorDecorative(AActor* InteractingActor);

	/** Called when door is unlocked (by key or manually). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorUnlocked(AActor* InteractingActor);

	/** Called when door lock type changes. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnLockTypeChanged(EDoorLockType NewLockType);

	/** Called when door direction changes mid-animation (interrupt). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorInterrupted(bool bNowOpening);

	/** Called when door cannot close because something is in the way. Use for feedback sounds/UI. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door|Events")
	void OnDoorBlocked(AActor* BlockingActor);

	/** Called to check if actor has the required key. Override to implement inventory check. */
	UFUNCTION(BlueprintNativeEvent, Category = "Door|Events")
	bool DoesActorHaveKey(AActor* Actor) const;
	virtual bool DoesActorHaveKey_Implementation(AActor* Actor) const;

protected:
	// Interaction overrides
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;

	/**
	 * Something linked (lever, sequence gate, dialogue choice) turned this door on or off: open or close to match.
	 * Lives here, not in the OnStateChanged Blueprint event, so a Blueprint door that overrides
	 * OnStateChanged still follows its links.
	 */
	virtual void NativeOnStateChanged(bool bNewActive) override;

	/** Determine which direction the door should open based on actor position */
	int32 CalculateOpenDirection(AActor* InteractingActor) const;

	/**
	 * Which side of the hinge the door's meshes extend to, measured while closed:
	 * 1 = local +Y, -1 = local -Y. Defaults to -1 when there's no geometry.
	 */
	int32 CalculatePanelSideSign() const;

	/** Cached result of CalculatePanelSideSign, refreshed every time the door opens from fully closed */
	int32 PanelSideSign = -1;

	/** Update the door animation */
	void UpdateDoorAnimation(float DeltaTime);

	/**
	 * Report a finished open (true) or close (false) to the rest of the kit through SetActive:
	 * OnStateChanged, OnActiveStateChanged (sequence gates) and this door's LinkedInteractables.
	 */
	void ReportDoorState(bool bNowOpen);

	/** Check if area is clear for auto-close */
	bool IsAreaClearForClose() const;

	/** Check if something is blocking the door's swing path. Returns blocking actor or nullptr. */
	AActor* GetBlockingActor() const;

	/** Check both this door and paired door for blocking actors */
	AActor* GetBlockingActorIncludingPaired() const;

	/** Update the interaction prompt based on lock type and door state */
	void UpdateDoorPrompt();

private:
	// Animation state
	float AnimationTimer = 0.0f;
	float AnimationStartProgress = 0.0f;
	float AnimationTargetProgress = 0.0f;

	// Auto-close timer
	FTimerHandle AutoCloseTimerHandle;

	UFUNCTION()
	void OnAutoCloseTimer();

	// Prevent paired door infinite recursion
	bool bIsProcessingPairedDoor = false;

	// Interaction cooldown tracking
	float LastInteractionTime = -1.0f;

	// True while ReportDoorState is announcing a finished open/close, so NativeOnStateChanged doesn't act on it
	bool bIsReportingState = false;

	// CloseWhenClear: a close is wanted but was blocked, retry on a timer
	bool bWantsClose = false;
	FTimerHandle CloseRetryTimerHandle;
	void RetryClose();
	void CancelCloseRetry();
};
