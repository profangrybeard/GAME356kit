// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableInventoryItem.h"
#include "Components/InventoryComponent.h"
#include "GameFramework/Pawn.h"

AInteractableInventoryItem::AInteractableInventoryItem()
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
	PickupSphere->OnComponentBeginOverlap.AddDynamic(
		this, &AInteractableInventoryItem::OnPickupOverlap);
}

void AInteractableInventoryItem::BeginPlay()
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
	if (!ItemDisplayName.IsEmpty())
	{
		InteractionPrompt = FText::FromString(
			FString::Printf(TEXT("Pick Up %s"), *ItemDisplayName.ToString()));
	}
}

void AInteractableInventoryItem::OnInteract_Implementation(AActor* InteractingActor)
{
	CollectItem(InteractingActor);
}

void AInteractableInventoryItem::OnPickupOverlap(
	UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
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
		CollectItem(OtherActor);
	}
}

void AInteractableInventoryItem::CollectItem(AActor* Collector)
{
	if (bHasBeenCollected || !Collector)
	{
		return;
	}

	// Find InventoryComponent on the collector
	UInventoryComponent* Inventory = Collector->FindComponentByClass<UInventoryComponent>();
	if (!Inventory)
	{
		// No inventory component — can't collect.
		// Students need to add InventoryComponent to their character
		// (auto-created on PlayerCharacterBase).
		return;
	}

	SetLastInteractor(Collector); // linked doors open away from them and check them for a key
	bHasBeenCollected = true;

	// Add item to inventory — GetClass() captures the student's BP class for spawn-back
	Inventory->AddItem(ItemTag, Quantity, GetClass(), ItemDisplayName, ItemIcon);

	// Play pickup sound (inherited from InteractableBase)
	PlayInteractableSound(InteractSound);

	// Fire state change (triggers linking system — linked doors respond)
	SetActive(true);

	// Fire Blueprint event
	OnCollected(Collector);

	// Handle removal
	if (bDestroyOnPickup)
	{
		// Hide immediately, destroy after sound finishes
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		SetLifeSpan(2.0f);
	}
	else
	{
		// Just hide and disable — can be re-enabled by Blueprint
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
}

void AInteractableInventoryItem::ResetCollectionState()
{
	bHasBeenCollected = false;
	bHasBeenUsed = false;
	bIsActive = false;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}
