// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "InteractableBase.generated.h"

/**
 * Multicast delegate fired when an interactable's active state changes.
 * Useful for monitoring interactable state from external systems (e.g., SequenceGate).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractableStateChanged, bool, bNewActive);

/**
 * Base class for all interactable objects in the game.
 * Students should create Blueprint children of this class or its subclasses.
 *
 * Provides:
 * - Interaction interface (OnInteract, CanInteract)
 * - State management (Active/Inactive, Enabled/Disabled)
 * - Visual feedback hooks for highlight/outline effects
 * - Built-in audio (assign sounds in Details panel — no Blueprint wiring needed)
 * - Linking system for chaining interactables together
 */
UCLASS(Abstract, Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableBase : public AActor
{
	GENERATED_BODY()

public:
	AInteractableBase();

protected:
	virtual void BeginPlay() override;

public:
	// ============================================
	// INTERACTION INTERFACE
	// ============================================

	/**
	 * Called when a player interacts with this object.
	 * Override in Blueprint to define behavior.
	 * @param InteractingActor - The actor that triggered the interaction (usually the player)
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void OnInteract(AActor* InteractingActor);
	virtual void OnInteract_Implementation(AActor* InteractingActor);

	/**
	 * Check if this object can currently be interacted with.
	 * Override in Blueprint to add custom conditions.
	 * @param InteractingActor - The actor attempting to interact
	 * @return True if interaction is allowed
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(AActor* InteractingActor) const;
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const;

	/**
	 * Called when an interaction attempt is blocked (CanInteract returned false).
	 * Plays BlockedSound automatically. Override for additional blocked behavior.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void OnInteractBlocked(AActor* InteractingActor);
	virtual void OnInteractBlocked_Implementation(AActor* InteractingActor);

	// ============================================
	// STATE MANAGEMENT
	// ============================================

	/** Is this interactable currently in its "active" state (e.g., lever pulled, button pressed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State", meta = (ExposeOnSpawn = true))
	bool bIsActive = false;

	/** Can this interactable be used? Set to false to disable temporarily */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State", meta = (ExposeOnSpawn = true))
	bool bIsEnabled = true;

	/** Can this interactable be used multiple times? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bIsReusable = true;

	/** Has this interactable been used? (Only relevant if bIsReusable is false) */
	UPROPERTY(BlueprintReadOnly, Category = "State")
	bool bHasBeenUsed = false;

	/**
	 * Called when the active state changes.
	 * Override in Blueprint for state change responses.
	 * @param bNewActive - The new active state
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "State")
	void OnStateChanged(bool bNewActive);
	virtual void OnStateChanged_Implementation(bool bNewActive);

	/** Set the active state and trigger OnStateChanged */
	UFUNCTION(BlueprintCallable, Category = "State")
	void SetActive(bool bNewActive);

	/** Toggle the active state */
	UFUNCTION(BlueprintCallable, Category = "State")
	void ToggleActive();

	/**
	 * Multicast delegate broadcast when active state changes.
	 * Bind to this from other actors to monitor state changes without linking.
	 */
	UPROPERTY(BlueprintAssignable, Category = "State")
	FOnInteractableStateChanged OnActiveStateChanged;

	// ============================================
	// AUDIO
	// ============================================

	/** Audio component for interaction sounds (auto-created, no setup needed) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio")
	UAudioComponent* AudioComponent;

	/** Sound played on successful interaction */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	USoundBase* InteractSound;

	/** Sound played when interaction is blocked (CanInteract fails) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	USoundBase* BlockedSound;

	/** Sound played when state changes to Active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	USoundBase* ActivateSound;

	/** Sound played when state changes to Inactive */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	USoundBase* DeactivateSound;

	/** Play a sound on this interactable's audio component. Safe to call with nullptr. */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayInteractableSound(USoundBase* Sound);

	// ============================================
	// VISUAL FEEDBACK
	// ============================================

	/**
	 * Called when player looks at or gets near this interactable.
	 * Use for highlight/outline effects.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Visual")
	void OnFocused(AActor* InteractingActor);
	virtual void OnFocused_Implementation(AActor* InteractingActor);

	/**
	 * Called when player looks away or moves away from this interactable.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Visual")
	void OnUnfocused(AActor* InteractingActor);
	virtual void OnUnfocused_Implementation(AActor* InteractingActor);

	// ============================================
	// UI / PROMPTS
	// ============================================

	/** Text shown to player when they can interact (e.g., "Press E to Pull Lever") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	FText InteractionPrompt = FText::FromString("Interact");

	/** Optional icon/texture for UI display */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	UTexture2D* InteractionIcon = nullptr;

	// ============================================
	// LINKED INTERACTABLES (Master/Slave)
	// ============================================

	/**
	 * List of interactables that will mirror this one's active state.
	 * When this interactable's state changes, all linked interactables will match.
	 * Useful for: multiple torches lighting together, synchronized switches, etc.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Linking")
	TArray<AInteractableBase*> LinkedInteractables;

	/**
	 * Should linked interactables receive interaction events when this one changes state?
	 * If true: each linked interactable's OnInteract is called, so it runs its own logic
	 *          (a linked door opens or closes, a linked trap arms or disarms, a locked door checks for a key).
	 * If false: linked interactables only copy this one's active state (default, simpler).
	 *
	 * Note: links do not chain. If A links B and B links C, changing A updates B but not C.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Linking")
	bool bPropagateInteractionToLinked = false;

	/** Propagate state change to all linked interactables */
	UFUNCTION(BlueprintCallable, Category = "Linking")
	void SyncLinkedInteractables();

	/** Called when this interactable's state was changed by a master interactable */
	UFUNCTION(BlueprintImplementableEvent, Category = "Linking")
	void OnLinkedStateChanged(AInteractableBase* Master, bool bNewActive);

	/**
	 * Record who last interacted with this object.
	 * Called automatically by the interaction system. Passed on to linked interactables
	 * when bPropagateInteractionToLinked is true. Not needed in Blueprint.
	 */
	void SetLastInteractor(AActor* InteractingActor) { LastInteractor = InteractingActor; }

	/** Forget which master last drove this interactable. Called when the player interacts with it directly. */
	void ClearLinkMaster() { LinkMaster = nullptr; }

protected:
	/** Who last interacted with this object (may be empty, e.g. when a trigger volume changed its state) */
	TWeakObjectPtr<AActor> LastInteractor;

	/** Internal flag to prevent infinite recursion when syncing linked interactables */
	bool bIsSyncingLinked = false;

	/**
	 * The interactable whose propagated interaction most recently drove this one.
	 * When this one finishes changing state it doesn't propagate back to that master, which is
	 * already in the new state. Needed for interactables that change state later (a door finishes
	 * opening after its animation), when bIsSyncingLinked has long been cleared. Without it, two
	 * interactables linked to each other with bPropagateInteractionToLinked would toggle each
	 * other forever. Cleared after this one's next state change, or when the player interacts directly.
	 */
	TWeakObjectPtr<AInteractableBase> LinkMaster;

	/**
	 * Whether SyncLinkedInteractables should drive this linked interactable. Subclasses can opt
	 * some links out and handle them their own way (an encounter seals its doors instead of
	 * opening them). Default: every link is synced.
	 */
	virtual bool ShouldSyncLinked(const AInteractableBase* Linked) const { return true; }

	/**
	 * C++ side of a state change. Runs just before the OnStateChanged Blueprint event, from SetActive
	 * and when a linked master changes this interactable. Built-in behavior that must keep working
	 * goes here (a door opening when it's turned on), so a Blueprint that overrides OnStateChanged
	 * without calling the parent can't switch it off.
	 */
	virtual void NativeOnStateChanged(bool bNewActive) {}

	/** Component tag for parts this interactable moves by itself (a lever's handle, a button's cap, a trap's spikes) */
	static const FName MovingPartTag;

	/**
	 * Find the components tagged "Moving" and remember where the Blueprint placed them.
	 * Safe to call again: the first call wins, so a part that has already moved keeps its real rest pose.
	 */
	void FindMovingParts();

	/** Does this interactable have parts it should move by itself? */
	bool HasMovingParts() const { return MovingParts.Num() > 0; }

	/** Pose the moving parts relative to where they were placed. Offset is in cm along the part's own axes. */
	void PoseMovingParts(const FVector& Offset, const FRotator& Rotation = FRotator::ZeroRotator);

private:
	struct FMovingPart
	{
		TWeakObjectPtr<USceneComponent> Component;
		FVector RestLocation = FVector::ZeroVector;
		FQuat RestRotation = FQuat::Identity;
	};
	TArray<FMovingPart> MovingParts;
};
