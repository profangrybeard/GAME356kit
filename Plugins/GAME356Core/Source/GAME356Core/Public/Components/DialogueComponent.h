// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DialogueComponent.generated.h"

class AInteractableBase;

/**
 * A single dialogue choice the player can select.
 *
 * Students: Add entries to the Choices array in the Details panel.
 * Each choice can optionally require a flag to be visible,
 * set a flag when chosen, and/or activate a linked interactable.
 */
USTRUCT(BlueprintType)
struct FDialogueChoice
{
	GENERATED_BODY()

	/** Text shown to the player for this choice */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	FText ChoiceText;

	/** Optional: Flag tag required to show this choice (blank = always visible).
	 *  Checks the initiator's KeyInventoryComponent via HasKey(). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice|Conditions")
	FName RequiredFlag;

	/** Optional: Flag tag added to the initiator's KeyInventoryComponent when chosen.
	 *  Works with doors (RequiredKeyTag), pickups, and other dialogue RequiredFlags. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice|Consequences")
	FName FlagToSet;

	/** Optional: Interactable to activate (or deactivate) when this choice is selected */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice|Consequences")
	AInteractableBase* LinkedInteractable = nullptr;

	/** If true, deactivate the linked interactable instead of activating it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice|Consequences")
	bool bDeactivateLinked = false;
};

/**
 * Delegate broadcast when a dialogue choice is made.
 * External actors (SequenceGate, quest systems) can bind to this.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDialogueChoiceMade,
	UDialogueComponent*, DialogueComp,
	int32, ChoiceIndex,
	const FDialogueChoice&, Choice);

/**
 * Dialogue component for presenting text with player choices.
 *
 * Add to any actor — NPCs, books, signs, shrines, enemies.
 * Configure speaker name, body text, and choices in the Details panel.
 * Each choice can optionally set a flag, require a flag, or activate
 * a linked interactable.
 *
 * Flags use KeyInventoryComponent — "HasMetGuard" is stored the same
 * way as "IronKey". One system, no extra components needed.
 *
 * Students: Add this component to your Blueprint. Implement
 * OnDialogueOpened in your widget to display the UI.
 * Call SelectChoice(Index) from your UI button clicks.
 * Or use InteractableDialogue for a ready-made drag-and-drop actor.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356), meta=(BlueprintSpawnableComponent))
class GAME356CORE_API UDialogueComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDialogueComponent();

	// ============================================
	// CONTENT
	// ============================================

	/** Name shown as the speaker (NPC name, book title, sign header, etc.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Content", meta = (MultiLine = true))
	FText SpeakerName;

	/** The main text body shown to the player */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Content", meta = (MultiLine = true))
	FText BodyText;

	/** Optional portrait or illustration shown alongside the text */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Content")
	UTexture2D* Portrait = nullptr;

	/** Available choices — configure in Details panel */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Choices")
	TArray<FDialogueChoice> Choices;

	// ============================================
	// CONFIG
	// ============================================

	/** Disable player movement while dialogue is open */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Config")
	bool bDisableMovementDuringDialogue = true;

	/** Can this dialogue be triggered more than once? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Config")
	bool bIsRepeatable = true;

	// ============================================
	// RUNTIME STATE (Read-Only)
	// ============================================

	/** Is dialogue currently being displayed? */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue|State")
	bool bIsDialogueActive = false;

	/** Has this dialogue been completed at least once? */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue|State")
	bool bHasBeenCompleted = false;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Open the dialogue. Filters choices based on initiator's flags. */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void StartDialogue(AActor* Initiator);

	/** Close the dialogue without selecting a choice. */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void CancelDialogue();

	/** Select a choice by index (from the filtered list). Applies consequences and closes. */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void SelectChoice(int32 ChoiceIndex);

	/** Get only the choices the initiator is eligible to see (filtered by RequiredFlag). */
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	TArray<FDialogueChoice> GetAvailableChoices(AActor* Initiator) const;

	// ============================================
	// EVENTS (Override in Blueprint)
	// ============================================

	/**
	 * Fired when dialogue opens. Implement in Blueprint to display UI.
	 * The AvailableChoices array is pre-filtered — only eligible choices are included.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dialogue|Events")
	void OnDialogueOpened(const FText& InSpeakerName, const FText& InBodyText,
		UTexture2D* InPortrait, const TArray<FDialogueChoice>& AvailableChoices);

	/** Fired when a choice is selected. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dialogue|Events")
	void OnChoiceSelected(int32 ChoiceIndex, const FDialogueChoice& SelectedChoice);

	/** Fired when dialogue closes (after choice or cancel). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dialogue|Events")
	void OnDialogueClosed();

	// ============================================
	// DELEGATES (Bind from other actors)
	// ============================================

	/** Broadcast when a choice is made. External actors can bind to this. */
	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueChoiceMade OnDialogueChoiceMade;

private:
	/** The actor who initiated this dialogue */
	TWeakObjectPtr<AActor> CurrentInitiator;

	/** Cached filtered choices for the current dialogue session */
	TArray<FDialogueChoice> CurrentAvailableChoices;

	/** Internal: end the dialogue and restore movement */
	void EndDialogue();
};
