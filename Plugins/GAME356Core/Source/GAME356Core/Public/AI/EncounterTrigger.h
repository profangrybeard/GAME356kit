// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "Components/BoxComponent.h"
#include "AI/EnemyCharacterBase.h"
#include "Interactables/InteractableDoor.h"
#include "EncounterTrigger.generated.h"

/**
 * Encounter trigger — the main tool for placing combat encounters.
 *
 * Extends InteractableBase, so it plugs into the linking system.
 * "Player enters area → enemies spawn → kill them all → door unlocks."
 *
 * How linking works:
 * - Linked DOORS are handled by the two door settings below: Seal Linked Doors closes and bars them
 *   while the fight is on and puts their lock back when it's cleared; Open Linked Doors On Clear
 *   swings them open at the end.
 * - Everything else linked (lights, traps...) turns ON when the encounter starts and OFF when it's
 *   cleared (bActivateLinkedOnStart / bDeactivateLinkedOnClear).
 *
 * Students: Place in level → set EnemyClass (your BP child of EnemyCharacterBase) →
 * set EnemyCount → position SpawnPoint children → add doors to LinkedInteractables. Done.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AEncounterTrigger : public AInteractableBase
{
	GENERATED_BODY()

public:
	AEncounterTrigger();

	// ============================================
	// ENCOUNTER CONFIGURATION
	// ============================================

	/** The enemy Blueprint class to spawn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TSubclassOf<AEnemyCharacterBase> EnemyClass;

	/** Number of enemies to spawn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "1"))
	int32 EnemyCount = 3;

	/**
	 * Where enemies appear. Leave empty to use the Scene Components you add to this actor, in name order
	 * (Point1, Point2...). With none, enemies appear at the actor itself.
	 * Enemies are assigned to spawn points round-robin.
	 * If there are fewer spawn points than enemies, they cycle.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TArray<USceneComponent*> SpawnPoints;

	/** If true, the encounter starts when a player enters the trigger volume */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Trigger")
	bool bActivateOnOverlap = true;

	/** Half-size of the trigger volume */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Trigger", meta = (EditCondition = "bActivateOnOverlap"))
	FVector TriggerExtent = FVector(200.0f, 200.0f, 200.0f);

	/**
	 * Close and bar linked doors when the encounter starts, and put each door's lock back the way it
	 * was when it's cleared. If the player is standing in a doorway, that door bars at once and closes
	 * as soon as the doorway is clear.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Linking")
	bool bSealLinkedDoors = true;

	/** Open linked doors when the encounter is cleared ("kill everything, then the gate opens") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Linking")
	bool bOpenLinkedDoorsOnClear = false;

	/** If true, linked interactables that aren't doors turn on when the encounter starts (e.g., torches light) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Linking")
	bool bActivateLinkedOnStart = true;

	/** If true, linked interactables that aren't doors turn off when the encounter is cleared */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Linking")
	bool bDeactivateLinkedOnClear = true;

	// ============================================
	// RUNTIME STATE (Read-Only)
	// ============================================

	/** Is an encounter currently in progress? */
	UPROPERTY(BlueprintReadOnly, Category = "Encounter|State")
	bool bEncounterActive = false;

	/** Has the player won this fight? */
	UPROPERTY(BlueprintReadOnly, Category = "Encounter|State")
	bool bHasBeenCleared = false;

	/** How many enemies are still alive */
	UPROPERTY(BlueprintReadOnly, Category = "Encounter|State")
	int32 EnemiesRemaining = 0;

	/** All currently spawned enemies */
	UPROPERTY(BlueprintReadOnly, Category = "Encounter|State")
	TArray<AEnemyCharacterBase*> SpawnedEnemies;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Manually start the encounter (also called by overlap trigger) */
	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void StartEncounter();

	/** Get the number of enemies still alive */
	UFUNCTION(BlueprintPure, Category = "Encounter")
	int32 GetEnemiesRemaining() const { return EnemiesRemaining; }

	// ============================================
	// EVENTS (Override in Blueprint)
	// ============================================

	/** Called when the encounter begins */
	UFUNCTION(BlueprintImplementableEvent, Category = "Encounter|Events")
	void OnEncounterStarted();

	/** Called when each enemy is spawned */
	UFUNCTION(BlueprintImplementableEvent, Category = "Encounter|Events")
	void OnEnemySpawned(AEnemyCharacterBase* Enemy);

	/** Called when an enemy is killed, or removed from the world some other way (falling out of the world, Destroy()) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Encounter|Events")
	void OnEnemyKilled(AEnemyCharacterBase* Enemy, int32 Remaining);

	/** Called when all enemies are dead */
	UFUNCTION(BlueprintImplementableEvent, Category = "Encounter|Events")
	void OnEncounterCleared();

protected:
	virtual void BeginPlay() override;
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;

	/** Doors are handled by Seal Linked Doors / Open Linked Doors On Clear, not by on/off linking */
	virtual bool ShouldSyncLinked(const AInteractableBase* Linked) const override;

	/** Trigger volume for overlap activation */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Encounter")
	UBoxComponent* TriggerBox;

	UFUNCTION()
	void OnTriggerOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

private:
	void SpawnEnemies();

	/** Close and bar linked doors, remembering their lock types */
	void SealLinkedDoors();

	/** Restore sealed doors' lock types and open doors if configured */
	void ReleaseLinkedDoors();

	/** Lock types of the doors this encounter sealed, restored on clear */
	TMap<TWeakObjectPtr<AInteractableDoor>, EDoorLockType> SealedDoorLockTypes;

	/** Ends the encounter: unlocks linked interactables (if configured), fires OnEncounterCleared, plays the clear sound */
	void ClearEncounter();

	UFUNCTION()
	void OnSpawnedEnemyDied(AActor* DeadActor, AActor* Killer);

	/** An enemy removed from the world without dying (fell out of the world, Destroy() in Blueprint) still counts as gone */
	UFUNCTION()
	void OnSpawnedEnemyDestroyed(AActor* DestroyedActor);

	/** Counts one enemy as gone, once, however it left. Clears the encounter when none are left. */
	void HandleEnemyGone(AActor* Enemy);

	/** Enemies already counted as gone, so dying and then being destroyed only counts once */
	TSet<TWeakObjectPtr<AActor>> GoneEnemies;
};
