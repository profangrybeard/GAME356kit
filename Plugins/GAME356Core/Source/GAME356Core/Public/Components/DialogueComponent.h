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

/** Broadcast when a dialogue opens or closes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueOpenChanged, UDialogueComponent*, DialogueComp);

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
 * Students: the text and choices show on screen by themselves. To use it
 * on your own actor, add this component and call StartDialogue. Or place
 * BP_TalkingNPC, which is ready to use.
 *
 * To make your own UI, untick Show Built In Panel. Bind OnDialogueStarted and
 * OnDialogueEnded, and call SelectChoice or CancelDialogue from your buttons.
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

	/** Show the text and choices on screen. Untick only if you are making your own UI. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Config")
	bool bShowBuiltInPanel = true;

	/** Close the dialogue when the player takes damage, so they can defend themselves */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Config")
	bool bCloseWhenHurt = true;

	/** Hold the player still while dialogue is open. The built-in panel takes the mouse and keyboard either way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Config")
	bool bDisableMovementDuringDialogue = true;

	/** Can this dialogue be triggered more than once? If not, it closes for good once the player picks a choice, or reads it when it has no choices. */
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

	/** Close a dialogue that has no choices to pick. This is what the Continue button does. */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void ContinueDialogue();

	/** Has it been completed, with Is Repeatable off? */
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool IsFinished() const;

	/** Get only the choices the initiator is eligible to see (filtered by RequiredFlag). */
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	TArray<FDialogueChoice> GetAvailableChoices(AActor* Initiator) const;

	// ============================================
	// EVENTS (Override in Blueprint)
	// ============================================

	/**
	 * Fired when dialogue opens. The built-in panel already shows it; use this for extras or your own UI.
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

	/** Broadcast when the dialogue opens */
	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueOpenChanged OnDialogueStarted;

	/** Broadcast when the dialogue closes, after a choice or without one */
	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueOpenChanged OnDialogueEnded;

	/** Broadcast when a choice is made. External actors can bind to this. */
	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueChoiceMade OnDialogueChoiceMade;

	/** Did the last conversation end with a choice (or Continue), rather than the player leaving? */
	bool WasLastTalkFinished() const { return bLastTalkFinished; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** The actor who initiated this dialogue */
	TWeakObjectPtr<AActor> CurrentInitiator;

	/** Cached filtered choices for the current dialogue session */
	TArray<FDialogueChoice> CurrentAvailableChoices;

	/** Internal: end the dialogue and restore movement */
	bool bLastTalkFinished = false;

	void EndDialogue();
};
