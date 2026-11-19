// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableTrap.h"
#include "TimerManager.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AInteractableTrap::AInteractableTrap()
{
	InteractionPrompt = FText::FromString("Disarm");
	bIsReusable = true;

	// Create overlap trigger box
	TrapTriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TrapTriggerBox"));
	TrapTriggerBox->SetupAttachment(RootComponent);
	TrapTriggerBox->SetBoxExtent(TrapExtent);
	TrapTriggerBox->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	TrapTriggerBox->SetGenerateOverlapEvents(true);
	TrapTriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Enabled in BeginPlay based on bTriggerOnOverlap

	// Bind overlap
	TrapTriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AInteractableTrap::OnTrapOverlapBegin);
}

void AInteractableTrap::BeginPlay()
{
	Super::BeginPlay();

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
	}
}

void AInteractableTrap::OnInteract_Implementation(AActor* InteractingActor)
{
	// Interaction disarms/arms the trap rather than triggering it
	if (bIsArmed)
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
	if (PendingVictim.IsValid() && Damage > 0.0f)
	{
		AActor* Victim = PendingVictim.Get();
		UGameplayStatics::ApplyDamage(
			Victim,
			Damage,
			nullptr,
			this,
			UDamageType::StaticClass()
		);
		OnTrapDamage(Victim, Damage);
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

	PendingVictim = nullptr;
}

void AInteractableTrap::ResetTrap()
{
	SetActive(false);
	bIsArmed = true;
	OnTrapReset();
}

void AInteractableTrap::ArmTrap()
{
	bIsArmed = true;
	InteractionPrompt = FText::FromString("Disarm");
	OnTrapArmed();
}

void AInteractableTrap::DisarmTrap()
{
	bIsArmed = false;
	InteractionPrompt = FText::FromString("Arm");
	OnTrapDisarmed();
}
