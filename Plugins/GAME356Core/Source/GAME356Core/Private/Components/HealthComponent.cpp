// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Components/HealthComponent.h"
#include "TimerManager.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
}

float UHealthComponent::ApplyDamage(float Amount, AActor* DamageCauser)
{
	// Can Be Damaged is off while testing with kit.God
	const AActor* Owner = GetOwner();
	if (bIsDead || Amount <= 0.0f || (Owner && !Owner->CanBeDamaged()))
	{
		return CurrentHealth;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - Amount, 0.0f, MaxHealth);

	OnDamaged(Amount, CurrentHealth, DamageCauser);
	OnHealthChanged(CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.0f)
	{
		HandleDeath(DamageCauser);
	}

	return CurrentHealth;
}

float UHealthComponent::Heal(float Amount)
{
	if (bIsDead || Amount <= 0.0f)
	{
		return CurrentHealth;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.0f, MaxHealth);

	OnHealed(Amount, CurrentHealth);
	OnHealthChanged(CurrentHealth, MaxHealth);

	return CurrentHealth;
}

void UHealthComponent::Kill(AActor* Killer)
{
	if (!bIsDead)
	{
		CurrentHealth = 0.0f;
		OnHealthChanged(CurrentHealth, MaxHealth);
		HandleDeath(Killer);
	}
}

float UHealthComponent::GetHealthPercent() const
{
	if (MaxHealth <= 0.0f)
	{
		return 0.0f;
	}
	return CurrentHealth / MaxHealth;
}

void UHealthComponent::HandleDeath(AActor* Killer)
{
	bIsDead = true;

	OnDeath(Killer);
	OnActorDied.Broadcast(GetOwner(), Killer);

	if (bDestroyOnDeath)
	{
		if (DestroyDelay > 0.0f)
		{
			GetWorld()->GetTimerManager().SetTimer(
				DestroyTimerHandle,
				this,
				&UHealthComponent::DestroyOwner,
				DestroyDelay,
				false
			);
		}
		else
		{
			DestroyOwner();
		}
	}
}

void UHealthComponent::DestroyOwner()
{
	if (AActor* Owner = GetOwner())
	{
		Owner->Destroy();
	}
}
