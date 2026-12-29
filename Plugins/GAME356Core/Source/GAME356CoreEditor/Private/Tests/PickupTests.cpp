// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// A collected pickup is gone from the world (audit item B9), whether or not bDestroyOnPickup is on:
// hidden, no collision, no prompt.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/KeyInventoryComponent.h"
#include "Interactables/InteractablePickup.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356PickupHidesTest, "GAME356.Pickup.HidesWhenCollected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356PickupHidesTest::RunTest(const FString& Parameters)
{
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AActor* Player = World->SpawnActor<AActor>();
	UKeyInventoryComponent* Keys = NewObject<UKeyInventoryComponent>(Player, TEXT("Keys"));
	Keys->RegisterComponent();
	AActor* Stranger = World->SpawnActor<AActor>(); // no key inventory

	for (const bool bDestroy : { false, true })
	{
		const FString Mode = bDestroy ? TEXT("Destroy on: ") : TEXT("Destroy off: ");
		const FName Tag = bDestroy ? FName(TEXT("Gold")) : FName(TEXT("Iron"));
		AInteractablePickup* Pickup = World->SpawnActor<AInteractablePickup>();
		Pickup->bDestroyOnPickup = bDestroy;
		Pickup->KeyTag = Tag;

		AddExpectedError(TEXT("no KeyInventoryComponent found"), EAutomationExpectedErrorFlags::Contains, 0);
		Pickup->OnInteract(Stranger);
		TestTrue(Mode + TEXT("still there if it couldn't be collected"), !Pickup->IsHidden() && Pickup->CanInteract(Player));

		Pickup->OnInteract(Player);
		TestTrue(Mode + TEXT("key granted"), Keys->HasKey(Tag));
		TestTrue(Mode + TEXT("hidden"), Pickup->IsHidden());
		TestFalse(Mode + TEXT("no collision"), Pickup->GetActorEnableCollision());
		TestFalse(Mode + TEXT("no prompt"), Pickup->CanInteract(Player));
		TestTrue(Mode + TEXT("counts as active"), Pickup->bIsActive);
		TestEqual(Mode + TEXT("set to be destroyed"), Pickup->GetLifeSpan() > 0.0f, bDestroy);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
