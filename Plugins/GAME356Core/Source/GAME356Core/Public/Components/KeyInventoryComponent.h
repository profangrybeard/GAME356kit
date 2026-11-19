// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KeyInventoryComponent.generated.h"

/**
 * Simple tag-based key inventory component.
 * Add to any actor (player character, NPC) to enable key collection.
 *
 * Works with InteractableDoor's RequiredKeyTag and InteractablePickup's KeyTag.
 * Students: Add this component to your player character Blueprint,
 * then locked doors will automatically check it when the player interacts.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356), meta=(BlueprintSpawnableComponent))
class GAME356CORE_API UKeyInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKeyInventoryComponent();

	// ============================================
	// INVENTORY
	// ============================================

	/** All key tags this actor currently holds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TArray<FName> HeldKeys;

	/** Add a key tag to inventory */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AddKey(FName KeyTag);

	/** Remove a key tag from inventory. Returns true if the key was found and removed. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveKey(FName KeyTag);

	/** Check if this actor has a specific key tag */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool HasKey(FName KeyTag) const;

	/** Get the number of keys held */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetKeyCount() const { return HeldKeys.Num(); }

	/** Remove all keys */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ClearKeys();

	// ============================================
	// EVENTS
	// ============================================

	/** Called when a key is added to inventory */
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory|Events")
	void OnKeyAdded(FName KeyTag);

	/** Called when a key is removed from inventory */
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory|Events")
	void OnKeyRemoved(FName KeyTag);
};
