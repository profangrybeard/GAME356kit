// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Components/DialogueComponent.h"
#include "Components/KeyInventoryComponent.h"
#include "Interactables/InteractableBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UDialogueComponent::UDialogueComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDialogueComponent::StartDialogue(AActor* Initiator)
{
	if (!Initiator)
	{
		return;
	}

	// Guard: already active or already completed and not repeatable
	if (bIsDialogueActive)
	{
		return;
	}
	if (bHasBeenCompleted && !bIsRepeatable)
	{
		return;
	}

	CurrentInitiator = Initiator;
	bIsDialogueActive = true;

	// Filter choices based on initiator's flags
	CurrentAvailableChoices = GetAvailableChoices(Initiator);

	// Disable movement if configured
	if (bDisableMovementDuringDialogue)
	{
		ACharacter* Character = Cast<ACharacter>(Initiator);
		if (Character && Character->GetCharacterMovement())
		{
			Character->GetCharacterMovement()->DisableMovement();
		}
	}

	// Fire Blueprint event with filtered choices
	OnDialogueOpened(SpeakerName, BodyText, Portrait, CurrentAvailableChoices);
}

void UDialogueComponent::SelectChoice(int32 ChoiceIndex)
{
	if (!bIsDialogueActive)
	{
		return;
	}

	// Validate index against filtered choices
	if (!CurrentAvailableChoices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	const FDialogueChoice& Choice = CurrentAvailableChoices[ChoiceIndex];

	// Apply consequences: set flag on initiator's KeyInventoryComponent
	if (Choice.FlagToSet != NAME_None && CurrentInitiator.IsValid())
	{
		UKeyInventoryComponent* KeyComp = CurrentInitiator->FindComponentByClass<UKeyInventoryComponent>();
		if (KeyComp)
		{
			KeyComp->AddKey(Choice.FlagToSet);
		}
	}

	// Apply consequences: activate/deactivate linked interactable
	if (Choice.LinkedInteractable)
	{
		Choice.LinkedInteractable->SetLastInteractor(CurrentInitiator.Get());
		Choice.LinkedInteractable->SetActive(!Choice.bDeactivateLinked);
	}

	// Fire events
	OnChoiceSelected(ChoiceIndex, Choice);
	OnDialogueChoiceMade.Broadcast(this, ChoiceIndex, Choice);

	bHasBeenCompleted = true;

	EndDialogue();
}

void UDialogueComponent::CancelDialogue()
{
	if (!bIsDialogueActive)
	{
		return;
	}

	EndDialogue();
}

TArray<FDialogueChoice> UDialogueComponent::GetAvailableChoices(AActor* Initiator) const
{
	TArray<FDialogueChoice> Available;

	if (!Initiator)
	{
		// No initiator — return all choices without flag requirements
		for (const FDialogueChoice& Choice : Choices)
		{
			if (Choice.RequiredFlag == NAME_None)
			{
				Available.Add(Choice);
			}
		}
		return Available;
	}

	UKeyInventoryComponent* KeyComp = Initiator->FindComponentByClass<UKeyInventoryComponent>();

	for (const FDialogueChoice& Choice : Choices)
	{
		if (Choice.RequiredFlag == NAME_None)
		{
			// No flag requirement — always available
			Available.Add(Choice);
		}
		else if (KeyComp && KeyComp->HasKey(Choice.RequiredFlag))
		{
			// Initiator has the required flag
			Available.Add(Choice);
		}
	}

	return Available;
}

void UDialogueComponent::EndDialogue()
{
	bIsDialogueActive = false;

	// Re-enable movement
	if (bDisableMovementDuringDialogue && CurrentInitiator.IsValid())
	{
		ACharacter* Character = Cast<ACharacter>(CurrentInitiator.Get());
		if (Character && Character->GetCharacterMovement())
		{
			Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}

	// Fire Blueprint event
	OnDialogueClosed();

	// Clear state
	CurrentInitiator = nullptr;
	CurrentAvailableChoices.Empty();
}
