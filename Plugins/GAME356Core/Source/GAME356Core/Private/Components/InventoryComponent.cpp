// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Components/InventoryComponent.h"
#include "Interactables/InteractableInventoryItem.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// ============================================
// ADD / REMOVE
// ============================================

void UInventoryComponent::AddItem(FName ItemTag, int32 Quantity,
	TSubclassOf<AActor> ItemClass, FText DisplayName, UTexture2D* Icon)
{
	if (ItemTag.IsNone() || Quantity <= 0)
	{
		return;
	}

	int32 Index = FindItemIndex(ItemTag);
	if (Index != INDEX_NONE)
	{
		// Item exists — increase quantity
		Items[Index].Quantity += Quantity;
	}
	else
	{
		// New item — create entry with all metadata
		FInventoryEntry NewEntry;
		NewEntry.ItemTag = ItemTag;
		NewEntry.Quantity = Quantity;
		NewEntry.ItemClass = ItemClass;
		NewEntry.DisplayName = DisplayName;
		NewEntry.Icon = Icon;
		Items.Add(NewEntry);
		Index = Items.Num() - 1;
	}

	OnItemAdded(ItemTag, Items[Index].Quantity, Quantity);
	OnInventoryChanged.Broadcast(ItemTag, Items[Index].Quantity, Quantity);
}

bool UInventoryComponent::RemoveItem(FName ItemTag, int32 Quantity)
{
	int32 Index = FindItemIndex(ItemTag);
	if (Index == INDEX_NONE)
	{
		return false;
	}

	int32 AmountRemoved;
	if (Quantity <= 0)
	{
		// Remove all
		AmountRemoved = Items[Index].Quantity;
		Items.RemoveAt(Index);
	}
	else
	{
		AmountRemoved = FMath::Min(Quantity, Items[Index].Quantity);
		Items[Index].Quantity -= AmountRemoved;

		if (Items[Index].Quantity <= 0)
		{
			Items.RemoveAt(Index);
		}
	}

	// Check remaining quantity (entry may have been removed)
	int32 RemainingQuantity = 0;
	int32 NewIndex = FindItemIndex(ItemTag);
	if (NewIndex != INDEX_NONE)
	{
		RemainingQuantity = Items[NewIndex].Quantity;
	}

	OnItemRemoved(ItemTag, RemainingQuantity, AmountRemoved);
	OnInventoryChanged.Broadcast(ItemTag, RemainingQuantity, -AmountRemoved);

	return true;
}

// ============================================
// QUERIES
// ============================================

bool UInventoryComponent::HasItem(FName ItemTag) const
{
	return FindItemIndex(ItemTag) != INDEX_NONE;
}

bool UInventoryComponent::HasItemQuantity(FName ItemTag, int32 RequiredQuantity) const
{
	int32 Index = FindItemIndex(ItemTag);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	return Items[Index].Quantity >= RequiredQuantity;
}

int32 UInventoryComponent::GetItemCount(FName ItemTag) const
{
	int32 Index = FindItemIndex(ItemTag);
	if (Index == INDEX_NONE)
	{
		return 0;
	}
	return Items[Index].Quantity;
}

bool UInventoryComponent::FindItem(FName ItemTag, FInventoryEntry& OutEntry) const
{
	int32 Index = FindItemIndex(ItemTag);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	OutEntry = Items[Index];
	return true;
}

void UInventoryComponent::ClearInventory()
{
	Items.Empty();
	OnInventoryCleared();
}

// ============================================
// SPAWN ITEM
// ============================================

AActor* UInventoryComponent::SpawnItem(FName ItemTag, FTransform SpawnTransform)
{
	int32 Index = FindItemIndex(ItemTag);
	if (Index == INDEX_NONE)
	{
		return nullptr;
	}

	if (!Items[Index].ItemClass)
	{
		return nullptr; // No class set — can't spawn
	}

	// Spawn the actor
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* SpawnedActor = GetWorld()->SpawnActor<AActor>(
		Items[Index].ItemClass,
		SpawnTransform,
		SpawnParams
	);

	if (SpawnedActor)
	{
		// Remove one from inventory
		RemoveItem(ItemTag, 1);

		// If it's an inventory item, reset it so it can be collected again
		AInteractableInventoryItem* InventoryItem =
			Cast<AInteractableInventoryItem>(SpawnedActor);
		if (InventoryItem)
		{
			InventoryItem->ResetCollectionState();
			InventoryItem->OnProduced(GetOwner());
		}
	}

	return SpawnedActor;
}

// ============================================
// INTERNAL
// ============================================

int32 UInventoryComponent::FindItemIndex(FName ItemTag) const
{
	for (int32 i = 0; i < Items.Num(); i++)
	{
		if (Items[i].ItemTag == ItemTag)
		{
			return i;
		}
	}
	return INDEX_NONE;
}
