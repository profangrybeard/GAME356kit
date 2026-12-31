// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "PlayerCharacterBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

APlayerCharacterBase::APlayerCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	// Create components
	KeyInventoryComp = CreateDefaultSubobject<UKeyInventoryComponent>(TEXT("KeyInventoryComp"));
	HealthComp = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComp"));
	InventoryComp = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComp"));

	// Configure movement component
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = WalkSpeed;
		MoveComp->MaxWalkSpeedCrouched = CrouchSpeed;
		MoveComp->NavAgentProps.bCanCrouch = true;
		MoveComp->SetCrouchedHalfHeight(CrouchedHalfHeight);
		MoveComp->JumpZVelocity = JumpStrength;
		MoveComp->AirControl = 0.2f;
	}

	// Default jump count
	JumpMaxCount = 1;
}

void APlayerCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// Re-apply configured values (in case changed in Details panel after construction)
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = WalkSpeed;
		MoveComp->MaxWalkSpeedCrouched = CrouchSpeed;
		MoveComp->NavAgentProps.bCanCrouch = bCanPlayerCrouch;
		MoveComp->SetCrouchedHalfHeight(CrouchedHalfHeight);
		MoveComp->JumpZVelocity = JumpStrength;
	}

	// Bind to health component death event
	if (HealthComp)
	{
		HealthComp->OnActorDied.AddDynamic(this, &APlayerCharacterBase::OnHealthCompDeath);
	}
}

void APlayerCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Update animation state variables
	Speed = GetVelocity().Size();
	bIsCrouching = GetCharacterMovement()->IsCrouching();
	bIsFalling = GetCharacterMovement()->IsFalling();
	bIsJumping = bIsFalling && GetVelocity().Z > 0.0f;
}

// ============================================
// CROUCH
// ============================================

void APlayerCharacterBase::StartCrouch()
{
	if (!bCanPlayerCrouch)
	{
		return;
	}
	Crouch();
}

void APlayerCharacterBase::StopCrouch()
{
	UnCrouch();
}

void APlayerCharacterBase::ToggleCrouch()
{
	if (!bCanPlayerCrouch)
	{
		return;
	}

	if (GetCharacterMovement()->IsCrouching())
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void APlayerCharacterBase::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	OnCrouchStarted();
}

void APlayerCharacterBase::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	OnCrouchEnded();
}

// ============================================
// JUMP
// ============================================

void APlayerCharacterBase::DoJump()
{
	if (!bCanPlayerJump)
	{
		return;
	}

	// If crouching, uncrouch first then jump
	if (GetCharacterMovement()->IsCrouching())
	{
		UnCrouch();
	}

	// Jump() sets bPressedJump -- the actual launch happens next tick
	// via CheckJumpInput, by which time uncrouch will have processed
	Jump();
	OnJumpStarted();
}

bool APlayerCharacterBase::CanJumpInternal_Implementation() const
{
	// Allow jumping while crouched -- DoJump handles uncrouch before jump.
	// The default ACharacter implementation blocks jump when bIsCrouched is true,
	// but since UnCrouch() is deferred to the next CMC update, we need to skip
	// that check so Jump() can set bPressedJump this frame.
	return GetCharacterMovement() &&
		(GetCharacterMovement()->IsMovingOnGround() || IsJumpProvidingForce());
}

void APlayerCharacterBase::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	bIsJumping = false;
	OnPlayerLanded(Hit);
}

// ============================================
// DAMAGE
// ============================================

float APlayerCharacterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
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
		OnPlayerDamaged(ActualDamage, DamageCauser);
	}

	return ActualDamage;
}

void APlayerCharacterBase::OnHealthCompDeath(AActor* DeadActor, AActor* Killer)
{
	OnPlayerDeath(Killer);
}
