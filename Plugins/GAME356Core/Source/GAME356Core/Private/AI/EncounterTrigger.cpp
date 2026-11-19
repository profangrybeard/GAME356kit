// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "AI/EncounterTrigger.h"
#include "Components/HealthComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

AEncounterTrigger::AEncounterTrigger()
{
	InteractionPrompt = FText::FromString("Start Encounter");
	bIsReusable = false;

	// Create trigger box
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(RootComponent);
	TriggerBox->SetBoxExtent(TriggerExtent);
	TriggerBox->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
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

	// Activate linked interactables (e.g., lock doors)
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

	for (int32 i = 0; i < EnemyCount; ++i)
	{
		// Determine spawn location (round-robin through spawn points)
		FVector SpawnLocation = GetActorLocation();
		FRotator SpawnRotation = GetActorRotation();

		if (SpawnPoints.Num() > 0)
		{
			int32 SpawnIndex = i % SpawnPoints.Num();
			if (SpawnPoints[SpawnIndex])
			{
				SpawnLocation = SpawnPoints[SpawnIndex]->GetComponentLocation();
				SpawnRotation = SpawnPoints[SpawnIndex]->GetComponentRotation();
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
	EnemiesRemaining = FMath::Max(0, EnemiesRemaining - 1);

	AEnemyCharacterBase* DeadEnemy = Cast<AEnemyCharacterBase>(DeadActor);
	OnEnemyKilled(DeadEnemy, EnemiesRemaining);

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

	if (bDeactivateLinkedOnClear)
	{
		SetActive(false);
	}

	OnEncounterCleared();
	PlayInteractableSound(DeactivateSound);
}
