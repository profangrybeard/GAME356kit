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
			if (DialogueComp->bIsDialogueActive)
			{
				PlayInteractableSound(InteractSound);
			}
		}
	}
}

bool AInteractableDialogue::CanInteract_Implementation(AActor* InteractingActor) const
{
	// One-use dialogue (Is Repeatable or Is Reusable off) is used up once it has been completed
	return bIsEnabled && DialogueComp && !DialogueComp->IsFinished()
		&& (bIsReusable || !DialogueComp->bHasBeenCompleted);
}
