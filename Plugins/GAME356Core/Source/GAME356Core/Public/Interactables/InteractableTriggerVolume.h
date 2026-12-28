// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "Components/BoxComponent.h"
#include "InteractableTriggerVolume.generated.h"

/**
 * How the trigger volume responds to overlap events.
 */
UENUM(BlueprintType)
enum class ETriggerActivation : uint8
{
	/** Activates on enter (after ActivationDelay), deactivates when the last pawn leaves. Entering commits:
	 *  if the pawn leaves before the delay ends, the volume still turns on, stays on for MinimumOnTime,
	 *  then turns back off. */
	OnEnterExit UMETA(DisplayName = "Enter / Exit"),

	/** Activates on enter, stays active forever */
	OnEnterOnce UMETA(DisplayName = "Enter Once (Permanent)"),

	/** Toggles active state each time a pawn enters */
	ToggleOnEnter UMETA(DisplayName = "Toggle On Enter"),

	/** Active only while a pawn is inside. With an ActivationDelay, the pawn must stay inside for the whole
	 *  delay; leaving early cancels it. Deactivates when the last pawn leaves. */
	WhileInside UMETA(DisplayName = "While Inside Only")
};

/**
 * A trigger volume that activates when a player enters.
 * Links to the interactable system — add doors, lights, traps, etc. to
 * LinkedInteractables and they will respond when the player walks through.
 *
 * This is the fundamental building block for quest flow:
 * "Player enters room → something happens"
 *
 * Students: Drag into level, resize BoxExtent, pick ActivationMode,
 * add linked interactables. Zero Blueprint needed.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableTriggerVolume : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableTriggerVolume();

	// ============================================
	// CONFIGURATION
	// ============================================

	/** Box extent (half-size) of the trigger volume */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger|Shape")
	FVector BoxExtent = FVector(100.f, 100.f, 100.f);

	/** How the trigger responds to overlap events */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger|Config")
	ETriggerActivation ActivationMode = ETriggerActivation::OnEnterExit;

	/** Delay before activation fires (seconds). 0 = instant. With While Inside Only, the pawn must stay inside for the whole delay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger|Config", meta = (ClampMin = "0"))
	float ActivationDelay = 0.0f;

	/**
	 * Enter / Exit with an Activation Delay: if the pawn has already left when the delay ends, the
	 * volume stays on for this long (seconds) before turning back off, so linked doors and lights
	 * visibly react. 0 = on and straight back off. Someone walking in during this time keeps it on.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger|Config", meta = (ClampMin = "0"))
	float MinimumOnTime = 1.0f;

	/** Only trigger for actors with this tag. Leave empty (None) to trigger for any pawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger|Config")
	FName RequiredActorTag;

	/** Should the volume be visible in-game? (Debug visualization) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger|Debug")
	bool bShowVolumeInGame = false;

	// ============================================
	// EVENTS
	// ============================================

	/** Called when any valid actor enters the volume */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trigger|Events")
	void OnActorEnteredVolume(AActor* EnteringActor);

	/** Called when any valid actor exits the volume */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trigger|Events")
	void OnActorExitedVolume(AActor* ExitingActor);

	/** Called when the volume activates (state changes to active) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trigger|Events")
	void OnVolumeActivated(AActor* TriggeringActor);

	/** Called when the volume deactivates */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trigger|Events")
	void OnVolumeDeactivated();

protected:
	virtual void BeginPlay() override;

	/** The trigger collision box */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
	UBoxComponent* TriggerBox;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Override CanInteract to always return false — trigger volumes are not interactable by trace */
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;

private:
	FTimerHandle ActivationDelayHandle;
	TWeakObjectPtr<AActor> PendingActivator;

	UFUNCTION()
	void DelayedActivation();

	/** Enter / Exit turned on with nobody inside: MinimumOnTime is up, turn off unless someone came in */
	FTimerHandle EmptyOnTimeHandle;
	void EndEmptyOnTime();

	/** Track actors currently inside the volume */
	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> ActorsInVolume;

	/** Check if an actor passes the tag filter */
	bool PassesFilter(AActor* Actor) const;

	/** Has this volume already fired its one-shot? */
	bool bHasFiredOnce = false;
};
