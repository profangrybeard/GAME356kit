// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "InteractableLever.generated.h"

/**
 * A lever that can be pulled to toggle state.
 * Provides smooth tick-based animation between Off and On angles.
 * Students: give the part that swings the component tag "Moving" and the lever tilts it by itself
 * (Pitch, from Off Angle to On Angle, starting from where you placed it). For anything else,
 * use the On Lever Angle Changed event.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableLever : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableLever();

	// ============================================
	// LEVER PROPERTIES
	// ============================================

	/** Rotation angle when lever is in "off" position (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever")
	float OffAngle = 0.0f;

	/** Rotation angle when lever is in "on" position (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever")
	float OnAngle = 45.0f;

	/** Time to animate between positions (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever", meta = (ClampMin = "0.05"))
	float AnimationDuration = 0.3f;

	/** Optional animation curve for lever movement. Leave empty for smooth ease in/out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever")
	UCurveFloat* AnimationCurve;

	/**
	 * Keep this lever matched to the doors it's linked to. If a linked door is opened or closed some
	 * other way (the player uses it by hand, it auto-closes, an encounter seals it), the lever moves
	 * to match once the door finishes, and its other linked interactables follow. Without this, the
	 * next pull would do nothing. Only applies when Propagate Interaction To Linked is off.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever")
	bool bFollowLinkedDoors = true;

	// ============================================
	// RUNTIME STATE
	// ============================================

	/** Current interpolated angle (for animation binding) */
	UPROPERTY(BlueprintReadOnly, Category = "Lever|State")
	float CurrentAngle = 0.0f;

	/** Is the lever currently animating? */
	UPROPERTY(BlueprintReadOnly, Category = "Lever|State")
	bool bIsAnimating = false;

	/** Current animation progress (0 = start position, 1 = end position) */
	UPROPERTY(BlueprintReadOnly, Category = "Lever|State")
	float AnimationProgress = 0.0f;

	// ============================================
	// EVENTS
	// ============================================

	/** Called when lever is pulled to the ON position */
	UFUNCTION(BlueprintImplementableEvent, Category = "Lever|Events")
	void OnLeverOn();

	/** Called when lever is pulled to the OFF position */
	UFUNCTION(BlueprintImplementableEvent, Category = "Lever|Events")
	void OnLeverOff();

	/** Called every tick during animation with current angle. Use to rotate lever mesh. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Lever|Events")
	void OnLeverAngleChanged(float NewAngle, float Progress);

	/** Called when lever animation starts */
	UFUNCTION(BlueprintImplementableEvent, Category = "Lever|Events")
	void OnLeverAnimationStarted(bool bTowardOn);

	/** Called when lever animation finishes */
	UFUNCTION(BlueprintImplementableEvent, Category = "Lever|Events")
	void OnLeverAnimationFinished(bool bIsNowOn);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** A linked door changed state (see bFollowLinkedDoors) */
	UFUNCTION()
	void OnLinkedDoorStateChanged(bool bDoorOpen);
	virtual void OnStateChanged_Implementation(bool bNewActive) override;

private:
	float AnimationTimer = 0.0f;
	float AnimationStartAngle = 0.0f;
	float AnimationTargetAngle = 0.0f;

	/** Tilt the parts tagged "Moving" to CurrentAngle */
	void PoseHandle() { PoseMovingParts(FVector::ZeroVector, FRotator(CurrentAngle, 0.0f, 0.0f)); }
};
