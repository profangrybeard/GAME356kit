// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableLever.h"

AInteractableLever::AInteractableLever()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Only tick when animating

	InteractionPrompt = FText::FromString("Pull Lever");
	bIsReusable = true;
}

void AInteractableLever::OnStateChanged_Implementation(bool bNewActive)
{
	Super::OnStateChanged_Implementation(bNewActive);

	// Start animation toward target angle
	AnimationStartAngle = CurrentAngle;
	AnimationTargetAngle = bNewActive ? OnAngle : OffAngle;
	AnimationTimer = 0.0f;
	bIsAnimating = true;

	// Enable tick for animation
	SetActorTickEnabled(true);

	// Notify Blueprint
	OnLeverAnimationStarted(bNewActive);

	// Fire on/off events immediately so linked interactables respond
	if (bNewActive)
	{
		OnLeverOn();
	}
	else
	{
		OnLeverOff();
	}
}

void AInteractableLever::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsAnimating)
	{
		return;
	}

	AnimationTimer += DeltaTime;

	// Calculate animation alpha (0 to 1)
	float Alpha = FMath::Clamp(AnimationTimer / AnimationDuration, 0.0f, 1.0f);

	// Apply curve if available, otherwise use smooth ease in/out
	if (AnimationCurve)
	{
		Alpha = AnimationCurve->GetFloatValue(Alpha);
	}
	else
	{
		Alpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);
	}

	// Interpolate angle
	CurrentAngle = FMath::Lerp(AnimationStartAngle, AnimationTargetAngle, Alpha);
	AnimationProgress = Alpha;

	// Notify Blueprint every tick
	OnLeverAngleChanged(CurrentAngle, AnimationProgress);

	// Check if animation is complete
	if (AnimationTimer >= AnimationDuration)
	{
		CurrentAngle = AnimationTargetAngle;
		AnimationProgress = 1.0f;
		bIsAnimating = false;

		// Disable tick when not animating
		SetActorTickEnabled(false);

		// Notify Blueprint
		OnLeverAnimationFinished(bIsActive);
	}
}
