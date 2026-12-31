// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "AI/EncounterTrigger.h"
#include "AI/AttachedPoints.h"
#include "Components/HealthComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AEncounterTrigger::AEncounterTrigger()
{
	InteractionPrompt = FText::FromString("Start Encounter");
	bIsReusable = false;

	// Create trigger box
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(RootComponent);
	TriggerBox->SetBoxExtent(TriggerExtent);
	TriggerBox->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); // That profile would block the player's look trace to anything inside
	TriggerBox->SetGenerateOverlapEvents(true);
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Enabled in BeginPlay

	// Bind overlap
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AEncounterTrigger::OnTriggerOverlapBegin);
}

void AEncounterTrigger::BeginPlay()
{
	Super::BeginPlay();

	// Set trigger box extent from property
	TriggerBox->SetBoxExtent(TriggerExtent);

	// Enable collision if overlap activation is on
	if (bActivateOnOverlap)
	{
		TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

void AEncounterTrigger::OnTriggerOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bIsEnabled || !bActivateOnOverlap || bEncounterActive || bHasBeenUsed)
	{
		return;
	}

	// Only trigger for player pawns (not enemies)
	if (OtherActor && OtherActor->IsA<APawn>() && !OtherActor->IsA<AEnemyCharacterBase>())
	{
		StartEncounter();
	}
}

void AEncounterTrigger::OnInteract_Implementation(AActor* InteractingActor)
{
	// Manual interaction also starts the encounter
	if (!bEncounterActive && !bHasBeenUsed)
	{
		StartEncounter();
	}
}

bool AEncounterTrigger::CanInteract_Implementation(AActor* InteractingActor) const
{
	// Can only be interacted with if the encounter hasn't started and overlap isn't handling it
	return bIsEnabled && !bEncounterActive && !bHasBeenUsed && !bActivateOnOverlap;
}

void AEncounterTrigger::StartEncounter()
{
	if (bEncounterActive)
	{
		return;
	}

	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("EncounterTrigger [%s]: No EnemyClass set, so the encounter can't start. Pick an enemy Blueprint in the Details panel."), *GetName());
		return;
	}

	bEncounterActive = true;
	bHasBeenUsed = true;

	// Disable trigger volume — encounter already started
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (bSealLinkedDoors)
	{
		SealLinkedDoors();
	}

	// Turn on linked interactables that aren't doors (e.g., torches)
	if (bActivateLinkedOnStart)
	{
		SetActive(true);
	}

	OnEncounterStarted();
	PlayInteractableSound(ActivateSound);

	SpawnEnemies();
}

void AEncounterTrigger::SpawnEnemies()
{
	EnemiesRemaining = EnemyCount;
	SpawnedEnemies.Empty();
	GoneEnemies.Empty();
	const TArray<USceneComponent*> Points = GAME356::ResolvePoints(this, SpawnPoints);

	for (int32 i = 0; i < EnemyCount; ++i)
	{
		// Determine spawn location (round-robin through spawn points)
		FVector SpawnLocation = GetActorLocation();
		FRotator SpawnRotation = GetActorRotation();

		if (Points.Num() > 0)
		{
			int32 SpawnIndex = i % Points.Num();
			if (Points[SpawnIndex])
			{
				SpawnLocation = Points[SpawnIndex]->GetComponentLocation();
				SpawnRotation = Points[SpawnIndex]->GetComponentRotation();
			}
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AEnemyCharacterBase* Enemy = GetWorld()->SpawnActor<AEnemyCharacterBase>(
			EnemyClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams
		);

		if (Enemy)
		{
			SpawnedEnemies.Add(Enemy);

			// Bind to enemy death
			if (Enemy->HealthComp)
			{
				Enemy->HealthComp->OnActorDied.AddDynamic(this, &AEncounterTrigger::OnSpawnedEnemyDied);
			}
			Enemy->OnDestroyed.AddDynamic(this, &AEncounterTrigger::OnSpawnedEnemyDestroyed);

			OnEnemySpawned(Enemy);
		}
		else
		{
			// Spawn failed — decrement remaining count
			EnemiesRemaining--;
		}
	}

	// If nothing spawned (bad spawn points, EnemyCount of 0), no death event will ever fire.
	// Clear now so linked doors don't stay locked forever.
	if (EnemiesRemaining <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("EncounterTrigger [%s]: No enemies spawned, so the encounter cleared immediately. Check EnemyCount and SpawnPoints."), *GetName());
		ClearEncounter();
	}
}

void AEncounterTrigger::OnSpawnedEnemyDied(AActor* DeadActor, AActor* Killer)
{
	HandleEnemyGone(DeadActor);
}

void AEncounterTrigger::OnSpawnedEnemyDestroyed(AActor* DestroyedActor)
{
	// Don't react while the level itself is shutting down
	if (IsActorBeingDestroyed() || !GetWorld() || GetWorld()->bIsTearingDown)
	{
		return;
	}
	HandleEnemyGone(DestroyedActor);
}

void AEncounterTrigger::HandleEnemyGone(AActor* Enemy)
{
	if (!bEncounterActive || !Enemy)
	{
		return;
	}
	bool bAlreadyGone = false;
	GoneEnemies.Add(Enemy, &bAlreadyGone);
	if (bAlreadyGone)
	{
		return; // Died first, now being destroyed: already counted
	}

	EnemiesRemaining = FMath::Max(0, EnemiesRemaining - 1);
	OnEnemyKilled(Cast<AEnemyCharacterBase>(Enemy), EnemiesRemaining);

	if (EnemiesRemaining <= 0)
	{
		ClearEncounter();
	}
}

void AEncounterTrigger::ClearEncounter()
{
	if (!bEncounterActive)
	{
		return;
	}

	bEncounterActive = false;
	bHasBeenCleared = true;

	if (bDeactivateLinkedOnClear)
	{
		SetActive(false);
	}

	ReleaseLinkedDoors();

	OnEncounterCleared();
	PlayInteractableSound(DeactivateSound);
}

bool AEncounterTrigger::ShouldSyncLinked(const AInteractableBase* Linked) const
{
	// A door treats "on" as open, which is backwards for an encounter. Doors are handled by
	// SealLinkedDoors / ReleaseLinkedDoors instead.
	return !Linked->IsA<AInteractableDoor>();
}

void AEncounterTrigger::SealLinkedDoors()
{
	SealedDoorLockTypes.Empty();
	for (AInteractableBase* Linked : LinkedInteractables)
	{
		AInteractableDoor* Door = Cast<AInteractableDoor>(Linked);
		if (!Door || Door->GetLockType() == EDoorLockType::Decorative)
		{
			continue;
		}
		SealedDoorLockTypes.Add(Door, Door->GetLockType());
		Door->SetLockType(EDoorLockType::Barred);
		Door->CloseWhenClear();
	}
}

void AEncounterTrigger::ReleaseLinkedDoors()
{
	for (const TPair<TWeakObjectPtr<AInteractableDoor>, EDoorLockType>& Sealed : SealedDoorLockTypes)
	{
		if (AInteractableDoor* Door = Sealed.Key.Get())
		{
			Door->SetLockType(Sealed.Value);
		}
	}
	SealedDoorLockTypes.Empty();

	if (bOpenLinkedDoorsOnClear)
	{
		// Open away from the player, like a door they opened themselves
		AActor* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		for (AInteractableBase* Linked : LinkedInteractables)
		{
			AInteractableDoor* Door = Cast<AInteractableDoor>(Linked);
			if (Door && Door->GetLockType() != EDoorLockType::Decorative)
			{
				Door->OpenDoor(Player);
			}
		}
	}
}
