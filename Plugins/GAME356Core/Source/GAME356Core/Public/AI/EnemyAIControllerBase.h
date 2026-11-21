// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "EnemyAIControllerBase.generated.h"

class AEnemyCharacterBase;

/**
 * Enemy AI states.
 */
UENUM(BlueprintType)
enum class EEnemyAIState : uint8
{
	Idle        UMETA(DisplayName = "Idle"),
	Patrolling  UMETA(DisplayName = "Patrolling"),
	Chasing     UMETA(DisplayName = "Chasing"),
	Attacking   UMETA(DisplayName = "Attacking"),
	Dead        UMETA(DisplayName = "Dead")
};

/**
 * AI controller for enemies. Handles perception, patrol, chase, and attack.
 *
 * Uses AI Perception (sight) to detect the player. When the player is seen,
 * the enemy chases them. When in attack range, the enemy attacks.
 * When the player is lost, the enemy returns to patrol.
 *
 * Requires a NavMeshBoundsVolume in the level for pathfinding to work.
 * Students: Place a NavMeshBoundsVolume that covers your playable area,
 * then press P to visualize the NavMesh (green = walkable).
 *
 * This controller is automatically assigned to EnemyCharacterBase.
 * To customize behavior, create a Blueprint child and override events.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AEnemyAIControllerBase : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIControllerBase();

	// ============================================
	// PERCEPTION PROPERTIES
	// ============================================

	/** How far the enemy can see */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Perception", meta = (ClampMin = "100"))
	float SightRange = 1500.0f;

	/** Distance at which the enemy loses sight of the player (should be >= SightRange) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Perception", meta = (ClampMin = "100"))
	float LoseSightRange = 2000.0f;

	/** Half-angle of the enemy's vision cone (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Perception", meta = (ClampMin = "10", ClampMax = "180"))
	float PeripheralVisionAngle = 60.0f;

	// ============================================
	// BEHAVIOR PROPERTIES
	// ============================================

	/** How close the enemy needs to get to a move target before it counts as "arrived" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Navigation", meta = (ClampMin = "10"))
	float AcceptanceRadius = 50.0f;

	/** Seconds to wait at each patrol point before moving on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Patrol", meta = (ClampMin = "0"))
	float PatrolPointWaitTime = 2.0f;

	// ============================================
	// RUNTIME STATE (Read-Only in Blueprint)
	// ============================================

	/** Current AI behavior state */
	UPROPERTY(BlueprintReadOnly, Category = "AI|State")
	EEnemyAIState CurrentState = EEnemyAIState::Idle;

	/** The actor this enemy is currently targeting (usually the player) */
	UPROPERTY(BlueprintReadOnly, Category = "AI|State")
	AActor* CurrentTarget = nullptr;

	/** Current patrol waypoint index */
	UPROPERTY(BlueprintReadOnly, Category = "AI|State")
	int32 CurrentPatrolIndex = 0;

	/** Which way this enemy is walking a ping-pong patrol path: 1 = forward, -1 = back */
	UPROPERTY(BlueprintReadOnly, Category = "AI|State")
	int32 CurrentPatrolDirection = 1;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Manually set the AI state */
	UFUNCTION(BlueprintCallable, Category = "AI|State")
	void SetState(EEnemyAIState NewState);

	/** Get the current AI state */
	UFUNCTION(BlueprintPure, Category = "AI|State")
	EEnemyAIState GetCurrentState() const { return CurrentState; }

	/** Force the enemy back to patrol (clears target) */
	UFUNCTION(BlueprintCallable, Category = "AI|State")
	void ReturnToPatrol();

	/** Manually set a chase target */
	UFUNCTION(BlueprintCallable, Category = "AI|State")
	void SetTarget(AActor* NewTarget);

	// ============================================
	// EVENTS (Override in Blueprint)
	// ============================================

	/** Called when the AI state changes */
	UFUNCTION(BlueprintImplementableEvent, Category = "AI|Events")
	void OnStateChanged(EEnemyAIState OldState, EEnemyAIState NewState);

	/** Called when the player is first detected */
	UFUNCTION(BlueprintImplementableEvent, Category = "AI|Events")
	void OnPlayerDetected(AActor* Player);

	/** Called when the player is lost from sight */
	UFUNCTION(BlueprintImplementableEvent, Category = "AI|Events")
	void OnPlayerLost(AActor* Player);

	/** Called when arriving at a patrol point */
	UFUNCTION(BlueprintImplementableEvent, Category = "AI|Events")
	void OnPatrolPointReached(int32 PointIndex);

	/** Called when a move request fails (pathfinding issue — student can debug) */
	UFUNCTION(BlueprintImplementableEvent, Category = "AI|Events")
	void OnMoveFailed();

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaTime) override;

	/** AI Perception component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI|Components")
	UAIPerceptionComponent* AIPerceptionComp;

	/** Sight sense configuration */
	UPROPERTY()
	UAISenseConfig_Sight* SightConfig;

private:
	/** Cached reference to the controlled enemy */
	UPROPERTY()
	AEnemyCharacterBase* ControlledEnemy = nullptr;

	FTimerHandle PatrolWaitHandle;
	FTimerHandle WanderWaitHandle;
	bool bIsWaitingAtPatrol = false;
	bool bIsWaitingToWander = false;

	UFUNCTION()
	void OnPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	void UpdateBehavior(float DeltaTime);
	void MoveToPatrolPoint();
	void ChaseTarget();
	void TryAttack();
	void StartWander();

	UFUNCTION()
	void OnPatrolWaitFinished();

	UFUNCTION()
	void OnWanderWaitFinished();

	void SetMovementSpeed(float Speed);
};
