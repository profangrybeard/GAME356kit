// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableDoor.h"

AInteractableLever::AInteractableLever()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Only tick when animating

	InteractionPrompt = FText::FromString("Pull Lever");
	bIsReusable = true;
}

void AInteractableLever::BeginPlay()
{
	Super::BeginPlay();

	// Start the handle where the lever's state says it should be
	FindMovingParts();
	if (HasMovingParts())
	{
		CurrentAngle = bIsActive ? OnAngle : OffAngle;
		PoseHandle();
	}

	// Listen to linked doors so the lever can follow them (bFollowLinkedDoors)
	for (AInteractableBase* Linked : LinkedInteractables)
	{
		if (AInteractableDoor* Door = Cast<AInteractableDoor>(Linked))
		{
			Door->OnActiveStateChanged.AddUniqueDynamic(this, &AInteractableLever::OnLinkedDoorStateChanged);
		}
	}
}

void AInteractableLever::OnLinkedDoorStateChanged(bool bDoorOpen)
{
	// In propagate mode the lever is a toggle relay, not a mirror, so there's no state to match
	if (!bFollowLinkedDoors || bPropagateInteractionToLinked)
	{
		return;
	}

	// SetActive moves the lever and syncs its other links. The door that reported is already
	// in this state, so it isn't driven again.
	SetActive(bDoorOpen);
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
	PoseHandle();

	// Notify Blueprint every tick
	OnLeverAngleChanged(CurrentAngle, AnimationProgress);

	// Check if animation is complete
	if (AnimationTimer >= AnimationDuration)
	{
		CurrentAngle = AnimationTargetAngle;
		PoseHandle();
		AnimationProgress = 1.0f;
		bIsAnimating = false;

		// Disable tick when not animating
		SetActorTickEnabled(false);

		// Notify Blueprint
		OnLeverAnimationFinished(bIsActive);
	}
}
