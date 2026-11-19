// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "InteractableLever.generated.h"

/**
 * A lever that can be pulled to toggle state.
 * Provides smooth tick-based animation between Off and On angles.
 * Students: Override OnLeverAngleChanged in Blueprint to rotate a lever mesh.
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
	virtual void Tick(float DeltaTime) override;
	virtual void OnStateChanged_Implementation(bool bNewActive) override;

private:
	float AnimationTimer = 0.0f;
	float AnimationStartAngle = 0.0f;
	float AnimationTargetAngle = 0.0f;
};
