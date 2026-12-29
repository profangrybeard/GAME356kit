// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableSequenceGate.h"
#include "Interactables/InteractableButton.h"
#include "TimerManager.h"

AInteractableSequenceGate::AInteractableSequenceGate()
{
	// Sequence gates are not directly interactable
	InteractionPrompt = FText::GetEmpty();
	bIsReusable = true;
}

void AInteractableSequenceGate::BeginPlay()
{
	Super::BeginPlay();
	BindToRequiredInteractables();

	// Again next tick: some inputs (lights) only settle their starting state in their own BeginPlay
	RecordStartingInputs();
	GetWorldTimerManager().SetTimerForNextTick(this, &AInteractableSequenceGate::RecordStartingInputs);
}

bool AInteractableSequenceGate::CanInteract_Implementation(AActor* InteractingActor) const
{
	// Sequence gates are not directly interactable by the player
	return false;
}

void AInteractableSequenceGate::BindToRequiredInteractables()
{
	for (AInteractableBase* Required : RequiredInteractables)
	{
		if (Required)
		{
			Required->OnActiveStateChanged.AddUniqueDynamic(this, &AInteractableSequenceGate::OnWatchedInteractableStateChanged);
		}
	}
}

void AInteractableSequenceGate::OnWatchedInteractableStateChanged(bool bNewActive)
{
	EvaluateGateCondition();
}

void AInteractableSequenceGate::EvaluateGateCondition()
{
	// Count active required interactables
	CurrentActiveCount = 0;

	for (AInteractableBase* Required : RequiredInteractables)
	{
		if (Required && Required->bIsActive)
		{
			CurrentActiveCount++;
		}
	}

	TArray<AInteractableBase*> NewlyActivated;
	UpdateActiveInputs(NewlyActivated);

	int32 TotalRequired = RequiredInteractables.Num();
	bool bWasSatisfied = bIsGateSatisfied;

	switch (SequenceMode)
	{
	case ESequenceMode::AllActive:
	{
		bIsGateSatisfied = (CurrentActiveCount >= TotalRequired) && (TotalRequired > 0);

		// Fire progress event
		OnSequenceProgress(CurrentActiveCount, TotalRequired);

		// Handle deactivation
		if (bWasSatisfied && !bIsGateSatisfied && bResetOnDeactivation)
		{
			SetActive(false);
			OnGateUnsatisfied();
		}
		else if (!bWasSatisfied && bIsGateSatisfied)
		{
			SetActive(true);
			PlayInteractableSound(ActivateSound);
			OnGateSatisfied();
		}
		break;
	}

	case ESequenceMode::OrderedSequence:
	{
		// While the inputs are about to drop back after a reset, nothing counts as a step
		if (!GetWorldTimerManager().IsTimerActive(InputResetTimerHandle))
		{
			for (AInteractableBase* Activated : NewlyActivated)
			{
				HandleOrderedActivation(Activated);
			}
		}

		// Handle deactivation in ordered mode
		if (bWasSatisfied && bResetOnDeactivation)
		{
			// Check if any required interactable deactivated
			bool bAllStillActive = true;
			for (AInteractableBase* Required : RequiredInteractables)
			{
				if (Required && !Required->bIsActive)
				{
					bAllStillActive = false;
					break;
				}
			}

			if (!bAllStillActive)
			{
				bIsGateSatisfied = false;
				SetActive(false);
				OnGateUnsatisfied();
				ResetSequence();
			}
		}
		break;
	}

	case ESequenceMode::MinimumCount:
	{
		bIsGateSatisfied = (CurrentActiveCount >= MinimumRequired);

		// Fire progress event
		OnSequenceProgress(CurrentActiveCount, MinimumRequired);

		if (bWasSatisfied && !bIsGateSatisfied && bResetOnDeactivation)
		{
			SetActive(false);
			OnGateUnsatisfied();
		}
		else if (!bWasSatisfied && bIsGateSatisfied)
		{
			SetActive(true);
			PlayInteractableSound(ActivateSound);
			OnGateSatisfied();
		}
		break;
	}
	}
}

void AInteractableSequenceGate::UpdateActiveInputs(TArray<AInteractableBase*>& OutNewlyActivated)
{
	for (AInteractableBase* Required : RequiredInteractables)
	{
		if (!Required)
		{
			continue;
		}

		if (!Required->bIsActive)
		{
			ActiveInputs.Remove(Required);
		}
		else if (!ActiveInputs.Contains(Required))
		{
			ActiveInputs.Add(Required);
			OutNewlyActivated.Add(Required);
		}
	}
}

void AInteractableSequenceGate::RecordStartingInputs()
{
	// Inputs that start on (a lit torch) aren't steps the player took
	TArray<AInteractableBase*> Ignored;
	UpdateActiveInputs(Ignored);
}

void AInteractableSequenceGate::HandleOrderedActivation(AInteractableBase* Activated)
{
	const int32 TotalRequired = RequiredInteractables.Num();
	if (CurrentSequenceIndex >= TotalRequired)
	{
		return; // Already solved
	}

	if (RequiredInteractables[CurrentSequenceIndex] == Activated)
	{
		// Correct! Advance sequence
		CurrentSequenceIndex++;
		OnSequenceProgress(CurrentSequenceIndex, TotalRequired);

		if (CurrentSequenceIndex >= TotalRequired)
		{
			// All activated in order
			bIsGateSatisfied = true;
			SetActive(true);
			PlayInteractableSound(ActivateSound);
			OnGateSatisfied();
		}
		return;
	}

	// Using an earlier step again is harmless. Jumping ahead is the wrong order.
	for (int32 i = CurrentSequenceIndex + 1; i < TotalRequired; i++)
	{
		if (RequiredInteractables[i] == Activated)
		{
			OnWrongSequenceOrder(Activated);

			if (bResetOnWrongOrder)
			{
				ResetSequence();
			}
			return;
		}
	}
}

void AInteractableSequenceGate::ScheduleInputReset()
{
	if (!bResetInputs || SequenceMode != ESequenceMode::OrderedSequence)
	{
		return;
	}

	for (AInteractableBase* Required : RequiredInteractables)
	{
		if (NeedsInputReset(Required))
		{
			// Wait a moment, so the player sees their lever move before it drops back
			GetWorldTimerManager().SetTimer(InputResetTimerHandle, this,
				&AInteractableSequenceGate::ResetInputs, FMath::Max(InputResetDelay, 0.01f), false);
			return;
		}
	}
}

void AInteractableSequenceGate::ResetInputs()
{
	for (AInteractableBase* Required : RequiredInteractables)
	{
		if (NeedsInputReset(Required))
		{
			Required->SetActive(false);
			Required->bHasBeenUsed = false; // One-use inputs have to work again, or the puzzle can't be solved
		}
	}
}

bool AInteractableSequenceGate::NeedsInputReset(const AInteractableBase* Input) const
{
	if (!IsValid(Input) || !Input->bIsActive)
	{
		return false;
	}

	// Momentary buttons pop back up by themselves
	const AInteractableButton* Button = Cast<AInteractableButton>(Input);
	return !Button || !Button->bIsMomentary;
}

bool AInteractableSequenceGate::CheckGateCondition()
{
	EvaluateGateCondition();
	return bIsGateSatisfied;
}

void AInteractableSequenceGate::ResetSequence()
{
	CurrentSequenceIndex = 0;
	CurrentActiveCount = 0;
	bIsGateSatisfied = false;

	if (bIsActive)
	{
		SetActive(false);
	}

	ScheduleInputReset();

	OnSequenceReset();
}
