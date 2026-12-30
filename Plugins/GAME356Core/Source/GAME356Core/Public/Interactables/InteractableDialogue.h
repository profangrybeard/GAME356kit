// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "Components/DialogueComponent.h"
#include "InteractableDialogue.generated.h"

/**
 * Convenience actor for dialogue with choices.
 *
 * Pre-wires a DialogueComponent onto an InteractableBase.
 * Inherits linking, audio, prompts, and interaction flow.
 * Player interacts → dialogue opens → player picks a choice → consequences fire.
 *
 * Students: place BP_TalkingNPC, which is this with a body the player can aim at.
 * Click Dialogue Component in its Details panel, type the Speaker Name and Body Text,
 * add Choices, and optionally link a door or light to a choice. The text shows by itself.
 *
 * For more control, add a UDialogueComponent to any actor instead.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableDialogue : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableDialogue();

	// ============================================
	// COMPONENTS
	// ============================================

	/** Dialogue component (auto-created, configure in Details panel) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialogue")
	UDialogueComponent* DialogueComp;

protected:
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;
};
