// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "AI/EnemyCharacterBase.h"
#include "AI/EnemyAIControllerBase.h"
#include "TimerManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

AEnemyCharacterBase::AEnemyCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	// Create health component
	HealthComp = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComp"));

	// Configure movement for NavMesh-based AI
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bUseControllerDesiredRotation = true;
		MoveComp->bOrientRotationToMovement = true;
		MoveComp->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
		MoveComp->MaxWalkSpeed = PatrolSpeed;
	}

	// Don't use controller rotation directly — let movement component handle it
	bUseControllerRotationYaw = false;

	// AI auto-possess when spawned, using our custom controller
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AEnemyAIControllerBase::StaticClass();
}

void AEnemyCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// Remember where we started (for wander radius)
	SpawnOrigin = GetActorLocation();

	// Bind to health component death event
	if (HealthComp)
	{
		HealthComp->OnActorDied.AddDynamic(this, &AEnemyCharacterBase::OnHealthCompDeath);
	}
}

void AEnemyCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Update animation-facing speed value
	Speed = GetVelocity().Size();
}

void AEnemyCharacterBase::PerformMeleeAttack()
{
	if (bIsAttackOnCooldown)
	{
		return;
	}

	if (HealthComp && HealthComp->bIsDead)
	{
		return;
	}

	bIsAttackOnCooldown = true;
	bIsAttacking = true;
	OnAttackStarted();

	if (AttackMontage)
	{
		float MontageLength = PlayAnimMontage(AttackMontage);
		float DamageTime = FMath::Max(MontageLength * 0.4f, 0.1f);

		// Deal damage partway through the montage (override with AnimNotify for precision)
		GetWorldTimerManager().SetTimer(
			DealDamageTimerHandle,
			this,
			&AEnemyCharacterBase::DealMeleeDamage,
			DamageTime,
			false
		);

		// Clear bIsAttacking when montage finishes
		FTimerHandle AttackAnimHandle;
		GetWorldTimerManager().SetTimer(
			AttackAnimHandle,
			[this]() { bIsAttacking = false; },
			FMath::Max(MontageLength, 0.1f),
			false
		);
	}
	else
	{
		// No montage — deal damage immediately
		DealMeleeDamage();

		// Clear attack flag after the "swing"
		FTimerHandle AttackAnimHandle;
		GetWorldTimerManager().SetTimer(
			AttackAnimHandle,
			[this]() { bIsAttacking = false; },
			0.5f,
			false
		);
	}

	// Start cooldown
	GetWorldTimerManager().SetTimer(
		AttackCooldownHandle,
		this,
		&AEnemyCharacterBase::ResetAttackCooldown,
		AttackCooldown,
		false
	);
}

void AEnemyCharacterBase::DealMeleeDamage()
{
	if (HealthComp && HealthComp->bIsDead)
	{
		return;
	}

	// Get the AI controller's current target
	AActor* Target = nullptr;
	if (AEnemyAIControllerBase* AICtrl = Cast<AEnemyAIControllerBase>(GetController()))
	{
		Target = AICtrl->CurrentTarget;
	}

	// Distance check against the known target
	if (Target && IsInAttackRange(Target))
	{
		UGameplayStatics::ApplyDamage(
			Target,
			MeleeDamage,
			GetController(),
			this,
			UDamageType::StaticClass()
		);
		OnAttackHit(Target, MeleeDamage);
	}
	else
	{
		OnAttackMissed();
	}
}

bool AEnemyCharacterBase::IsInAttackRange(AActor* Target) const
{
	if (!Target)
	{
		return false;
	}
	return FVector::Dist(GetActorLocation(), Target->GetActorLocation()) <= AttackRange;
}

float AEnemyCharacterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	const bool bWasAlive = HealthComp && !HealthComp->bIsDead;
	const float HealthBefore = HealthComp ? HealthComp->CurrentHealth : 0.0f;

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (bWasAlive)
	{
		// Super runs the Blueprint's Event Any Damage. If that already passed the hit on to the Health
		// component (BP_CombatCharacter does), don't take it off twice.
		if (HealthComp->CurrentHealth == HealthBefore)
		{
			HealthComp->ApplyDamage(ActualDamage, DamageCauser);
		}
		OnEnemyDamaged(ActualDamage, DamageCauser);
	}

	return ActualDamage;
}

void AEnemyCharacterBase::ResetAttackCooldown()
{
	bIsAttackOnCooldown = false;
}

void AEnemyCharacterBase::OnHealthCompDeath(AActor* DeadActor, AActor* Killer)
{
	bIsDead = true;
	bIsAttacking = false;
	OnEnemyDeath();

	// Clear all attack timers
	GetWorldTimerManager().ClearTimer(AttackCooldownHandle);
	GetWorldTimerManager().ClearTimer(DealDamageTimerHandle);

	// Stop all movement and disable movement component
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
		MoveComp->SetComponentTickEnabled(false);
	}

	// Detach controller — stops all AI processing
	DetachFromControllerPendingDestroy();

	// Disable capsule collision so dead enemy doesn't block
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Enable ragdoll on the skeletal mesh
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
		MeshComp->SetSimulatePhysics(true);
		MeshComp->SetAllBodiesSimulatePhysics(true);
		MeshComp->WakeAllRigidBodies();
		MeshComp->bBlendPhysics = true;
	}

	// Stop ticking this actor — no longer needs updates
	SetActorTickEnabled(false);

	// Destroy after delay if configured (HealthComponent handles this via bDestroyOnDeath)
}

void AEnemyCharacterBase::OnHealthCompDamaged(float Amount, float NewHealth, AActor* DamageCauser)
{
	// Handled via OnEnemyDamaged in TakeDamage
}
