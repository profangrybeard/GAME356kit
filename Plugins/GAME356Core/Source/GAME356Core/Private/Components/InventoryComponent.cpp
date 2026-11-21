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
	const int32 Index = FindItemIndex(ItemTag);
	if (Index == INDEX_NONE || !Items[Index].ItemClass || !GetWorld())
	{
		return nullptr; // Not held, or no class to spawn
	}

	// Copy the entry: RemoveItem below can delete it from the array.
	const FInventoryEntry Entry = Items[Index];

	// Spawn deferred so the item's settings are filled in from the inventory entry before its
	// BeginPlay runs. The class defaults alone would give the wrong tag, quantity and name.
	AActor* SpawnedActor = GetWorld()->SpawnActorDeferred<AActor>(
		Entry.ItemClass, SpawnTransform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!SpawnedActor)
	{
		return nullptr;
	}

	// One unit leaves the inventory, so the dropped item carries exactly one.
	AInteractableInventoryItem* InventoryItem = Cast<AInteractableInventoryItem>(SpawnedActor);
	if (InventoryItem)
	{
		InventoryItem->ItemTag = Entry.ItemTag;
		InventoryItem->Quantity = 1;
		if (!Entry.DisplayName.IsEmpty())
		{
			InventoryItem->ItemDisplayName = Entry.DisplayName;
		}
		if (Entry.Icon)
		{
			InventoryItem->ItemIcon = Entry.Icon;
		}
	}

	SpawnedActor->FinishSpawning(SpawnTransform);

	RemoveItem(ItemTag, 1);

	if (InventoryItem)
	{
		InventoryItem->ResetCollectionState();
		InventoryItem->OnProduced(GetOwner());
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
