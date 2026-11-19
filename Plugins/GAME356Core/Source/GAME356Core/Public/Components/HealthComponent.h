// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

/**
 * Delegate broadcast when the owning actor dies.
 * Used by EncounterTrigger to monitor enemy deaths.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnActorDeath, AActor*, DeadActor, AActor*, Killer);

/**
 * Simple health component for any actor.
 * Add to enemies, destructibles, or the player character.
 *
 * Works with UGameplayStatics::ApplyDamage() — the same system
 * InteractableTrap already uses, so traps can damage enemies and vice versa.
 *
 * Students: Add this component in your Blueprint, configure MaxHealth in Details,
 * and bind to the OnDeath/OnDamaged events for custom responses.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356), meta=(BlueprintSpawnableComponent))
class GAME356CORE_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

protected:
	virtual void BeginPlay() override;

public:
	// ============================================
	// HEALTH PROPERTIES
	// ============================================

	/** Maximum health for this actor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (ClampMin = "1"))
	float MaxHealth = 100.0f;

	/** Current health (set to MaxHealth on BeginPlay) */
	UPROPERTY(BlueprintReadOnly, Category = "Health")
	float CurrentHealth = 100.0f;

	/** Is this actor dead? */
	UPROPERTY(BlueprintReadOnly, Category = "Health")
	bool bIsDead = false;

	/** If true, the owning actor is destroyed after death */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	bool bDestroyOnDeath = false;

	/** Seconds to wait before destroying the actor after death */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (EditCondition = "bDestroyOnDeath", ClampMin = "0"))
	float DestroyDelay = 3.0f;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Apply damage to this actor. Returns remaining health. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	float ApplyDamage(float Amount, AActor* DamageCauser);

	/** Heal this actor. Returns new health. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	float Heal(float Amount);

	/** Immediately kill this actor */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void Kill(AActor* Killer);

	/** Get health as a 0-1 percentage */
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

	/** Is this actor still alive? */
	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsAlive() const { return !bIsDead; }

	// ============================================
	// EVENTS (Override in Blueprint)
	// ============================================

	/** Called when damage is received */
	UFUNCTION(BlueprintImplementableEvent, Category = "Health|Events")
	void OnDamaged(float Amount, float NewHealth, AActor* DamageCauser);

	/** Called when healed */
	UFUNCTION(BlueprintImplementableEvent, Category = "Health|Events")
	void OnHealed(float Amount, float NewHealth);

	/** Called on death */
	UFUNCTION(BlueprintImplementableEvent, Category = "Health|Events")
	void OnDeath(AActor* Killer);

	/** Called on any health change */
	UFUNCTION(BlueprintImplementableEvent, Category = "Health|Events")
	void OnHealthChanged(float NewHealth, float NewMaxHealth);

	// ============================================
	// DELEGATES (Bind from other actors)
	// ============================================

	/** Broadcast when this actor dies. EncounterTrigger binds to this. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnActorDeath OnActorDied;

private:
	FTimerHandle DestroyTimerHandle;

	void HandleDeath(AActor* Killer);
	void DestroyOwner();
};
