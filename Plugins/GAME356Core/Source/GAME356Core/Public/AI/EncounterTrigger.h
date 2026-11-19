// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "Components/BoxComponent.h"
#include "AI/EnemyCharacterBase.h"
#include "EncounterTrigger.generated.h"

/**
 * Encounter trigger — the main tool for placing combat encounters.
 *
 * Extends InteractableBase, so it plugs into the linking system.
 * "Player enters area → enemies spawn → kill them all → door unlocks."
 *
 * How linking works:
 * - When the encounter STARTS, SetActive(true) fires → linked interactables activate
 *   (e.g., doors lock via OnLinkedStateChanged)
 * - When the encounter is CLEARED, SetActive(false) fires → linked interactables deactivate
 *   (e.g., doors unlock)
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
	 * Spawn point components (add child Scene Components in the editor).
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

	/** If true, linked interactables activate when the encounter starts (e.g., lock doors) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Linking")
	bool bActivateLinkedOnStart = true;

	/** If true, linked interactables deactivate when the encounter is cleared (e.g., unlock doors) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Linking")
	bool bDeactivateLinkedOnClear = true;

	// ============================================
	// RUNTIME STATE (Read-Only)
	// ============================================

	/** Is an encounter currently in progress? */
	UPROPERTY(BlueprintReadOnly, Category = "Encounter|State")
	bool bEncounterActive = false;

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

	/** Called when an enemy is killed */
	UFUNCTION(BlueprintImplementableEvent, Category = "Encounter|Events")
	void OnEnemyKilled(AEnemyCharacterBase* Enemy, int32 Remaining);

	/** Called when all enemies are dead */
	UFUNCTION(BlueprintImplementableEvent, Category = "Encounter|Events")
	void OnEncounterCleared();

protected:
	virtual void BeginPlay() override;
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;

	/** Trigger volume for overlap activation */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Encounter")
	UBoxComponent* TriggerBox;

	UFUNCTION()
	void OnTriggerOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

private:
	void SpawnEnemies();

	/** Ends the encounter: unlocks linked interactables (if configured), fires OnEncounterCleared, plays the clear sound */
	void ClearEncounter();

	UFUNCTION()
	void OnSpawnedEnemyDied(AActor* DeadActor, AActor* Killer);
};
