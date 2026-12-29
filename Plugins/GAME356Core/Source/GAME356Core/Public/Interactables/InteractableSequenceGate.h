// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "InteractableSequenceGate.generated.h"

/**
 * How the gate evaluates its required interactables.
 */
UENUM(BlueprintType)
enum class ESequenceMode : uint8
{
	/** All required interactables must be active (any order) */
	AllActive UMETA(DisplayName = "All Active (Any Order)"),

	/** Required interactables must be activated in exact array order */
	OrderedSequence UMETA(DisplayName = "Ordered Sequence"),

	/** At least MinimumRequired of the required interactables must be active */
	MinimumCount UMETA(DisplayName = "Minimum Count")
};

/**
 * A gate that activates when a set of required interactables meet a condition.
 * The fundamental puzzle building block: "Do A, B, C to unlock D."
 *
 * Students: Place gate, drag required interactables (levers, buttons, etc.) into
 * RequiredInteractables array, pick a SequenceMode, then add the reward (door, etc.)
 * to LinkedInteractables. Zero Blueprint needed.
 *
 * The gate monitors its required interactables via the OnActiveStateChanged delegate
 * and automatically activates when conditions are met.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableSequenceGate : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableSequenceGate();

	// ============================================
	// CONFIGURATION
	// ============================================

	/** Interactables that must be activated to satisfy this gate */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sequence")
	TArray<AInteractableBase*> RequiredInteractables;

	/** How the requirements are evaluated */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sequence")
	ESequenceMode SequenceMode = ESequenceMode::AllActive;

	/** For MinimumCount mode: how many must be active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sequence", meta = (EditCondition = "SequenceMode == ESequenceMode::MinimumCount", ClampMin = "1"))
	int32 MinimumRequired = 1;

	/**
	 * Should the gate reset if a required interactable deactivates?
	 * In OrderedSequence, momentary buttons popping up and trigger volumes being left don't count.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sequence")
	bool bResetOnDeactivation = true;

	/** For OrderedSequence: should wrong-order activation reset all progress? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sequence", meta = (EditCondition = "SequenceMode == ESequenceMode::OrderedSequence"))
	bool bResetOnWrongOrder = true;

	/**
	 * For OrderedSequence: when the sequence resets, also turn its inputs back off (levers drop back down),
	 * so the player can start again from step 1. Momentary buttons and trigger volumes turn off by themselves.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sequence", meta = (EditCondition = "SequenceMode == ESequenceMode::OrderedSequence"))
	bool bResetInputs = true;

	/** For OrderedSequence: seconds before the inputs turn back off after a reset. Inputs used during this time don't count. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sequence", meta = (EditCondition = "SequenceMode == ESequenceMode::OrderedSequence && bResetInputs", ClampMin = "0"))
	float InputResetDelay = 0.75f;

	// ============================================
	// RUNTIME STATE
	// ============================================

	/** How many of the required interactables are currently active */
	UPROPERTY(BlueprintReadOnly, Category = "Sequence|State")
	int32 CurrentActiveCount = 0;

	/** Current position in the ordered sequence (0-based) */
	UPROPERTY(BlueprintReadOnly, Category = "Sequence|State")
	int32 CurrentSequenceIndex = 0;

	/** Is the gate currently satisfied/unlocked? */
	UPROPERTY(BlueprintReadOnly, Category = "Sequence|State")
	bool bIsGateSatisfied = false;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Manually check if gate conditions are satisfied */
	UFUNCTION(BlueprintCallable, Category = "Sequence")
	bool CheckGateCondition();

	/** Reset all progress. In OrderedSequence mode this also turns the inputs back off (see bResetInputs). */
	UFUNCTION(BlueprintCallable, Category = "Sequence")
	void ResetSequence();

	// ============================================
	// EVENTS
	// ============================================

	/** Called when the gate becomes satisfied (all conditions met) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sequence|Events")
	void OnGateSatisfied();

	/** Called when the gate becomes unsatisfied (conditions no longer met) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sequence|Events")
	void OnGateUnsatisfied();

	/** Called when progress changes. Useful for UI feedback (e.g., "2 of 3 levers pulled"). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sequence|Events")
	void OnSequenceProgress(int32 ActiveCount, int32 TotalRequired);

	/** Called when wrong-order activation occurs (OrderedSequence mode only) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sequence|Events")
	void OnWrongSequenceOrder(AInteractableBase* WrongInteractable);

	/** Called when sequence is reset */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sequence|Events")
	void OnSequenceReset();

protected:
	virtual void BeginPlay() override;

	/** Trigger volumes and sequence gates are not directly interactable */
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;

private:
	/** Called when any watched interactable changes state */
	UFUNCTION()
	void OnWatchedInteractableStateChanged(bool bNewActive);

	/** Bind to state changes on all required interactables */
	void BindToRequiredInteractables();

	/** Evaluate the current state of all requirements */
	void EvaluateGateCondition();

	/** Refresh ActiveInputs and list the inputs that turned on since the last check */
	void UpdateActiveInputs(TArray<AInteractableBase*>& OutNewlyActivated);

	/** Remember which inputs start on, so they don't count as steps */
	void RecordStartingInputs();

	/** One tick after BeginPlay: solve the gate if its inputs already start on (not in OrderedSequence) */
	void CheckStartingState();

	/** OrderedSequence: an input just turned on. Advance, or handle the wrong order. */
	void HandleOrderedActivation(AInteractableBase* Activated);

	/** OrderedSequence: turn the inputs back off after InputResetDelay, if any need it */
	void ScheduleInputReset();
	void ResetInputs();
	bool NeedsInputReset(const AInteractableBase* Input) const;

	/** Momentary buttons pop back up and Enter / Exit or While Inside volumes turn off when left, all by themselves */
	static bool TurnsItselfOff(const AInteractableBase* Input);

	/** Inputs that were on at the last check */
	TSet<TWeakObjectPtr<AInteractableBase>> ActiveInputs;

	/** Last known state of each RequiredInteractables slot, kept after its input is destroyed */
	TArray<bool> InputWasActive;

	FTimerHandle InputResetTimerHandle;
};
