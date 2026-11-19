// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/HealthComponent.h"
#include "AI/PatrolPath.h"
#include "EnemyCharacterBase.generated.h"

/**
 * Base class for all enemies in the combat system.
 *
 * Provides health (via HealthComponent), melee attack, movement speeds,
 * and patrol path reference. Works with EnemyAIControllerBase for behavior
 * and EncounterTrigger for spawning.
 *
 * Animation: Exposes Speed and bIsAttacking for Animation Blueprints.
 * Use "Get Owning Actor → Cast to EnemyCharacterBase → Get Speed/bIsAttacking"
 * in your ABP to drive blend spaces and state machines.
 *
 * Receives damage from UGameplayStatics::ApplyDamage(), which is the same
 * system InteractableTrap uses — so traps can damage enemies.
 *
 * Students: Create a Blueprint child of this class, assign a mesh and
 * Animation Blueprint, configure damage/speed in Details, and optionally
 * override the BlueprintImplementableEvents for custom behavior.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AEnemyCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacterBase();

	// ============================================
	// COMBAT PROPERTIES
	// ============================================

	/** Damage dealt per melee attack */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat", meta = (ClampMin = "0"))
	float MeleeDamage = 10.0f;

	/** Distance within which the enemy can hit a target */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat", meta = (ClampMin = "0"))
	float AttackRange = 150.0f;

	/** Minimum time between attacks (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat", meta = (ClampMin = "0.1"))
	float AttackCooldown = 2.0f;

	/** Optional montage to play during attack (set in your BP child) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	UAnimMontage* AttackMontage;

	// ============================================
	// MOVEMENT PROPERTIES
	// ============================================

	/** Walking speed when patrolling or wandering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Movement", meta = (ClampMin = "0"))
	float PatrolSpeed = 150.0f;

	/** Running speed when chasing the player */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Movement", meta = (ClampMin = "0"))
	float ChaseSpeed = 400.0f;

	// ============================================
	// WANDER (when no PatrolPath is assigned)
	// ============================================

	/** If true, the enemy wanders randomly when idle (no PatrolPath needed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Wander")
	bool bWanderWhenIdle = true;

	/** Radius around spawn point to wander within */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Wander", meta = (ClampMin = "100", EditCondition = "bWanderWhenIdle"))
	float WanderRadius = 500.0f;

	/** Seconds to wait at each wander destination before picking a new one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Wander", meta = (ClampMin = "0.5", EditCondition = "bWanderWhenIdle"))
	float WanderWaitTime = 3.0f;

	// ============================================
	// REFERENCES
	// ============================================

	/** Optional patrol path for this enemy (assign in Details panel) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Patrol")
	APatrolPath* PatrolPath;

	// ============================================
	// COMPONENTS
	// ============================================

	/** Health component (auto-created, configure in Details panel) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components")
	UHealthComponent* HealthComp;

	// ============================================
	// ANIMATION STATE (Read from Animation Blueprint)
	// ============================================

	/**
	 * Current movement speed (updated every tick).
	 * Use this in your Animation Blueprint to drive a blend space.
	 * 0 = idle, ~150 = walking/patrol, ~400 = running/chase.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Enemy|Animation")
	float Speed = 0.0f;

	/** Is the enemy currently performing an attack? Use in ABP for attack state. */
	UPROPERTY(BlueprintReadOnly, Category = "Enemy|Animation")
	bool bIsAttacking = false;

	/** Is this enemy dead? Use in ABP for death state. */
	UPROPERTY(BlueprintReadOnly, Category = "Enemy|Animation")
	bool bIsDead = false;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Start a melee attack — plays montage if set. Call DealMeleeDamage() from anim notify or timer. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void PerformMeleeAttack();

	/**
	 * Actually deal melee damage to nearby actors.
	 * Call this from an AnimNotify in your attack montage,
	 * or it will be called automatically by a timer if no montage is set.
	 */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void DealMeleeDamage();

	/** Check if a target is within melee attack range */
	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	bool IsInAttackRange(AActor* Target) const;

	/** Get the health component */
	UFUNCTION(BlueprintPure, Category = "Enemy|Components")
	UHealthComponent* GetHealthComponent() const { return HealthComp; }

	/** Get the spawn origin (used for wander radius) */
	UFUNCTION(BlueprintPure, Category = "Enemy|Wander")
	FVector GetSpawnOrigin() const { return SpawnOrigin; }

	// ============================================
	// EVENTS (Override in Blueprint)
	// ============================================

	/** Called when a melee attack begins */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Events")
	void OnAttackStarted();

	/** Called when a melee attack hits a target */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Events")
	void OnAttackHit(AActor* Victim, float DamageDealt);

	/** Called when a melee attack misses (no targets in range) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Events")
	void OnAttackMissed();

	/** Called when this enemy dies */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Events")
	void OnEnemyDeath();

	/** Called when this enemy takes damage */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Events")
	void OnEnemyDamaged(float Amount, AActor* DamageCauser);

	// ============================================
	// DAMAGE RECEPTION
	// ============================================

	/** Routes engine damage (from ApplyDamage) to HealthComponent */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Where this enemy started (used as wander center) */
	FVector SpawnOrigin;

private:
	/** Is the attack on cooldown? */
	bool bIsAttackOnCooldown = false;

	FTimerHandle AttackCooldownHandle;
	FTimerHandle DealDamageTimerHandle;

	UFUNCTION()
	void ResetAttackCooldown();

	UFUNCTION()
	void OnHealthCompDeath(AActor* DeadActor, AActor* Killer);
	UFUNCTION()
	void OnHealthCompDamaged(float Amount, float NewHealth, AActor* DamageCauser);
};
