// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableTrap.h"
#include "TimerManager.h"
#include "Components/HealthComponent.h"
#include "Components/LightComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AInteractableTrap::AInteractableTrap()
{
	// Ticks to move parts tagged "Moving" and for Continuous damage. Left on so a Blueprint child's Event Tick keeps working.
	PrimaryActorTick.bCanEverTick = true;

	InteractionPrompt = FText::FromString("Disarm");
	bIsReusable = true;

	// Create overlap trigger box
	TrapTriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TrapTriggerBox"));
	TrapTriggerBox->SetupAttachment(RootComponent);
	TrapTriggerBox->SetBoxExtent(TrapExtent);
	TrapTriggerBox->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	TrapTriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); // That profile would block the player's look trace to anything inside
	TrapTriggerBox->SetGenerateOverlapEvents(true);
	TrapTriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Enabled in BeginPlay based on bTriggerOnOverlap

	// Bind overlap
	TrapTriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AInteractableTrap::OnTrapOverlapBegin);
}

void AInteractableTrap::BeginPlay()
{
	Super::BeginPlay();

	FindMovingParts();

	// A trap placed disarmed offers "Arm"
	if (!bIsArmed)
	{
		bIsDisarmed = true;
		InteractionPrompt = FText::FromString("Arm");
	}

	ShowArmedParts();

	// Set trigger box extent from property
	TrapTriggerBox->SetBoxExtent(TrapExtent);

	// Enable or disable collision based on bTriggerOnOverlap
	if (bTriggerOnOverlap)
	{
		TrapTriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else
	{
		TrapTriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AInteractableTrap::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DamageMode == ETrapDamageMode::Continuous)
	{
		UpdateContinuous(DeltaTime);
	}

	const float Target = bPartsOut ? 1.0f : 0.0f;
	if (PartsAlpha == Target || !HasMovingParts())
	{
		return;
	}

	const float Duration = bPartsOut ? StrikeTime : RetractTime;
	PartsAlpha = Duration > 0.0f ? FMath::FInterpConstantTo(PartsAlpha, Target, DeltaTime, 1.0f / Duration) : Target;
	PoseMovingParts(FiredOffset * PartsAlpha);
}

void AInteractableTrap::OnTrapOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	// Continuous traps look for people themselves (UpdateContinuous)
	if (!bTriggerOnOverlap || !bIsArmed || !bIsEnabled || DamageMode == ETrapDamageMode::Continuous)
	{
		return;
	}

	// Only trigger for pawns
	if (OtherActor && OtherActor->IsA<APawn>())
	{
		TriggerTrap(OtherActor);

		// With a delay, stepping in only sets the trap off. Whoever is inside when it fires gets hurt.
		if (GetWorldTimerManager().IsTimerActive(TriggerTimerHandle))
		{
			PendingVictim = nullptr;
		}
	}
}

void AInteractableTrap::OnInteract_Implementation(AActor* InteractingActor)
{
	// Interaction disarms/arms the trap rather than triggering it. A trap that has gone off and
	// will hit or reset by itself still counts as armed.
	const FTimerManager& Timers = GetWorldTimerManager();
	const bool bGoingOff = Timers.IsTimerActive(TriggerTimerHandle);
	const bool bResetting = Timers.IsTimerActive(ResetTimerHandle);
	if (bIsArmed || bGoingOff || (bResetting && !bIsDisarmed))
	{
		DisarmTrap();
	}
	else
	{
		ArmTrap();
	}
}

bool AInteractableTrap::CanInteract_Implementation(AActor* InteractingActor) const
{
	return bIsEnabled;
}

void AInteractableTrap::TriggerTrap(AActor* Victim)
{
	if (!bIsArmed || !bIsEnabled)
	{
		return;
	}

	if (DamageMode == ETrapDamageMode::Continuous)
	{
		if (Victim && !Sufferers.Contains(Victim))
		{
			FSufferer& Named = Sufferers.Add(Victim);
			Named.NextHit = TriggerDelay;
			Named.LingerLeft = LingerTime;
			Named.bOwedHit = true;
			SetLastInteractor(Victim);
			OnTrapTriggered(Victim);
		}
		return;
	}

	bIsArmed = false;
	PendingVictim = Victim;
	SetLastInteractor(Victim); // passed on to linked interactables
	OnTrapTriggered(Victim);

	if (TriggerDelay > 0.0f)
	{
		GetWorldTimerManager().SetTimer(
			TriggerTimerHandle,
			this,
			&AInteractableTrap::ExecuteTrigger,
			TriggerDelay,
			false
		);
	}
	else
	{
		ExecuteTrigger();
	}
}

void AInteractableTrap::ExecuteTrigger()
{
	bPartsOut = true;

	// Everyone standing in the trap, plus a victim named by a Blueprint call to TriggerTrap
	TArray<AActor*> Victims;
	if (bTriggerOnOverlap)
	{
		TrapTriggerBox->GetOverlappingActors(Victims, APawn::StaticClass());
	}
	if (AActor* Named = PendingVictim.Get())
	{
		Victims.AddUnique(Named);
	}

	if (Damage > 0.0f)
	{
		for (AActor* Victim : Victims)
		{
			if (IsValid(Victim)) // Not destroyed by an earlier hit
			{
				HurtVictim(Victim);
			}
		}
	}

	SetActive(true);

	if (bCanReset)
	{
		GetWorldTimerManager().SetTimer(
			ResetTimerHandle,
			this,
			&AInteractableTrap::ResetTrap,
			ResetDelay,
			false
		);
	}
	else
	{
		InteractionPrompt = FText::FromString("Arm"); // Spent until someone arms it again
	}

	PendingVictim = nullptr;
}

void AInteractableTrap::ResetTrap()
{
	bPartsOut = false;
	SetActive(false);
	bIsArmed = !bIsDisarmed; // Disarmed while resetting: stays disarmed
	OnTrapReset();

	// Let the spikes go down first, so someone still standing there can see the next strike coming
	GetWorldTimerManager().SetTimer(StrikeAgainTimerHandle, this, &AInteractableTrap::StrikeAgain,
		HasMovingParts() ? FMath::Max(RetractTime, 0.01f) : 0.01f, false);
}

void AInteractableTrap::StrikeAgain()
{
	if (!bTriggerOnOverlap || !bIsArmed || !bIsEnabled || DamageMode == ETrapDamageMode::Continuous)
	{
		return;
	}
	const TArray<AActor*> Inside = FindPawnsInside();
	if (Inside.Num() > 0)
	{
		TriggerTrap(Inside[0]);
		PendingVictim = nullptr; // as when stepping in: whoever is inside when it fires gets hurt
	}
}

TArray<AActor*> AInteractableTrap::FindPawnsInside() const
{
	TArray<AActor*> Inside;
	TrapTriggerBox->GetOverlappingActors(Inside, APawn::StaticClass());
	Inside.RemoveAll([](const AActor* Pawn)
	{
		// A body lying in the trap must not keep setting it off
		const UHealthComponent* Health = Pawn->FindComponentByClass<UHealthComponent>();
		return Health && Health->bIsDead;
	});
	return Inside;
}

void AInteractableTrap::HurtVictim(AActor* Victim)
{
	UGameplayStatics::ApplyDamage(Victim, Damage, nullptr, this, UDamageType::StaticClass());
	OnTrapDamage(Victim, Damage);
}

bool AInteractableTrap::IsHurting(const AActor* Victim) const
{
	const FSufferer* Sufferer = Victim ? Sufferers.Find(const_cast<AActor*>(Victim)) : nullptr;
	return Sufferer && Sufferer->bWasHit;
}

void AInteractableTrap::UpdateContinuous(float DeltaTime)
{
	const bool bCanCatch = bTriggerOnOverlap && bIsArmed && bIsEnabled;
	const TArray<AActor*> Inside = bCanCatch ? FindPawnsInside() : TArray<AActor*>();
	for (AActor* Pawn : Inside)
	{
		if (!Sufferers.Contains(Pawn))
		{
			Sufferers.Add(Pawn).NextHit = TriggerDelay;
			SetLastInteractor(Pawn);
			OnTrapTriggered(Pawn);
		}
	}

	TArray<AActor*> ToHurt;
	bool bAnyoneInside = false;
	bool bAnyoneHurt = false;
	for (auto It = Sufferers.CreateIterator(); It; ++It)
	{
		AActor* Victim = It.Key().Get();
		FSufferer& Sufferer = It.Value();
		const UHealthComponent* Health = Victim ? Victim->FindComponentByClass<UHealthComponent>() : nullptr;
		if (!Victim || (Health && Health->bIsDead))
		{
			It.RemoveCurrent();
			continue;
		}

		const bool bInside = Inside.Contains(Victim);
		const float LingerBefore = Sufferer.LingerLeft;
		if (!bInside)
		{
			Sufferer.LingerLeft -= DeltaTime;
		}
		else if (Sufferer.bWasHit)
		{
			Sufferer.LingerLeft = LingerTime; // only a trap that has hurt them leaves a burn
		}

		Sufferer.NextHit -= DeltaTime;
		if (Sufferer.NextHit <= KINDA_SMALL_NUMBER)
		{
			// Outside, a hit still lands if the burn lasts up to the moment it's due
			const float DueAfter = DeltaTime + FMath::Min(Sufferer.NextHit, 0.0f);
			if (!bInside && !Sufferer.bOwedHit && (LingerTime <= 0.0f || LingerBefore < DueAfter - 0.001f))
			{
				It.RemoveCurrent();
				continue;
			}
			Sufferer.NextHit = FMath::Max(Sufferer.NextHit + FMath::Max(DamageInterval, 0.1f), 0.0f);
			Sufferer.bOwedHit = false;
			Sufferer.bWasHit = true;
			ToHurt.Add(Victim);
		}
		bAnyoneInside |= bInside && Sufferer.bWasHit;
		bAnyoneHurt |= Sufferer.bWasHit;
	}

	bPartsOut = bAnyoneInside;
	SetActive(bAnyoneHurt);

	// Last, because a Blueprint reacting to the damage could change the trap or destroy someone
	for (AActor* Victim : ToHurt)
	{
		if (IsValid(Victim) && Damage > 0.0f)
		{
			HurtVictim(Victim);
		}
	}
}

void AInteractableTrap::ShowArmedParts()
{
	TInlineComponentArray<USceneComponent*> Parts(this);
	for (USceneComponent* Part : Parts)
	{
		if (Part->ComponentHasTag(TEXT("LitOnly")))
		{
			Part->SetVisibility(!bIsDisarmed, true);
		}
	}
}

void AInteractableTrap::ArmTrap()
{
	bIsDisarmed = false;

	// Arming a trap that is still resetting finishes the reset now
	if (GetWorldTimerManager().IsTimerActive(ResetTimerHandle))
	{
		GetWorldTimerManager().ClearTimer(ResetTimerHandle);
		ResetTrap();
	}

	bIsArmed = true;
	bPartsOut = false; // A spent trap (Can Reset off) still has them out
	InteractionPrompt = FText::FromString("Disarm");
	ShowArmedParts();
	OnTrapArmed();

	// Someone who was already standing in it
	GetWorldTimerManager().SetTimer(StrikeAgainTimerHandle, this, &AInteractableTrap::StrikeAgain,
		HasMovingParts() && PartsAlpha > 0.0f ? FMath::Max(RetractTime, 0.01f) : 0.01f, false);
}

void AInteractableTrap::DisarmTrap()
{
	// Already set off but not fired yet: stop it
	GetWorldTimerManager().ClearTimer(TriggerTimerHandle);
	PendingVictim = nullptr;

	bIsDisarmed = true;
	bIsArmed = false;
	InteractionPrompt = FText::FromString("Arm");
	ShowArmedParts();
	OnTrapDisarmed();
}
