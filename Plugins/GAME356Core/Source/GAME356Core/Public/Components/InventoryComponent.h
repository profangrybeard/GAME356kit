// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

/**
 * A single inventory entry representing one item type and its quantity.
 * Students configure these in the Details panel or create them at runtime.
 */
USTRUCT(BlueprintType)
struct FInventoryEntry
{
	GENERATED_BODY()

	/** Tag identifying this item type (e.g., "HealthPotion", "IronOre") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemTag;

	/** How many of this item are held */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "0"))
	int32 Quantity = 1;

	/** Blueprint class of the world actor for spawn-back. Auto-set on collect. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	TSubclassOf<AActor> ItemClass;

	/** Display name for UI (e.g., "Health Potion") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText DisplayName;

	/** Optional icon for inventory UI */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	UTexture2D* Icon = nullptr;
};

/**
 * Delegate broadcast on any inventory change.
 * Delta is positive for additions, negative for removals.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnInventoryItemChanged,
	FName, ItemTag,
	int32, NewQuantity,
	int32, Delta);

/**
 * Item inventory component with quantity tracking and spawn-back support.
 *
 * Unlike KeyInventoryComponent (which stores abstract flags like "IronKey"),
 * this stores physical items with quantities that can be spawned back
 * into the world.
 *
 * Students: Add this to your character (already auto-created on
 * PlayerCharacterBase). Collect items by interacting with
 * InteractableInventoryItem actors. Query with HasItem/GetItemCount.
 * Spawn items back with SpawnItem.
 *
 * Combination logic is yours to write in Blueprint:
 *   If HasItem("IronOre") AND HasItem("Coal"):
 *     RemoveItem("IronOre", 1)
 *     RemoveItem("Coal", 1)
 *     AddItem("IronIngot", 1)
 */
UCLASS(Blueprintable, ClassGroup=(GAME356), meta=(BlueprintSpawnableComponent))
class GAME356CORE_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	// ============================================
	// INVENTORY STORAGE
	// ============================================

	/** All items currently held. Can pre-populate in Details panel for starting inventory. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Inventory")
	TArray<FInventoryEntry> Items;

	// ============================================
	// FUNCTIONS
	// ============================================

	/**
	 * Add items to inventory. If the item tag already exists, quantity is increased.
	 * If not, a new entry is created with the provided metadata.
	 * @param ItemTag Identifier for the item type
	 * @param Quantity How many to add (default 1)
	 * @param ItemClass Blueprint class for spawn-back (optional, only stored on first add)
	 * @param DisplayName UI display name (optional, only stored on first add)
	 * @param Icon UI icon texture (optional, only stored on first add)
	 */
	UFUNCTION(BlueprintCallable, Category = "Item Inventory")
	void AddItem(FName ItemTag, int32 Quantity = 1,
		TSubclassOf<AActor> ItemClass = nullptr,
		FText DisplayName = FText(),
		UTexture2D* Icon = nullptr);

	/**
	 * Remove items from inventory. Reduces quantity. Entry removed when quantity reaches 0.
	 * @param ItemTag Item to remove
	 * @param Quantity How many to remove (default 1). Pass 0 to remove all.
	 * @return True if the item was found and removed
	 */
	UFUNCTION(BlueprintCallable, Category = "Item Inventory")
	bool RemoveItem(FName ItemTag, int32 Quantity = 1);

	/** Check if this actor has at least one of the specified item */
	UFUNCTION(BlueprintPure, Category = "Item Inventory")
	bool HasItem(FName ItemTag) const;

	/** Check if this actor has at least the specified quantity of an item */
	UFUNCTION(BlueprintPure, Category = "Item Inventory")
	bool HasItemQuantity(FName ItemTag, int32 RequiredQuantity) const;

	/** Get the current quantity of a specific item (0 if not held) */
	UFUNCTION(BlueprintPure, Category = "Item Inventory")
	int32 GetItemCount(FName ItemTag) const;

	/** Get all items currently in inventory */
	UFUNCTION(BlueprintPure, Category = "Item Inventory")
	TArray<FInventoryEntry> GetAllItems() const { return Items; }

	/** Get the number of distinct item types held */
	UFUNCTION(BlueprintPure, Category = "Item Inventory")
	int32 GetUniqueItemCount() const { return Items.Num(); }

	/**
	 * Find the full entry for an item tag.
	 * @param ItemTag Item to look up
	 * @param OutEntry Filled with item data if found
	 * @return True if the item exists in inventory
	 */
	UFUNCTION(BlueprintPure, Category = "Item Inventory")
	bool FindItem(FName ItemTag, FInventoryEntry& OutEntry) const;

	/** Remove all items from inventory */
	UFUNCTION(BlueprintCallable, Category = "Item Inventory")
	void ClearInventory();

	/**
	 * Spawn an item back into the world at the given location.
	 * Removes one from inventory. Requires ItemClass to be set on the entry.
	 * The spawned item gets this entry's ItemTag, DisplayName and Icon, and a Quantity of 1,
	 * so picking it up again gives back exactly what was dropped. Other per-instance changes
	 * made in the level (a different mesh, say) are not kept: it spawns from ItemClass.
	 * @param ItemTag Which item to spawn
	 * @param SpawnTransform Where to place it in the world
	 * @return The spawned actor, or nullptr if failed (no item, no class, quantity 0)
	 */
	UFUNCTION(BlueprintCallable, Category = "Item Inventory")
	AActor* SpawnItem(FName ItemTag, FTransform SpawnTransform);

	// ============================================
	// EVENTS (Override in Blueprint)
	// ============================================

	/** Called when an item is added to inventory */
	UFUNCTION(BlueprintImplementableEvent, Category = "Item Inventory|Events")
	void OnItemAdded(FName ItemTag, int32 NewQuantity, int32 AmountAdded);

	/** Called when an item is removed from inventory */
	UFUNCTION(BlueprintImplementableEvent, Category = "Item Inventory|Events")
	void OnItemRemoved(FName ItemTag, int32 NewQuantity, int32 AmountRemoved);

	/** Called when inventory is completely cleared */
	UFUNCTION(BlueprintImplementableEvent, Category = "Item Inventory|Events")
	void OnInventoryCleared();

	// ============================================
	// DELEGATES (Bind from other actors)
	// ============================================

	/** Broadcast on any inventory change. Delta is positive for add, negative for remove. */
	UPROPERTY(BlueprintAssignable, Category = "Item Inventory|Events")
	FOnInventoryItemChanged OnInventoryChanged;

private:
	/** Internal: find the index of an item by tag. Returns INDEX_NONE if not found. */
	int32 FindItemIndex(FName ItemTag) const;
};
