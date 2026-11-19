// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableDialogue.h"

AInteractableDialogue::AInteractableDialogue()
{
	DialogueComp = CreateDefaultSubobject<UDialogueComponent>(TEXT("DialogueComponent"));

	InteractionPrompt = FText::FromString("Talk");
	bIsReusable = true;
}

void AInteractableDialogue::OnInteract_Implementation(AActor* InteractingActor)
{
	if (DialogueComp)
	{
		if (DialogueComp->bIsDialogueActive)
		{
			DialogueComp->CancelDialogue();
		}
		else
		{
			DialogueComp->StartDialogue(InteractingActor);
		}
	}
}

bool AInteractableDialogue::CanInteract_Implementation(AActor* InteractingActor) const
{
	if (!DialogueComp)
	{
		return false;
	}

	// Can't interact if already completed and not repeatable
	if (DialogueComp->bHasBeenCompleted && !DialogueComp->bIsRepeatable)
	{
		return false;
	}

	return true;
}
