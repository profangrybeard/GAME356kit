// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractablePickup.h"
#include "Components/KeyInventoryComponent.h"
#include "GameFramework/Pawn.h"

AInteractablePickup::AInteractablePickup()
{
	InteractionPrompt = FText::FromString("Pick Up");
	bIsReusable = false; // Can only be picked up once

	// Create pickup sphere for auto-pickup overlap
	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	PickupSphere->SetupAttachment(RootComponent);
	PickupSphere->SetSphereRadius(PickupRadius);
	PickupSphere->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	PickupSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); // That profile would block the player's look trace to anything inside
	PickupSphere->SetGenerateOverlapEvents(true);
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Enabled in BeginPlay if needed

	// Bind overlap
	PickupSphere->OnComponentBeginOverlap.AddDynamic(this, &AInteractablePickup::OnPickupOverlap);
}

void AInteractablePickup::BeginPlay()
{
	Super::BeginPlay();

	// Update sphere radius from property
	PickupSphere->SetSphereRadius(PickupRadius);

	// Enable auto-pickup overlap if configured
	if (bAutoPickupOnOverlap)
	{
		PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}

	// Update prompt with item name
	if (!ItemName.IsEmpty())
	{
		InteractionPrompt = FText::FromString(FString::Printf(TEXT("Pick Up %s"), *ItemName.ToString()));
	}
}

void AInteractablePickup::OnInteract_Implementation(AActor* InteractingActor)
{
	CollectPickup(InteractingActor);
}

void AInteractablePickup::OnPickupOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bAutoPickupOnOverlap || bHasBeenCollected)
	{
		return;
	}

	// Only auto-collect for pawns
	if (OtherActor && OtherActor->IsA<APawn>())
	{
		CollectPickup(OtherActor);
	}
}

void AInteractablePickup::CollectPickup(AActor* Collector)
{
	if (bHasBeenCollected || !Collector)
	{
		return;
	}

	// Find KeyInventoryComponent on the collector
	UKeyInventoryComponent* Inventory = Collector->FindComponentByClass<UKeyInventoryComponent>();
	if (!Inventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("InteractablePickup [%s]: Cannot collect — no KeyInventoryComponent found on %s (%s). "
			"Make sure your character Blueprint has a KeyInventoryComponent or inherits from PlayerCharacterBase."),
			*GetName(), *Collector->GetName(), *Collector->GetClass()->GetName());
		return;
	}

	SetLastInteractor(Collector); // linked doors open away from them and check them for a key
	bHasBeenCollected = true;
	bHasBeenUsed = true; // No more "Pick Up" prompt

	// Grant the key
	if (!KeyTag.IsNone())
	{
		Inventory->AddKey(KeyTag);
		UE_LOG(LogTemp, Log, TEXT("InteractablePickup [%s]: Granted key '%s' to %s. Total keys held: %d"),
			*GetName(), *KeyTag.ToString(), *Collector->GetName(), Inventory->GetKeyCount());
	}

	// Play pickup sound
	PlayInteractableSound(InteractSound);

	// Fire events
	SetActive(true);
	OnPickedUp(Collector);

	// Gone from the world either way. Without bDestroyOnPickup the actor itself stays, hidden,
	// for anything that still refers to it.
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (bDestroyOnPickup)
	{
		SetLifeSpan(2.0f); // Destroy after 2 seconds (let sound finish)
	}
}
