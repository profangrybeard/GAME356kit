// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableButton.h"
#include "TimerManager.h"

AInteractableButton::AInteractableButton()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Only tick when animating

	InteractionPrompt = FText::FromString("Press");
	bIsReusable = true;
}

void AInteractableButton::BeginPlay()
{
	Super::BeginPlay();

	// Start the cap where the button's state says it should be
	FindMovingParts();
	if (HasMovingParts())
	{
		CurrentDepth = bIsActive ? PressDepth : 0.0f;
		PoseCap();
	}
}

void AInteractableButton::OnInteract_Implementation(AActor* InteractingActor)
{
	if (!CanInteract(InteractingActor))
	{
		return;
	}

	if (bIsMomentary)
	{
		// Momentary: always activate, then reset after delay
		SetActive(true);
	}
	else
	{
		// Toggle behavior
		ToggleActive();
	}

	bHasBeenUsed = true;

	// Play interaction sound
	PlayInteractableSound(InteractSound);
}

void AInteractableButton::OnStateChanged_Implementation(bool bNewActive)
{
	// Don't call Super — we handle audio ourselves to avoid double sounds
	// (Base class OnStateChanged plays ActivateSound/DeactivateSound)
	PlayInteractableSound(bNewActive ? ActivateSound : DeactivateSound);

	// Start press animation
	AnimationStartDepth = CurrentDepth;
	AnimationTargetDepth = bNewActive ? PressDepth : 0.0f;
	AnimationTimer = 0.0f;
	bIsAnimating = true;
	SetActorTickEnabled(true);

	if (bNewActive)
	{
		OnPressed();

		// Set up reset timer for momentary buttons
		if (bIsMomentary)
		{
			GetWorldTimerManager().SetTimer(
				ResetTimerHandle,
				this,
				&AInteractableButton::ResetButton,
				ResetDelay,
				false
			);
		}
	}
	else
	{
		OnReleased();
	}
}

void AInteractableButton::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsAnimating)
	{
		return;
	}

	AnimationTimer += DeltaTime;

	// Calculate animation alpha
	float Alpha = FMath::Clamp(AnimationTimer / PressAnimationDuration, 0.0f, 1.0f);

	// Smooth ease in/out
	Alpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);

	// Interpolate depth
	CurrentDepth = FMath::Lerp(AnimationStartDepth, AnimationTargetDepth, Alpha);
	PoseCap();

	// Notify Blueprint every tick
	OnButtonDepthChanged(CurrentDepth, Alpha);

	// Check if animation is complete
	if (AnimationTimer >= PressAnimationDuration)
	{
		CurrentDepth = AnimationTargetDepth;
		PoseCap();
		bIsAnimating = false;
		SetActorTickEnabled(false);
	}
}

void AInteractableButton::ResetButton()
{
	SetActive(false);
}
