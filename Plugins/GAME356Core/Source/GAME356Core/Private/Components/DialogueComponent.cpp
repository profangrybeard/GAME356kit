// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Components/DialogueComponent.h"
#include "Components/KeyInventoryComponent.h"
#include "Interactables/InteractableBase.h"
#include "UI/TextPanelSubsystem.h"

UDialogueComponent::UDialogueComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDialogueComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The speaker is gone: don't leave the player held still in front of an open panel
	if (EndPlayReason == EEndPlayReason::Destroyed && !IsUnreachable())
	{
		CancelDialogue();
	}
	else if (UTextPanelSubsystem* TextPanels = UTextPanelSubsystem::Get(this))
	{
		// The level is closing (or this is already being deleted): too late to run Blueprint events
		bIsDialogueActive = false;
		TextPanels->Finish(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool UDialogueComponent::IsFinished() const
{
	return bHasBeenCompleted && !bIsRepeatable;
}

void UDialogueComponent::StartDialogue(AActor* Initiator)
{
	Initiator = UTextPanelSubsystem::FindReader(this, Initiator);
	if (!Initiator || bIsDialogueActive || IsFinished())
	{
		return;
	}

	CurrentInitiator = Initiator;
	bIsDialogueActive = true;
	bLastTalkFinished = false;

	// Filter choices based on initiator's flags
	CurrentAvailableChoices = GetAvailableChoices(Initiator);

	if (UTextPanelSubsystem* TextPanels = UTextPanelSubsystem::Get(this))
	{
		FTextPanelSession Session;
		Session.Source = this;
		Session.SourceActor = GetOwner();
		Session.Viewer = Initiator;
		Session.bHoldStill = bDisableMovementDuringDialogue;
		Session.bCloseWhenHurt = bCloseWhenHurt;
		Session.bShowPanel = bShowBuiltInPanel;
		Session.RequestClose = [this]() { CancelDialogue(); };
		Session.Pick = [this](int32 Index)
		{
			if (Index == INDEX_NONE)
			{
				ContinueDialogue();
			}
			else
			{
				SelectChoice(Index);
			}
		};

		FTextPanelContent Content;
		Content.Title = SpeakerName;
		Content.Body = BodyText;
		Content.Picture = Portrait;
		Content.bTakesInput = true;
		for (const FDialogueChoice& Choice : CurrentAvailableChoices)
		{
			Content.Choices.Add(Choice.ChoiceText);
		}
		TextPanels->Open(Session, Content);
	}

	// Fire Blueprint events
	OnDialogueOpened(SpeakerName, BodyText, Portrait, CurrentAvailableChoices);
	OnDialogueStarted.Broadcast(this);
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

	// A copy: a Blueprint reacting to the choice may start another dialogue, which closes this one
	const FDialogueChoice Choice = CurrentAvailableChoices[ChoiceIndex];
	bHasBeenCompleted = true;
	bLastTalkFinished = true;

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

	EndDialogue();
}

void UDialogueComponent::ContinueDialogue()
{
	if (!bIsDialogueActive)
	{
		return;
	}

	// With no choices to make, reading it is finishing it. If there are choices but the player lacks the
	// flags for all of them, it isn't finished: they can come back with what they need.
	if (Choices.Num() == 0)
	{
		bHasBeenCompleted = true;
		bLastTalkFinished = true;
	}
	EndDialogue();
}

void UDialogueComponent::CancelDialogue()
{
	EndDialogue();
}

TArray<FDialogueChoice> UDialogueComponent::GetAvailableChoices(AActor* Initiator) const
{
	const UKeyInventoryComponent* KeyComp = Initiator ? Initiator->FindComponentByClass<UKeyInventoryComponent>() : nullptr;

	TArray<FDialogueChoice> Available;
	for (const FDialogueChoice& Choice : Choices)
	{
		if (Choice.RequiredFlag == NAME_None || (KeyComp && KeyComp->HasKey(Choice.RequiredFlag)))
		{
			Available.Add(Choice);
		}
	}
	return Available;
}

void UDialogueComponent::EndDialogue()
{
	if (!bIsDialogueActive)
	{
		return;
	}

	bIsDialogueActive = false;
	CurrentInitiator = nullptr;
	CurrentAvailableChoices.Empty();

	// Take the panel down and let the player move, before anything reacting to the close runs
	if (UTextPanelSubsystem* TextPanels = UTextPanelSubsystem::Get(this))
	{
		TextPanels->Finish(this);
	}

	// Fire Blueprint events
	OnDialogueClosed();
	OnDialogueEnded.Broadcast(this);
}
