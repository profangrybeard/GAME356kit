// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableTrap.h"
#include "TimerManager.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AInteractableTrap::AInteractableTrap()
{
	// Ticks only to move parts tagged "Moving". Left on so a Blueprint child's Event Tick keeps working.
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
	if (!bTriggerOnOverlap || !bIsArmed || !bIsEnabled)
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
			if (!IsValid(Victim))
			{
				continue; // Destroyed by an earlier hit
			}
			UGameplayStatics::ApplyDamage(
				Victim,
				Damage,
				nullptr,
				this,
				UDamageType::StaticClass()
			);
			OnTrapDamage(Victim, Damage);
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
	OnTrapArmed();
}

void AInteractableTrap::DisarmTrap()
{
	// Already set off but not fired yet: stop it
	GetWorldTimerManager().ClearTimer(TriggerTimerHandle);
	PendingVictim = nullptr;

	bIsDisarmed = true;
	bIsArmed = false;
	InteractionPrompt = FText::FromString("Arm");
	OnTrapDisarmed();
}
