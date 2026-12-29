// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "Components/SphereComponent.h"
#include "InteractablePickup.generated.h"

/**
 * A collectible item that grants a key tag to the collecting actor.
 * Works with InteractableDoor's RequiredKeyTag and KeyInventoryComponent.
 *
 * Students: Place in world, set KeyTag (must match the door's RequiredKeyTag),
 * assign a mesh and pickup sound. Player picks it up, door unlocks. Zero Blueprint.
 *
 * Requires KeyInventoryComponent on the collecting actor (e.g., player character).
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractablePickup : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractablePickup();

	// ============================================
	// PICKUP CONFIGURATION
	// ============================================

	/** Key tag granted when picked up (must match door's RequiredKeyTag) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FName KeyTag;

	/** Display name of the item (for UI feedback) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FText ItemName = FText::FromString("Key");

	/** Should the pickup be destroyed after collection? If false, it hides and disables, so other actors can still refer to it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	bool bDestroyOnPickup = true;

	/** Should the pickup auto-collect on overlap? (vs requiring interaction) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	bool bAutoPickupOnOverlap = false;

	/** Overlap radius for auto-pickup */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup", meta = (EditCondition = "bAutoPickupOnOverlap", ClampMin = "0"))
	float PickupRadius = 50.0f;

	// ============================================
	// EVENTS
	// ============================================

	/** Called when the item is picked up. Use for VFX, UI feedback, etc. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pickup|Events")
	void OnPickedUp(AActor* Collector);

protected:
	virtual void BeginPlay() override;
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;

	/** Sphere collision for auto-pickup overlap */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	USphereComponent* PickupSphere;

	UFUNCTION()
	void OnPickupOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

private:
	void CollectPickup(AActor* Collector);
	bool bHasBeenCollected = false;
};
