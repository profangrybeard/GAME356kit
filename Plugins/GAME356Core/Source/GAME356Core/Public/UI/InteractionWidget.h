// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InteractionWidget.generated.h"

class AInteractableBase;

/**
 * HUD widget that displays a reticle and interaction prompts.
 *
 * Automatically performs line traces from screen center and shows prompts
 * when looking at interactable objects. Works with third-person cameras.
 *
 * Usage:
 * 1. Create a Widget Blueprint with this as parent
 * 2. Design your reticle and prompt text layout
 * 3. Bind the text to GetCurrentPrompt or use the OnPromptChanged event
 * 4. Add to viewport in your PlayerController or HUD
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API UInteractionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UInteractionWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

public:
	// ============================================
	// CONFIGURATION
	// ============================================

	/** How far to trace for interactables (in units) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float TraceDistance = 500.0f;

	/** Trace channel to use for interaction detection */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	/** Should the reticle change color when looking at an interactable? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Reticle")
	bool bChangeReticleColor = true;

	/** Default reticle color (nothing targeted) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Reticle")
	FLinearColor ReticleDefaultColor = FLinearColor::White;

	/** Reticle color when targeting an interactable */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Reticle")
	FLinearColor ReticleActiveColor = FLinearColor::Green;

	/** Reticle color when interaction is blocked/unavailable */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Reticle")
	FLinearColor ReticleBlockedColor = FLinearColor::Red;

	/** How long to show "blocked" feedback (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Feedback")
	float BlockedFeedbackDuration = 0.5f;

	// ============================================
	// PRESS ANIMATION SETTINGS
	// ============================================

	/** Enable press animation when interacting */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Press Animation")
	bool bEnablePressAnimation = true;

	/** Scale multiplier at the peak of press animation (1.0 = no change, 1.2 = 20% larger) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Press Animation", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float PressScaleMultiplier = 1.25f;

	/** Color to flash during press animation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Press Animation")
	FLinearColor PressFlashColor = FLinearColor(1.0f, 0.8f, 0.2f, 1.0f); // Golden yellow

	/** Duration of the "press in" phase (snappy) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Press Animation", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float PressInDuration = 0.05f;

	/** Duration of the "release" phase (smooth return) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Press Animation", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float PressOutDuration = 0.15f;

	// ============================================
	// RUNTIME STATE
	// ============================================

	/** Currently targeted interactable (if any) */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction|State")
	AInteractableBase* CurrentTarget;

	/** Current interaction prompt text */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction|State")
	FText CurrentPrompt;

	/** Is there currently an interactable in range? */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction|State")
	bool bHasTarget = false;

	/** Is the interaction currently blocked? */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction|State")
	bool bIsBlocked = false;

	/** Is the press animation currently playing? */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction|State")
	bool bIsPressAnimating = false;

	/** Current press animation progress (0 to 1, where 1 is fully pressed) */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction|State")
	float PressAnimationAlpha = 0.0f;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Get the current prompt text (for binding) */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	FText GetCurrentPrompt() const { return CurrentPrompt; }

	/** Get the current reticle color based on state */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	FLinearColor GetReticleColor() const;

	/** Show blocked feedback (call from OnDoorBlocked, etc.) */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void ShowBlockedFeedback(const FText& Message = FText());

	/** Try to interact with the current target */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool TryInteract();

	/** Manually set a custom prompt (overrides automatic detection until cleared) */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void SetCustomPrompt(const FText& Prompt);

	/** Clear any custom prompt and return to automatic detection */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void ClearCustomPrompt();

	/** Play the press animation (called automatically by TryInteract, but can be triggered manually) */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void PlayPressAnimation();

	/** Get the current press animation scale (for binding to widget render transform) */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	float GetPressScale() const;

	/** Get the current press animation color (blend between base and flash color) */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	FLinearColor GetPressColor() const;

	// ============================================
	// BLUEPRINT EVENTS
	// ============================================

	/** Called when the prompt text changes */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction|Events")
	void OnPromptChanged(const FText& NewPrompt, bool bHasInteractable);

	/** Called when a new target is acquired */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction|Events")
	void OnTargetAcquired(AInteractableBase* Target);

	/** Called when the current target is lost */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction|Events")
	void OnTargetLost();

	/** Called when blocked feedback should be shown */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction|Events")
	void OnShowBlocked(const FText& Message);

	/** Called when press animation starts (use for additional effects like particles, sounds) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction|Events")
	void OnPressAnimationStarted();

	/** Called when press animation completes */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction|Events")
	void OnPressAnimationFinished();

	/** Called every frame during press animation with current alpha (0-1) - use for custom animations */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction|Events")
	void OnPressAnimationTick(float Alpha, float Scale, FLinearColor Color);

protected:
	/** Perform the interaction trace and update state */
	void UpdateInteractionTrace();

	/** Update the prompt text based on current target */
	void UpdatePrompt();

	/** Update the press animation each frame */
	void UpdatePressAnimation(float DeltaTime);

private:
	// Custom prompt override
	bool bUsingCustomPrompt = false;
	FText CustomPrompt;

	// Blocked feedback timer
	FTimerHandle BlockedTimerHandle;

	UFUNCTION()
	void ClearBlockedState();

	// Cache for owning player
	UPROPERTY()
	APlayerController* OwningPlayer;

	// Press animation state
	bool bPressAnimationPressIn = false; // True during press-in phase, false during release
	float PressAnimationTime = 0.0f;     // Current time in animation
	FLinearColor PressBaseColor;         // Color at animation start (to blend from)
};
