// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "UI/InteractionWidget.h"
#include "Interactables/InteractableBase.h"
#include "UI/TextPanelSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/World.h"

UInteractionWidget::UInteractionWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UInteractionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Cache the owning player
	OwningPlayer = GetOwningPlayer();
}

void UInteractionWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Update interaction trace every frame
	UpdateInteractionTrace();
	UpdatePrompt();

	// Update press animation if active
	if (bIsPressAnimating)
	{
		UpdatePressAnimation(InDeltaTime);
	}
}

void UInteractionWidget::UpdateInteractionTrace()
{
	if (!OwningPlayer)
	{
		OwningPlayer = GetOwningPlayer();
		if (!OwningPlayer)
		{
			return;
		}
	}

	AInteractableBase* PreviousTarget = CurrentTarget;

	// Get camera viewpoint for trace
	FVector CameraLocation;
	FRotator CameraRotation;
	OwningPlayer->GetPlayerViewPoint(CameraLocation, CameraRotation);

	FVector TraceStart = CameraLocation;
	FVector TraceEnd = CameraLocation + (CameraRotation.Vector() * TraceDistance);

	// Perform line trace
	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwningPlayer->GetPawn());
	QueryParams.bTraceComplex = false; // Use simple collision (box colliders, etc.)

	bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		TraceChannel,
		QueryParams
	);

	// Check if we hit an interactable
	CurrentTarget = nullptr;
	if (bHit && HitResult.GetActor())
	{
		CurrentTarget = Cast<AInteractableBase>(HitResult.GetActor());
	}

	bHasTarget = (CurrentTarget != nullptr);

	// Fire events for target changes
	if (CurrentTarget != PreviousTarget)
	{
		if (CurrentTarget)
		{
			OnTargetAcquired(CurrentTarget);
		}
		else if (PreviousTarget)
		{
			OnTargetLost();
		}
	}
}

void UInteractionWidget::UpdatePrompt()
{
	FText NewPrompt;

	if (bUsingCustomPrompt)
	{
		NewPrompt = CustomPrompt;
	}
	else if (const UTextPanelSubsystem* TextPanels = UTextPanelSubsystem::Get(this); TextPanels && TextPanels->GetPanel())
	{
		NewPrompt = FText::GetEmpty(); // the panel shows its own hint
	}
	else if (CurrentTarget)
	{
		NewPrompt = CurrentTarget->InteractionPrompt;
	}
	else
	{
		NewPrompt = FText::GetEmpty();
	}

	// Only fire event if prompt actually changed
	if (!NewPrompt.EqualTo(CurrentPrompt))
	{
		CurrentPrompt = NewPrompt;
		OnPromptChanged(CurrentPrompt, bHasTarget);
	}
}

FLinearColor UInteractionWidget::GetReticleColor() const
{
	if (!bChangeReticleColor)
	{
		return ReticleDefaultColor;
	}

	if (bIsBlocked)
	{
		return ReticleBlockedColor;
	}

	if (bHasTarget)
	{
		// Check if interaction is possible
		if (CurrentTarget && CurrentTarget->CanInteract(OwningPlayer ? OwningPlayer->GetPawn() : nullptr))
		{
			return ReticleActiveColor;
		}
		return ReticleBlockedColor; // Has target but can't interact
	}

	return ReticleDefaultColor;
}

void UInteractionWidget::ShowBlockedFeedback(const FText& Message)
{
	bIsBlocked = true;

	OnShowBlocked(Message.IsEmpty() ? FText::FromString("Blocked") : Message);

	// Clear blocked state after duration
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BlockedTimerHandle);
		World->GetTimerManager().SetTimer(
			BlockedTimerHandle,
			this,
			&UInteractionWidget::ClearBlockedState,
			BlockedFeedbackDuration,
			false
		);
	}
}

void UInteractionWidget::ClearBlockedState()
{
	bIsBlocked = false;
}

bool UInteractionWidget::TryInteract()
{
	// With a note open, Interact closes it wherever the player is looking
	if (UTextPanelSubsystem* TextPanels = UTextPanelSubsystem::Get(this); TextPanels && TextPanels->IsTextPanelOpen())
	{
		TextPanels->CloseTextPanel();
		return true;
	}

	if (!CurrentTarget)
	{
		return false;
	}

	AActor* InteractingActor = OwningPlayer ? OwningPlayer->GetPawn() : nullptr;

	if (CurrentTarget->CanInteract(InteractingActor))
	{
		// Record the interactor first so linked interactables receive it (bPropagateInteractionToLinked)
		CurrentTarget->SetLastInteractor(InteractingActor);
		CurrentTarget->ClearLinkMaster(); // the player is driving it now, not a linked master
		CurrentTarget->OnInteract(InteractingActor);

		// Play press animation on successful interaction
		if (bEnablePressAnimation)
		{
			PlayPressAnimation();
		}

		return true;
	}

	// Interaction blocked — play blocked sound and feedback
	CurrentTarget->OnInteractBlocked(InteractingActor);
	return false;
}

void UInteractionWidget::SetCustomPrompt(const FText& Prompt)
{
	bUsingCustomPrompt = true;
	CustomPrompt = Prompt;
	UpdatePrompt();
}

void UInteractionWidget::ClearCustomPrompt()
{
	bUsingCustomPrompt = false;
	CustomPrompt = FText::GetEmpty();
	UpdatePrompt();
}

void UInteractionWidget::PlayPressAnimation()
{
	if (!bEnablePressAnimation)
	{
		return;
	}

	// Store current color as base for blending
	PressBaseColor = GetReticleColor();

	// Start the press-in phase
	bIsPressAnimating = true;
	bPressAnimationPressIn = true;
	PressAnimationTime = 0.0f;
	PressAnimationAlpha = 0.0f;

	OnPressAnimationStarted();
}

void UInteractionWidget::UpdatePressAnimation(float DeltaTime)
{
	PressAnimationTime += DeltaTime;

	if (bPressAnimationPressIn)
	{
		// Press-in phase: quick snap to full scale
		float Progress = FMath::Clamp(PressAnimationTime / PressInDuration, 0.0f, 1.0f);

		// Use ease-out for snappy feel (starts fast, slows at end)
		PressAnimationAlpha = FMath::InterpEaseOut(0.0f, 1.0f, Progress, 2.0f);

		if (Progress >= 1.0f)
		{
			// Transition to release phase
			bPressAnimationPressIn = false;
			PressAnimationTime = 0.0f;
			PressAnimationAlpha = 1.0f;
		}
	}
	else
	{
		// Release phase: smooth return to normal
		float Progress = FMath::Clamp(PressAnimationTime / PressOutDuration, 0.0f, 1.0f);

		// Use ease-in-out for smooth release
		PressAnimationAlpha = FMath::InterpEaseInOut(1.0f, 0.0f, Progress, 2.0f);

		if (Progress >= 1.0f)
		{
			// Animation complete
			bIsPressAnimating = false;
			PressAnimationAlpha = 0.0f;
			OnPressAnimationFinished();
			return;
		}
	}

	// Fire tick event with current values
	OnPressAnimationTick(PressAnimationAlpha, GetPressScale(), GetPressColor());
}

float UInteractionWidget::GetPressScale() const
{
	if (!bIsPressAnimating)
	{
		return 1.0f;
	}

	// Interpolate from 1.0 to PressScaleMultiplier based on alpha
	return FMath::Lerp(1.0f, PressScaleMultiplier, PressAnimationAlpha);
}

FLinearColor UInteractionWidget::GetPressColor() const
{
	if (!bIsPressAnimating)
	{
		return GetReticleColor();
	}

	// Blend from base color to flash color based on alpha
	return FMath::Lerp(PressBaseColor, PressFlashColor, PressAnimationAlpha);
}
