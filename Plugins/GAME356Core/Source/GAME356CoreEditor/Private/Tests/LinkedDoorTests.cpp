// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Doors follow whatever is linked to them (audit items A4, A5, A6): a lever, a sequence gate or a
// dialogue choice turning a door "on" opens it, "off" closes it. Encounters seal their doors during
// the fight and release them on clear.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "TimerManager.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Components/HealthComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/KeyInventoryComponent.h"
#include "AI/EncounterTrigger.h"
#include "AI/EnemyCharacterBase.h"
#include "Interactables/InteractableDoor.h"
#include "Interactables/InteractableInventoryItem.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableLight.h"
#include "Interactables/InteractablePickup.h"
#include "Interactables/InteractableSequenceGate.h"
#include "Interactables/InteractableTrap.h"
#include "Interactables/InteractableTriggerVolume.h"
#include "GAME356TestUtils.h"
#include "GAME356TestActors.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356LinkedDoorTests
{
	AInteractableDoor* MakeDoor(UWorld* World, const FVector& Location, bool bStartOpen = false,
		EDoorLockType Lock = EDoorLockType::None)
	{
		AInteractableDoor* Door = World->SpawnActorDeferred<AInteractableDoor>(
			AInteractableDoor::StaticClass(), FTransform(Location));
		Door->bIsActive = bStartOpen; // pre-opened door
		Door->LockType = Lock;
		Door->InteractionCooldown = 0.0f;
		Door->FinishSpawning(FTransform(Location));
		return Door;
	}

	void FinishDoorAnimation(AInteractableDoor* Door)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			GAME356Tests::TickActor(Door, 0.5f);
		}
	}

	/** Where the door looks for something standing in its swing path (same math as the door). */
	FVector BlockingCheckLocation(const AInteractableDoor* Door)
	{
		FVector LocalOffset = Door->BlockingCheckOffset;
		LocalOffset.X *= Door->GetSwingSideSign();
		return Door->GetActorLocation() + Door->GetActorTransform().TransformVector(LocalOffset);
	}

	void KillAll(AEncounterTrigger* Encounter)
	{
		TArray<AEnemyCharacterBase*> Enemies = Encounter->SpawnedEnemies;
		for (AEnemyCharacterBase* Enemy : Enemies)
		{
			if (Enemy && Enemy->HealthComp)
			{
				Enemy->HealthComp->Kill(nullptr);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356DoorFollowsLeverTest, "GAME356.Door.FollowsLinkedLever",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356DoorFollowsLeverTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LinkedDoorTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;
	AActor* Player = World->SpawnActor<AStaticMeshActor>(FVector(-200.0, 300.0, 0.0), FRotator::ZeroRotator);

	AInteractableDoor* Door = MakeDoor(World, FVector::ZeroVector);
	AInteractableLever* Lever = World->SpawnActor<AInteractableLever>(FVector(0.0, 300.0, 0.0), FRotator::ZeroRotator);
	Lever->LinkedInteractables.Add(Door); // default link mode, propagate off

	Lever->SetLastInteractor(Player);
	Lever->ClearLinkMaster();
	Lever->OnInteract(Player);
	TestTrue(TEXT("Lever on: door starts opening"), Door->IsAnimating());
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Lever on: door ends fully open"), Door->IsFullyOpen());
	TestTrue(TEXT("Lever on: door reports open"), Door->bIsActive);
	TestTrue(TEXT("Lever on: lever is still on"), Lever->bIsActive);

	Lever->OnInteract(Player);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Lever off: door ends fully closed"), Door->IsFullyClosed());
	TestFalse(TEXT("Lever off: door reports closed"), Door->bIsActive);

	// Linked both ways: opening the door by hand flips the lever, and nothing loops.
	Door->LinkedInteractables.Add(Lever);
	Door->SetLastInteractor(Player);
	Door->ClearLinkMaster();
	Door->OnInteract(Player);
	FinishDoorAnimation(Door);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Two-way link: door opened by hand stays open"), Door->IsFullyOpen());
	TestTrue(TEXT("Two-way link: lever follows the door"), Lever->bIsActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356LeverFollowsDoorTest, "GAME356.Door.LeverFollowsDoorUsedByHand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356LeverFollowsDoorTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LinkedDoorTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;
	AActor* Player = World->SpawnActor<AStaticMeshActor>(FVector(-200.0, 300.0, 0.0), FRotator::ZeroRotator);

	// One lever linked one way to two doors, set up before play begins like a placed level.
	AInteractableDoor* Door = MakeDoor(World, FVector::ZeroVector);
	AInteractableDoor* OtherDoor = MakeDoor(World, FVector(0.0, 2000.0, 0.0));
	const FTransform LeverTransform(FVector(0.0, 300.0, 0.0));
	AInteractableLever* Lever = World->SpawnActorDeferred<AInteractableLever>(AInteractableLever::StaticClass(), LeverTransform);
	Lever->LinkedInteractables = { Door, OtherDoor };
	Lever->FinishSpawning(LeverTransform);

	Lever->SetLastInteractor(Player);
	Lever->OnInteract(Player);
	FinishDoorAnimation(Door);
	FinishDoorAnimation(OtherDoor);
	TestTrue(TEXT("Lever on: door open"), Door->IsFullyOpen());
	TestTrue(TEXT("Lever on: lever stays on once the doors finish"), Lever->bIsActive);

	// The player closes the door by hand. The lever follows, and so does the lever's other door.
	Door->OnInteract(Player);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Door closed by hand"), Door->IsFullyClosed());
	TestFalse(TEXT("Lever follows the door closed by hand"), Lever->bIsActive);
	FinishDoorAnimation(OtherDoor);
	TestTrue(TEXT("The lever's other door closes with it"), OtherDoor->IsFullyClosed());

	// So the next pull does something: it opens the doors again.
	Lever->OnInteract(Player);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("The next lever pull opens the door"), Door->IsFullyOpen());
	TestTrue(TEXT("Lever is on"), Lever->bIsActive);

	// Flipping the lever mid-swing still ends with door and lever matching.
	Lever->OnInteract(Player);                // off: door starts closing
	GAME356Tests::TickActor(Door, 0.1f);
	Lever->OnInteract(Player);                // on again before it finishes
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Mid-swing flip: door ends open"), Door->IsFullyOpen());
	TestTrue(TEXT("Mid-swing flip: lever ends on"), Lever->bIsActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356OverridingDoorTest, "GAME356.Door.FollowsLinkWhenBlueprintOverridesOnStateChanged",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356OverridingDoorTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LinkedDoorTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	// A door whose OnStateChanged event is overridden without calling the parent.
	AInteractableDoor* Door = World->SpawnActor<AGAME356TestOverridingDoor>(FVector::ZeroVector, FRotator::ZeroRotator);
	AInteractableLever* Lever = World->SpawnActor<AInteractableLever>(FVector(0.0, 300.0, 0.0), FRotator::ZeroRotator);
	Lever->LinkedInteractables.Add(Door);

	Lever->OnInteract(nullptr);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Linked lever still opens the door"), Door->IsFullyOpen());

	Lever->OnInteract(nullptr);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Linked lever still closes the door"), Door->IsFullyClosed());

	Door->SetActive(true);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Set Active still opens the door"), Door->IsFullyOpen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356DoorSetActiveTest, "GAME356.Door.SetActiveOpensAndCloses",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356DoorSetActiveTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LinkedDoorTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	// What a dialogue choice (or a Blueprint Set Active) does to its linked door
	struct FCase { const TCHAR* Name; EDoorLockType Lock; bool bShouldOpen; };
	const FCase Cases[] = {
		{ TEXT("Unlocked"),   EDoorLockType::None,       true },
		{ TEXT("Locked"),     EDoorLockType::Locked,     true },
		{ TEXT("Barred"),     EDoorLockType::Barred,     true },
		{ TEXT("Decorative"), EDoorLockType::Decorative, false },
	};

	double Y = 0.0;
	for (const FCase& Case : Cases)
	{
		AInteractableDoor* Door = MakeDoor(World, FVector(0.0, Y, 0.0), false, Case.Lock);
		Y += 500.0;

		Door->SetActive(true);
		FinishDoorAnimation(Door);
		TestEqual(FString::Printf(TEXT("%s door: Set Active on opens it"), Case.Name), Door->IsFullyOpen(), Case.bShouldOpen);
		TestEqual(FString::Printf(TEXT("%s door: lock type unchanged"), Case.Name), Door->GetLockType(), Case.Lock);

		if (Case.bShouldOpen)
		{
			Door->SetActive(false);
			FinishDoorAnimation(Door);
			TestTrue(FString::Printf(TEXT("%s door: Set Active off closes it"), Case.Name), Door->IsFullyClosed());
			TestFalse(FString::Printf(TEXT("%s door: reports closed"), Case.Name), Door->bIsActive);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356GateOpensDoorTest, "GAME356.Door.SequenceGateOpensLinkedDoor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356GateOpensDoorTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LinkedDoorTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AInteractableLever* LeverA = World->SpawnActor<AInteractableLever>(FVector(0.0, 300.0, 0.0), FRotator::ZeroRotator);
	AInteractableLever* LeverB = World->SpawnActor<AInteractableLever>(FVector(0.0, 600.0, 0.0), FRotator::ZeroRotator);
	AInteractableDoor* Door = MakeDoor(World, FVector::ZeroVector);

	AInteractableSequenceGate* Gate = World->SpawnActorDeferred<AInteractableSequenceGate>(
		AInteractableSequenceGate::StaticClass(), FTransform::Identity);
	Gate->RequiredInteractables.Add(LeverA);
	Gate->RequiredInteractables.Add(LeverB);
	Gate->SequenceMode = ESequenceMode::AllActive;
	Gate->LinkedInteractables.Add(Door);
	Gate->FinishSpawning(FTransform::Identity);

	LeverA->SetActive(true);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("One of two levers: door stays shut"), Door->IsFullyClosed());

	LeverB->SetActive(true);
	TestTrue(TEXT("Both levers: gate satisfied"), Gate->bIsGateSatisfied);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Both levers: gate's linked door opens"), Door->IsFullyOpen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356DoorCloseWhenClearTest, "GAME356.Door.CloseWaitsForClearDoorway",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356DoorCloseWhenClearTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LinkedDoorTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AInteractableDoor* Door = MakeDoor(World, FVector::ZeroVector, /*bStartOpen=*/true);
	TestTrue(TEXT("Door starts open"), Door->IsFullyOpen());

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACharacter* Blocker = World->SpawnActor<ACharacter>(ACharacter::StaticClass(), BlockingCheckLocation(Door), FRotator::ZeroRotator, Params);
	TestNotNull(TEXT("Someone standing in the doorway"), Blocker);

	Door->SetActive(false);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Blocked: door stays open while someone is in the doorway"), Door->IsFullyOpen());

	GAME356Tests::TickTimers(World, 0.3f);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Still blocked: retry doesn't close it"), Door->IsFullyOpen());
	TestFalse(TEXT("Still blocked: door doesn't announce open (no flip-back)"), Door->bIsActive);

	Blocker->SetActorLocation(FVector(0.0, 5000.0, 0.0));
	GAME356Tests::TickTimers(World, 0.3f);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Doorway clear: door closes on the next retry"), Door->IsFullyClosed());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356EncounterSealsDoorsTest, "GAME356.Encounter.SealsAndReleasesDoors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356EncounterSealsDoorsTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LinkedDoorTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	auto MakeEncounter = [World](const FVector& Location) -> AEncounterTrigger*
	{
		AEncounterTrigger* Encounter = World->SpawnActor<AEncounterTrigger>(Location, FRotator::ZeroRotator);
		Encounter->EnemyClass = AEnemyCharacterBase::StaticClass();
		Encounter->EnemyCount = 2;
		return Encounter;
	};

	// Encounter 1: default settings. An open unlocked door, a closed key-locked door and a torch.
	{
		AInteractableDoor* OpenDoor = MakeDoor(World, FVector(0.0, 0.0, 0.0), /*bStartOpen=*/true);
		AInteractableDoor* KeyDoor = MakeDoor(World, FVector(0.0, 500.0, 0.0), false, EDoorLockType::Locked);
		AInteractableLight* Torch = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
		Torch->bIsLit = false;
		Torch->FinishSpawning(FTransform::Identity);

		AEncounterTrigger* Encounter = MakeEncounter(FVector(1000.0, 0.0, 0.0));
		Encounter->LinkedInteractables = { OpenDoor, KeyDoor, Torch };

		Encounter->StartEncounter();
		TestTrue(TEXT("Started: encounter is on"), Encounter->bEncounterActive);
		TestEqual(TEXT("Started: two enemies spawned"), Encounter->SpawnedEnemies.Num(), 2);
		FinishDoorAnimation(OpenDoor);
		FinishDoorAnimation(KeyDoor);
		TestTrue(TEXT("Started: the open door closes"), OpenDoor->IsFullyClosed());
		TestTrue(TEXT("Started: the locked door stays closed"), KeyDoor->IsFullyClosed());
		TestEqual(TEXT("Started: open door is barred"), OpenDoor->GetLockType(), EDoorLockType::Barred);
		TestEqual(TEXT("Started: locked door is barred"), KeyDoor->GetLockType(), EDoorLockType::Barred);
		TestTrue(TEXT("Started: linked torch lights"), Torch->bIsLit);

		KillAll(Encounter);
		TestFalse(TEXT("Cleared: encounter is off"), Encounter->bEncounterActive);
		TestEqual(TEXT("Cleared: unlocked door is unlocked again"), OpenDoor->GetLockType(), EDoorLockType::None);
		TestEqual(TEXT("Cleared: locked door still needs its key"), KeyDoor->GetLockType(), EDoorLockType::Locked);
		FinishDoorAnimation(OpenDoor);
		TestTrue(TEXT("Cleared: doors stay shut (Open Linked Doors On Clear is off)"), OpenDoor->IsFullyClosed());
		TestFalse(TEXT("Cleared: torch goes out"), Torch->bIsLit);
	}

	// Encounter 2: open the doors on clear, and propagate ticked (used to toggle doors open at start).
	{
		AInteractableDoor* Gate = MakeDoor(World, FVector(0.0, 2000.0, 0.0));
		AEncounterTrigger* Encounter = MakeEncounter(FVector(1000.0, 2000.0, 0.0));
		Encounter->bOpenLinkedDoorsOnClear = true;
		Encounter->bPropagateInteractionToLinked = true;
		Encounter->LinkedInteractables = { Gate };

		Encounter->StartEncounter();
		FinishDoorAnimation(Gate);
		TestTrue(TEXT("Propagate ticked: closed door stays closed when the fight starts"), Gate->IsFullyClosed());
		TestEqual(TEXT("Propagate ticked: door is barred"), Gate->GetLockType(), EDoorLockType::Barred);

		KillAll(Encounter);
		FinishDoorAnimation(Gate);
		TestTrue(TEXT("Open on clear: door opens when the last enemy dies"), Gate->IsFullyOpen());
		TestEqual(TEXT("Open on clear: door is unlocked"), Gate->GetLockType(), EDoorLockType::None);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356LinkPassesPlayerTest, "GAME356.Linking.LockedDoorChecksWhoeverSetItOff",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356LinkPassesPlayerTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LinkedDoorTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FName Key(TEXT("Iron"));
	const FVector Away(0.0, 50000.0, 0.0);
	auto MakeCharacter = [&](bool bWithKey)
	{
		ACharacter* Character = World->SpawnActor<ACharacter>(ACharacter::StaticClass(), Away, FRotator::ZeroRotator, Params);
		UKeyInventoryComponent* Keys = NewObject<UKeyInventoryComponent>(Character, TEXT("Keys"));
		Keys->RegisterComponent();
		NewObject<UInventoryComponent>(Character, TEXT("Items"))->RegisterComponent();
		if (bWithKey) { Keys->AddKey(Key); }
		return Character;
	};
	ACharacter* Player = MakeCharacter(true);
	ACharacter* Stranger = MakeCharacter(false);

	// Each master drives its own locked door, with propagate on
	double NextY = 0.0;
	auto LinkLockedDoor = [&](AInteractableBase* Master)
	{
		NextY += 2000.0;
		AInteractableDoor* Door = MakeDoor(World, FVector(0.0, NextY, 0.0), false, EDoorLockType::Locked);
		Door->RequiredKeyTag = Key;
		Master->bPropagateInteractionToLinked = true;
		Master->LinkedInteractables = { Door };
		return Door;
	};

	const FVector VolumeSpot(20000.0, 0.0, 0.0);
	AInteractableTriggerVolume* Volume = World->SpawnActor<AInteractableTriggerVolume>(VolumeSpot, FRotator::ZeroRotator);
	Volume->ActivationMode = ETriggerActivation::ToggleOnEnter;
	AInteractableDoor* VolumeDoor = LinkLockedDoor(Volume);
	Stranger->SetActorLocation(VolumeSpot);
	TestTrue(TEXT("Trigger volume: door stays shut for someone without the key"), Volume->bIsActive && VolumeDoor->IsFullyClosed());
	Player->SetActorLocation(VolumeSpot);
	TestFalse(TEXT("Trigger volume: door opens for whoever has the key"), VolumeDoor->IsFullyClosed());

	AInteractablePickup* Pickup = World->SpawnActor<AInteractablePickup>();
	AInteractableDoor* PickupDoor = LinkLockedDoor(Pickup);
	Pickup->OnInteract(Player);
	TestFalse(TEXT("Pickup: door opens"), PickupDoor->IsFullyClosed());

	AInteractableInventoryItem* Item = World->SpawnActor<AInteractableInventoryItem>();
	Item->ItemTag = TEXT("Gem");
	AInteractableDoor* ItemDoor = LinkLockedDoor(Item);
	Item->OnInteract(Player);
	TestFalse(TEXT("Inventory item: door opens"), ItemDoor->IsFullyClosed());

	AInteractableTrap* Trap = World->SpawnActor<AInteractableTrap>(FVector(30000.0, 0.0, 0.0), FRotator::ZeroRotator);
	AInteractableDoor* TrapDoor = LinkLockedDoor(Trap);
	Trap->TriggerTrap(Player);
	TestFalse(TEXT("Trap: door opens"), TrapDoor->IsFullyClosed());

	// Nobody known: falls back to the player
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	Controller->SetPawn(Player);
	TestTrue(TEXT("The test world has a player"), UGameplayStatics::GetPlayerPawn(World, 0) == Player);
	AInteractableLever* Input = World->SpawnActor<AInteractableLever>();
	AInteractableSequenceGate* Gate = World->SpawnActorDeferred<AInteractableSequenceGate>(
		AInteractableSequenceGate::StaticClass(), FTransform::Identity);
	Gate->RequiredInteractables = { Input };
	Gate->FinishSpawning(FTransform::Identity);
	AInteractableDoor* GateDoor = LinkLockedDoor(Gate);
	Input->SetActive(true);
	TestTrue(TEXT("Sequence gate: solved"), Gate->bIsActive);
	TestFalse(TEXT("Sequence gate: door opens for the player's key"), GateDoor->IsFullyClosed());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
