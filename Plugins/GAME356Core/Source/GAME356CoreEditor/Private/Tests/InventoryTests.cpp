// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Dropping an item back into the world and picking it up again gives back exactly what was
// dropped (audit item B2): the right tag, one unit at a time, no duplicates.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/InventoryComponent.h"
#include "Interactables/InteractableInventoryItem.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356InventorySpawnBackTest, "GAME356.Inventory.SpawnBackRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356InventorySpawnBackTest::RunTest(const FString& Parameters)
{
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AActor* Player = World->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator);
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Player, TEXT("Inventory"));
	Inventory->RegisterComponent();
	const FName Gem(TEXT("Gem"));

	// A raw C++ item placed in the level, with its tag and quantity set on the instance.
	AInteractableInventoryItem* Placed = World->SpawnActorDeferred<AInteractableInventoryItem>(
		AInteractableInventoryItem::StaticClass(), FTransform(FVector(200.0, 0.0, 0.0)));
	Placed->ItemTag = Gem;
	Placed->Quantity = 5;
	Placed->ItemDisplayName = FText::FromString(TEXT("Gem"));
	Placed->FinishSpawning(FTransform(FVector(200.0, 0.0, 0.0)));

	Placed->OnInteract(Player);
	TestEqual(TEXT("Picking up a stack of 5 gives 5"), Inventory->GetItemCount(Gem), 5);

	// Drop one.
	AInteractableInventoryItem* Dropped = Cast<AInteractableInventoryItem>(
		Inventory->SpawnItem(Gem, FTransform(FVector(0.0, 300.0, 0.0))));
	if (!TestNotNull(TEXT("SpawnItem spawns an inventory item"), Dropped))
	{
		return false;
	}
	TestEqual(TEXT("Dropping one leaves 4"), Inventory->GetItemCount(Gem), 4);
	TestEqual(TEXT("The dropped item keeps the tag"), Dropped->ItemTag, Gem);
	TestEqual(TEXT("The dropped item is one unit"), Dropped->Quantity, 1);
	TestEqual(TEXT("The dropped item's prompt uses the item name"),
		Dropped->InteractionPrompt.ToString(), FString(TEXT("Pick Up Gem")));
	TestFalse(TEXT("The dropped item is visible"), Dropped->IsHidden());

	// Pick it up again: back to 5, not 9.
	Dropped->OnInteract(Player);
	TestEqual(TEXT("Picking the dropped item up again gives back 5, not 9"),
		Inventory->GetItemCount(Gem), 5);

	// Drop the whole stack, one at a time, then one more.
	int32 DropCount = 0;
	while (Inventory->SpawnItem(Gem, FTransform(FVector(0.0, 300.0 + 100.0 * DropCount, 0.0))))
	{
		if (++DropCount > 10) { break; }
	}
	TestEqual(TEXT("A stack of 5 drops exactly 5 items"), DropCount, 5);
	TestFalse(TEXT("The inventory is empty after dropping everything"), Inventory->HasItem(Gem));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
