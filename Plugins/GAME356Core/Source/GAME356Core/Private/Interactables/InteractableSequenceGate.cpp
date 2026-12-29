// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableSequenceGate.h"
#include "Interactables/InteractableButton.h"
#include "Interactables/InteractableTriggerVolume.h"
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

	RecordStartingInputs();

	// Wait a tick for everything else to begin play: lights only settle their starting state there,
	// and linked doors have to be ready to open
	GetWorldTimerManager().SetTimerForNextTick(this, &AInteractableSequenceGate::CheckStartingState);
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
	// Count active required interactables. A collected pickup destroys itself and leaves an empty
	// slot, so an empty slot keeps the last state its input had.
	CurrentActiveCount = 0;
	InputWasActive.SetNumZeroed(RequiredInteractables.Num());

	for (int32 i = 0; i < RequiredInteractables.Num(); ++i)
	{
		if (IsValid(RequiredInteractables[i]))
		{
			InputWasActive[i] = RequiredInteractables[i]->bIsActive;
		}
		if (InputWasActive[i])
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
			// Check if any required interactable was turned off. Buttons popping back up and volumes
			// being left don't count: nobody could keep the gate solved.
			bool bAllStillActive = true;
			for (AInteractableBase* Required : RequiredInteractables)
			{
				if (Required && !Required->bIsActive && !TurnsItselfOff(Required))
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

void AInteractableSequenceGate::CheckStartingState()
{
	if (SequenceMode == ESequenceMode::OrderedSequence)
	{
		RecordStartingInputs();
	}
	else
	{
		EvaluateGateCondition();
	}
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
	return IsValid(Input) && Input->bIsActive && !TurnsItselfOff(Input);
}

bool AInteractableSequenceGate::TurnsItselfOff(const AInteractableBase* Input)
{
	if (const AInteractableButton* Button = Cast<AInteractableButton>(Input))
	{
		return Button->bIsMomentary;
	}
	if (const AInteractableTriggerVolume* Volume = Cast<AInteractableTriggerVolume>(Input))
	{
		return Volume->ActivationMode == ETriggerActivation::OnEnterExit
			|| Volume->ActivationMode == ETriggerActivation::WhileInside;
	}
	return false;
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
