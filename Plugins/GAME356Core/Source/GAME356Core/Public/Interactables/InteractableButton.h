// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "InteractableButton.generated.h"

/**
 * A button that can be pressed.
 * Supports momentary (auto-reset) or toggle behavior.
 * Provides smooth tick-based press/release animation.
 * Students: give the part that presses in the component tag "Moving" and the button pushes it by
 * itself (Press Depth units down its own Z axis, starting from where you placed it). For anything
 * else, use the On Button Depth Changed event.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableButton : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableButton();

	// ============================================
	// BUTTON PROPERTIES
	// ============================================

	/** If true, button automatically resets to unpressed after ResetDelay */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button")
	bool bIsMomentary = false;

	/** Time before momentary button resets (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button", meta = (EditCondition = "bIsMomentary"))
	float ResetDelay = 1.0f;

	/** How far the button depresses (for animation, units) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button")
	float PressDepth = 5.0f;

	/** Time to animate button press (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button", meta = (ClampMin = "0.01"))
	float PressAnimationDuration = 0.1f;

	// ============================================
	// RUNTIME STATE
	// ============================================

	/** Current press depth (0 = unpressed, PressDepth = fully pressed) */
	UPROPERTY(BlueprintReadOnly, Category = "Button|State")
	float CurrentDepth = 0.0f;

	/** Is the button currently animating? */
	UPROPERTY(BlueprintReadOnly, Category = "Button|State")
	bool bIsAnimating = false;

	// ============================================
	// EVENTS
	// ============================================

	/** Called when button is pressed */
	UFUNCTION(BlueprintImplementableEvent, Category = "Button|Events")
	void OnPressed();

	/** Called when button is released (momentary) or toggled off */
	UFUNCTION(BlueprintImplementableEvent, Category = "Button|Events")
	void OnReleased();

	/** Called every tick during animation. Use to move button mesh. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Button|Events")
	void OnButtonDepthChanged(float NewDepth, float Progress);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;
	virtual void OnStateChanged_Implementation(bool bNewActive) override;

private:
	FTimerHandle ResetTimerHandle;

	UFUNCTION()
	void ResetButton();

	// Animation state
	float AnimationTimer = 0.0f;
	float AnimationStartDepth = 0.0f;
	float AnimationTargetDepth = 0.0f;

	/** Push the parts tagged "Moving" in by CurrentDepth */
	void PoseCap() { PoseMovingParts(FVector(0.0f, 0.0f, -CurrentDepth)); }
};
