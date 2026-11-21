// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "AI/EnemyAIControllerBase.h"
#include "AI/EnemyCharacterBase.h"
#include "AI/PatrolPath.h"
#include "Components/HealthComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

AEnemyAIControllerBase::AEnemyAIControllerBase()
{
	PrimaryActorTick.bCanEverTick = true;

	// Create perception component
	AIPerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception"));
	SetPerceptionComponent(*AIPerceptionComp);

	// Configure sight sense
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = SightRange;
	SightConfig->LoseSightRadius = LoseSightRange;
	SightConfig->PeripheralVisionAngleDegrees = PeripheralVisionAngle;
	SightConfig->SetMaxAge(5.0f);
	SightConfig->AutoSuccessRangeFromLastSeenLocation = -1.0f;

	// Detect all — enemies only care about neutrals (players)
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;

	AIPerceptionComp->ConfigureSense(*SightConfig);
	AIPerceptionComp->SetDominantSense(UAISense_Sight::StaticClass());
}

void AEnemyAIControllerBase::BeginPlay()
{
	Super::BeginPlay();

	// Update sight config with property values (may have been changed in Details)
	if (SightConfig)
	{
		SightConfig->SightRadius = SightRange;
		SightConfig->LoseSightRadius = LoseSightRange;
		SightConfig->PeripheralVisionAngleDegrees = PeripheralVisionAngle;
		AIPerceptionComp->ConfigureSense(*SightConfig);
	}

	// Bind perception update
	AIPerceptionComp->OnTargetPerceptionUpdated.AddDynamic(this, &AEnemyAIControllerBase::OnPerceptionUpdated);
}

void AEnemyAIControllerBase::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ControlledEnemy = Cast<AEnemyCharacterBase>(InPawn);

	if (ControlledEnemy)
	{
		// Start in patrol, wander, or idle
		if (ControlledEnemy->PatrolPath && ControlledEnemy->PatrolPath->GetNumPatrolPoints() > 0)
		{
			SetState(EEnemyAIState::Patrolling);
			SetMovementSpeed(ControlledEnemy->PatrolSpeed);
			MoveToPatrolPoint();
		}
		else if (ControlledEnemy->bWanderWhenIdle)
		{
			SetState(EEnemyAIState::Idle);
			SetMovementSpeed(ControlledEnemy->PatrolSpeed);
			StartWander();
		}
		else
		{
			SetState(EEnemyAIState::Idle);
		}
	}
}

void AEnemyAIControllerBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CurrentState != EEnemyAIState::Dead)
	{
		UpdateBehavior(DeltaTime);
	}
}

void AEnemyAIControllerBase::OnPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (CurrentState == EEnemyAIState::Dead || !Actor)
	{
		return;
	}

	// Only react to pawns that aren't enemies
	APawn* SensedPawn = Cast<APawn>(Actor);
	if (!SensedPawn || SensedPawn->IsA<AEnemyCharacterBase>())
	{
		return;
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		// Player detected
		CurrentTarget = Actor;
		OnPlayerDetected(Actor);

		if (ControlledEnemy)
		{
			SetMovementSpeed(ControlledEnemy->ChaseSpeed);
		}
		SetState(EEnemyAIState::Chasing);

		// Cancel any patrol/wander wait
		GetWorldTimerManager().ClearTimer(PatrolWaitHandle);
		GetWorldTimerManager().ClearTimer(WanderWaitHandle);
		bIsWaitingAtPatrol = false;
		bIsWaitingToWander = false;
	}
	else
	{
		// Player lost
		if (CurrentTarget == Actor)
		{
			OnPlayerLost(Actor);
			ReturnToPatrol();
		}
	}
}

void AEnemyAIControllerBase::UpdateBehavior(float DeltaTime)
{
	if (!ControlledEnemy)
	{
		return;
	}

	// Check if enemy died
	if (ControlledEnemy->HealthComp && ControlledEnemy->HealthComp->bIsDead)
	{
		SetState(EEnemyAIState::Dead);
		StopMovement();
		ClearFocus(EAIFocusPriority::Gameplay);
		return;
	}

	switch (CurrentState)
	{
	case EEnemyAIState::Idle:
		// Wander check: if we arrived at wander destination, wait then pick new one
		if (ControlledEnemy->bWanderWhenIdle && !bIsWaitingToWander)
		{
			if (GetPathFollowingComponent() &&
				GetPathFollowingComponent()->GetStatus() != EPathFollowingStatus::Moving)
			{
				// Arrived at wander point (or just standing) — wait then wander again
				bIsWaitingToWander = true;
				GetWorldTimerManager().SetTimer(
					WanderWaitHandle,
					this,
					&AEnemyAIControllerBase::OnWanderWaitFinished,
					ControlledEnemy->WanderWaitTime,
					false
				);
			}
		}
		break;

	case EEnemyAIState::Patrolling:
		// Check if we've arrived at the current waypoint
		if (!bIsWaitingAtPatrol && GetPathFollowingComponent() &&
			GetPathFollowingComponent()->GetStatus() != EPathFollowingStatus::Moving)
		{
			// Arrived at patrol point
			OnPatrolPointReached(CurrentPatrolIndex);

			bIsWaitingAtPatrol = true;
			GetWorldTimerManager().SetTimer(
				PatrolWaitHandle,
				this,
				&AEnemyAIControllerBase::OnPatrolWaitFinished,
				PatrolPointWaitTime,
				false
			);
		}
		break;

	case EEnemyAIState::Chasing:
		if (CurrentTarget)
		{
			// Always face the target while chasing
			SetFocus(CurrentTarget);

			if (ControlledEnemy->IsInAttackRange(CurrentTarget))
			{
				SetState(EEnemyAIState::Attacking);
				StopMovement();
			}
			else
			{
				ChaseTarget();
			}
		}
		else
		{
			ClearFocus(EAIFocusPriority::Gameplay);
			ReturnToPatrol();
		}
		break;

	case EEnemyAIState::Attacking:
		if (CurrentTarget)
		{
			// Always face the target while attacking
			SetFocus(CurrentTarget);

			if (!ControlledEnemy->IsInAttackRange(CurrentTarget))
			{
				// Target moved out of range — chase again
				SetState(EEnemyAIState::Chasing);
			}
			else
			{
				TryAttack();
			}
		}
		else
		{
			ClearFocus(EAIFocusPriority::Gameplay);
			ReturnToPatrol();
		}
		break;

	case EEnemyAIState::Dead:
		// No behavior
		break;
	}
}

void AEnemyAIControllerBase::SetState(EEnemyAIState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}

	EEnemyAIState OldState = CurrentState;
	CurrentState = NewState;
	OnStateChanged(OldState, NewState);
}

void AEnemyAIControllerBase::ReturnToPatrol()
{
	CurrentTarget = nullptr;
	ClearFocus(EAIFocusPriority::Gameplay);

	if (ControlledEnemy && ControlledEnemy->PatrolPath &&
		ControlledEnemy->PatrolPath->GetNumPatrolPoints() > 0)
	{
		SetMovementSpeed(ControlledEnemy->PatrolSpeed);
		SetState(EEnemyAIState::Patrolling);
		MoveToPatrolPoint();
	}
	else if (ControlledEnemy && ControlledEnemy->bWanderWhenIdle)
	{
		SetMovementSpeed(ControlledEnemy->PatrolSpeed);
		SetState(EEnemyAIState::Idle);
		StartWander();
	}
	else
	{
		SetState(EEnemyAIState::Idle);
	}
}

void AEnemyAIControllerBase::SetTarget(AActor* NewTarget)
{
	CurrentTarget = NewTarget;

	if (NewTarget)
	{
		if (ControlledEnemy)
		{
			SetMovementSpeed(ControlledEnemy->ChaseSpeed);
		}
		SetState(EEnemyAIState::Chasing);
	}
	else
	{
		ReturnToPatrol();
	}
}

void AEnemyAIControllerBase::MoveToPatrolPoint()
{
	if (!ControlledEnemy || !ControlledEnemy->PatrolPath)
	{
		return;
	}

	FVector Destination = ControlledEnemy->PatrolPath->GetPatrolPoint(CurrentPatrolIndex);
	EPathFollowingRequestResult::Type Result = MoveToLocation(Destination, AcceptanceRadius);

	if (Result == EPathFollowingRequestResult::Failed)
	{
		OnMoveFailed();
	}
}

void AEnemyAIControllerBase::ChaseTarget()
{
	if (!CurrentTarget)
	{
		return;
	}

	EPathFollowingRequestResult::Type Result = MoveToActor(CurrentTarget, AcceptanceRadius);

	if (Result == EPathFollowingRequestResult::Failed)
	{
		OnMoveFailed();
	}
}

void AEnemyAIControllerBase::TryAttack()
{
	if (ControlledEnemy)
	{
		ControlledEnemy->PerformMeleeAttack();
	}
}

void AEnemyAIControllerBase::StartWander()
{
	if (!ControlledEnemy || !ControlledEnemy->bWanderWhenIdle)
	{
		return;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys)
	{
		return;
	}

	FNavLocation WanderLocation;
	bool bFound = NavSys->GetRandomReachablePointInRadius(
		ControlledEnemy->GetSpawnOrigin(),
		ControlledEnemy->WanderRadius,
		WanderLocation
	);

	if (bFound)
	{
		bIsWaitingToWander = false;
		MoveToLocation(WanderLocation.Location, AcceptanceRadius);
	}
}

void AEnemyAIControllerBase::OnPatrolWaitFinished()
{
	bIsWaitingAtPatrol = false;

	if (CurrentState != EEnemyAIState::Patrolling || !ControlledEnemy || !ControlledEnemy->PatrolPath)
	{
		return;
	}

	// Advance to next waypoint
	CurrentPatrolIndex = ControlledEnemy->PatrolPath->AdvanceIndex(CurrentPatrolIndex, CurrentPatrolDirection);
	MoveToPatrolPoint();
}

void AEnemyAIControllerBase::OnWanderWaitFinished()
{
	bIsWaitingToWander = false;

	if (CurrentState != EEnemyAIState::Idle || !ControlledEnemy)
	{
		return;
	}

	StartWander();
}

void AEnemyAIControllerBase::SetMovementSpeed(float Speed)
{
	if (ControlledEnemy)
	{
		if (UCharacterMovementComponent* MoveComp = ControlledEnemy->GetCharacterMovement())
		{
			MoveComp->MaxWalkSpeed = Speed;
		}
	}
}
