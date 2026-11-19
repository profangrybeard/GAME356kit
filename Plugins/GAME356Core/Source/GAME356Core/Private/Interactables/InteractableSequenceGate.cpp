// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableSequenceGate.h"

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
			Required->OnActiveStateChanged.AddDynamic(this, &AInteractableSequenceGate::OnWatchedInteractableStateChanged);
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
	int32 PreviousActiveCount = CurrentActiveCount;
	CurrentActiveCount = 0;

	for (AInteractableBase* Required : RequiredInteractables)
	{
		if (Required && Required->bIsActive)
		{
			CurrentActiveCount++;
		}
	}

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
		// Check if the next expected interactable in sequence just activated
		if (CurrentSequenceIndex < TotalRequired)
		{
			AInteractableBase* Expected = RequiredInteractables[CurrentSequenceIndex];

			if (Expected && Expected->bIsActive)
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
			}
			else
			{
				// Check if a WRONG interactable activated.
				// Only look past the expected step. Earlier steps are already correctly active,
				// so counting them would report the wrong interactable.
				for (int32 i = CurrentSequenceIndex + 1; i < TotalRequired; i++)
				{
					if (RequiredInteractables[i] && RequiredInteractables[i]->bIsActive)
					{
						// Wrong order!
						OnWrongSequenceOrder(RequiredInteractables[i]);

						if (bResetOnWrongOrder)
						{
							ResetSequence();
						}
						break;
					}
				}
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

	OnSequenceReset();
}
