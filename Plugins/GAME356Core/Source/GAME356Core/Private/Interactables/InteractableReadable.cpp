// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableReadable.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

AInteractableReadable::AInteractableReadable()
{
	InteractionPrompt = FText::FromString("Read");
	bIsReusable = true; // Can be read multiple times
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
	if (bIsBeingRead)
	{
		return;
	}

	bIsBeingRead = true;
	CurrentReader = Reader;

	// Update prompt to close
	InteractionPrompt = ClosePrompt;

	// Disable movement if configured
	if (bDisableMovementWhileReading && Reader)
	{
		ACharacter* Character = Cast<ACharacter>(Reader);
		if (Character && Character->GetCharacterMovement())
		{
			Character->GetCharacterMovement()->DisableMovement();
		}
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

	// Re-enable movement
	if (bDisableMovementWhileReading && CurrentReader.IsValid())
	{
		ACharacter* Character = Cast<ACharacter>(CurrentReader.Get());
		if (Character && Character->GetCharacterMovement())
		{
			Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}

	// Restore prompt
	InteractionPrompt = ReadPrompt;

	// Set inactive
	SetActive(false);

	// Fire Blueprint event
	OnReadableClosed();

	CurrentReader = nullptr;
}
