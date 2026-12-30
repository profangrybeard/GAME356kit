// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableReadable.h"
#include "UI/TextPanelSubsystem.h"

AInteractableReadable::AInteractableReadable()
{
	InteractionPrompt = FText::FromString("Read");
	bIsReusable = true; // Can be read multiple times
}

void AInteractableReadable::BeginPlay()
{
	Super::BeginPlay();

	// Interaction Prompt and Read Prompt are the same thing here. Use whichever one was changed.
	if (InteractionPrompt.EqualTo(GetDefault<AInteractableReadable>()->InteractionPrompt))
	{
		InteractionPrompt = ReadPrompt;
	}
}

void AInteractableReadable::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The note is gone: don't leave its text on the screen
	if (EndPlayReason == EEndPlayReason::Destroyed && !IsUnreachable())
	{
		CloseReadable();
	}
	else if (UTextPanelSubsystem* TextPanels = UTextPanelSubsystem::Get(this))
	{
		// The level is closing: too late to run Blueprint events or change linked interactables
		bIsBeingRead = false;
		TextPanels->Finish(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AInteractableReadable::OnInteract_Implementation(AActor* InteractingActor)
{
	if (bIsBeingRead)
	{
		CloseReadable();
	}
	else
	{
		OpenReadable(InteractingActor);
	}
}

void AInteractableReadable::OpenReadable(AActor* Reader)
{
	Reader = UTextPanelSubsystem::FindReader(this, Reader);
	if (bIsBeingRead || !Reader)
	{
		return;
	}

	bIsBeingRead = true;
	bHasBeenUsed = true;

	// Update prompt to close
	ReadPrompt = InteractionPrompt;
	InteractionPrompt = ClosePrompt;

	if (UTextPanelSubsystem* TextPanels = UTextPanelSubsystem::Get(this))
	{
		FTextPanelSession Session;
		Session.Source = this;
		Session.SourceActor = this;
		Session.Viewer = Reader;
		Session.bHoldStill = bDisableMovementWhileReading;
		Session.WalkAwayDistance = WalkAwayDistance;
		Session.bCloseWhenHurt = bDisableMovementWhileReading; // held still, they couldn't defend themselves
		Session.bShowPanel = bShowBuiltInPanel;
		Session.RequestClose = [this]() { CloseReadable(); };

		FTextPanelContent Content;
		Content.Title = Title;
		Content.Body = BodyText;
		Content.Picture = Illustration;
		TextPanels->Open(Session, Content);
	}

	// Play interaction sound
	PlayInteractableSound(InteractSound);

	// Set active state (triggers linked interactables)
	SetActive(true);

	// Fire Blueprint event with content
	OnReadableOpened(Title, BodyText, Illustration);
}

void AInteractableReadable::CloseReadable()
{
	if (!bIsBeingRead)
	{
		return;
	}

	bIsBeingRead = false;

	// Restore prompt
	InteractionPrompt = ReadPrompt;

	// Take the panel down and let the player move, before anything reacting to the close runs
	if (UTextPanelSubsystem* TextPanels = UTextPanelSubsystem::Get(this))
	{
		TextPanels->Finish(this);
	}

	// Set inactive
	SetActive(false);

	// Fire Blueprint event
	OnReadableClosed();
}
