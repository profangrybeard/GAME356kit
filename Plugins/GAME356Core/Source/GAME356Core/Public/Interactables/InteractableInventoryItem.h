// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "Components/SphereComponent.h"
#include "InteractableInventoryItem.generated.h"

class UInventoryComponent;

/**
 * A collectible item that adds to an actor's InventoryComponent.
 * Extends InteractableBase — inherits linking, audio, prompts, state.
 *
 * Unlike InteractablePickup (which grants abstract key flags),
 * this gives physical items with quantities that can be
 * spawned back into the world.
 *
 * Students: Place in world, set ItemTag and Quantity, assign a mesh.
 * Player interacts and collects it. Zero Blueprint needed for basic use.
 *
 * For auto-pickup on walk-over, enable bAutoPickupOnOverlap.
 * For spawn-back, call InventoryComponent::SpawnItem() from Blueprint.
 *
 * Requires InventoryComponent on the collecting actor.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableInventoryItem : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableInventoryItem();

	// ============================================
	// ITEM CONFIGURATION
	// ============================================

	/** Tag identifying this item type (must match when checking HasItem) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemTag;

	/** How many of this item are granted on pickup */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	/** Display name for UI (passed to InventoryComponent on collect) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText ItemDisplayName = FText::FromString("Item");

	/** Optional icon for UI (passed to InventoryComponent on collect) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	UTexture2D* ItemIcon = nullptr;

	// ============================================
	// PICKUP BEHAVIOR
	// ============================================

	/** Should the item auto-collect when the player walks over it? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Pickup")
	bool bAutoPickupOnOverlap = false;

	/** Overlap radius for auto-pickup */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Pickup",
		meta = (EditCondition = "bAutoPickupOnOverlap", ClampMin = "0"))
	float PickupRadius = 50.0f;

	/** Should the item be destroyed after collection? If false, it hides and disables. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Pickup")
	bool bDestroyOnPickup = true;

	// ============================================
	// EVENTS
	// ============================================

	/** Called when the item is collected. Use for VFX, UI popup, etc. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Item|Events")
	void OnCollected(AActor* Collector);

	/**
	 * Called when this item is spawned back into the world via SpawnItem().
	 * Override to play VFX, set mesh state, etc.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Item|Events")
	void OnProduced(AActor* Producer);

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Reset collection state so this item can be picked up again (used after spawn-back) */
	UFUNCTION(BlueprintCallable, Category = "Item")
	void ResetCollectionState();

protected:
	virtual void BeginPlay() override;
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;

	/** Sphere collision for auto-pickup overlap */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item|Pickup")
	USphereComponent* PickupSphere;

	UFUNCTION()
	void OnPickupOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

private:
	void CollectItem(AActor* Collector);
	bool bHasBeenCollected = false;
};
