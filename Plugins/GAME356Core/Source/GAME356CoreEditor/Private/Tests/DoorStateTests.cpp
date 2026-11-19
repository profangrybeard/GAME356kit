// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Doors report open/closed to the rest of the kit (audit item A3), and mutually linked
// interactables don't toggle each other forever.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/StaticMeshActor.h"
#include "Interactables/InteractableDoor.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableLight.h"
#include "Interactables/InteractableSequenceGate.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356DoorStateTests
{
	AInteractableDoor* MakeDoor(UWorld* World, const FVector& Location = FVector::ZeroVector)
	{
		AInteractableDoor* Door = World->SpawnActor<AInteractableDoor>(Location, FRotator::ZeroRotator);
		Door->InteractionCooldown = 0.0f; // so a cooldown can't hide a toggle loop
		return Door;
	}

	/** Run the door's animation well past OpenDuration. */
	void FinishDoorAnimation(AInteractableDoor* Door)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			GAME356Tests::TickActor(Door, 0.5f);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356DoorReportsToGateTest, "GAME356.Door.ReportsStateToSequenceGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356DoorReportsToGateTest::RunTest(const FString& Parameters)
{
	using namespace GAME356DoorStateTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AInteractableDoor* Door = MakeDoor(World);

	// The gate binds to its required interactables in BeginPlay, so set them before spawning finishes.
	AInteractableSequenceGate* Gate = World->SpawnActorDeferred<AInteractableSequenceGate>(
		AInteractableSequenceGate::StaticClass(), FTransform::Identity);
	Gate->RequiredInteractables.Add(Door);
	Gate->SequenceMode = ESequenceMode::AllActive;
	Gate->bResetOnDeactivation = true;
	Gate->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("Gate has begun play"), Gate->HasActorBegunPlay());
	TestTrue(TEXT("Gate is listening to the door"), Door->OnActiveStateChanged.IsBound());

	Door->OpenDoor(nullptr);
	GAME356Tests::TickActor(Door, 0.2f);
	TestFalse(TEXT("A door that's still opening doesn't count as open"), Gate->bIsGateSatisfied);

	FinishDoorAnimation(Door);
	TestTrue(TEXT("Door is fully open"), Door->IsFullyOpen());
	TestTrue(TEXT("Door reports active when fully open"), Door->bIsActive);
	TestTrue(TEXT("Gate requiring the door is satisfied once the door is open"), Gate->bIsGateSatisfied);
	TestTrue(TEXT("Gate itself turns active"), Gate->bIsActive);

	Door->CloseDoor();
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Door is fully closed"), Door->IsFullyClosed());
	TestFalse(TEXT("Door reports inactive when fully closed"), Door->bIsActive);
	TestFalse(TEXT("Gate un-satisfies when the door closes (bResetOnDeactivation)"), Gate->bIsGateSatisfied);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356DoorUpdatesLinkedTest, "GAME356.Door.UpdatesLinkedInteractables",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356DoorUpdatesLinkedTest::RunTest(const FString& Parameters)
{
	using namespace GAME356DoorStateTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AInteractableLight* Light = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
	Light->bIsLit = false;
	Light->FinishSpawning(FTransform::Identity);

	AInteractableDoor* Door = MakeDoor(World);
	Door->LinkedInteractables.Add(Light); // default link mode: the light mirrors the door

	Door->OpenDoor(nullptr);
	FinishDoorAnimation(Door);
	TestTrue(TEXT("Linked light turns on when the door finishes opening"), Light->bIsLit);

	Door->CloseDoor();
	FinishDoorAnimation(Door);
	TestFalse(TEXT("Linked light turns off when the door finishes closing"), Light->bIsLit);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356MutualLinkTest, "GAME356.Linking.MutualPropagateDoesNotLoop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356MutualLinkTest::RunTest(const FString& Parameters)
{
	using namespace GAME356DoorStateTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;
	AActor* Player = World->SpawnActor<AStaticMeshActor>(FVector(-200.0, 0.0, 0.0), FRotator::ZeroRotator);

	// A lever and a door linked to each other, both with bPropagateInteractionToLinked.
	auto MakePair = [World](AInteractableLever*& OutLever, AInteractableDoor*& OutDoor)
	{
		OutLever = World->SpawnActor<AInteractableLever>(FVector(0.0, 300.0, 0.0), FRotator::ZeroRotator);
		OutDoor = MakeDoor(World);
		OutLever->LinkedInteractables.Add(OutDoor);
		OutLever->bPropagateInteractionToLinked = true;
		OutDoor->LinkedInteractables.Add(OutLever);
		OutDoor->bPropagateInteractionToLinked = true;
	};

	// Case 1: the player pulls the lever, which opens the door. When the door finishes opening it must
	// not propagate back to the lever (which would flip the lever, which would close the door, ...).
	{
		AInteractableLever* Lever; AInteractableDoor* Door;
		MakePair(Lever, Door);
		Lever->SetLastInteractor(Player);
		Lever->ClearLinkMaster();
		Lever->OnInteract(Player);
		FinishDoorAnimation(Door);
		TestTrue(TEXT("Lever pull: door opened"), Door->IsFullyOpen());
		TestTrue(TEXT("Lever pull: lever stays on"), Lever->bIsActive);
		FinishDoorAnimation(Door);
		FinishDoorAnimation(Door);
		TestTrue(TEXT("Lever pull: door is still open later (no toggle loop)"), Door->IsFullyOpen());
		TestTrue(TEXT("Lever pull: lever is still on later"), Lever->bIsActive);
	}

	// Case 2: the player opens the door directly. The door drives the lever once, and the lever
	// must not drive the door closed again.
	{
		AInteractableLever* Lever; AInteractableDoor* Door;
		MakePair(Lever, Door);
		Door->SetLastInteractor(Player);
		Door->ClearLinkMaster();
		Door->OnInteract(Player);
		FinishDoorAnimation(Door);
		TestTrue(TEXT("Direct open: door opened"), Door->IsFullyOpen());
		TestTrue(TEXT("Direct open: linked lever followed"), Lever->bIsActive);
		FinishDoorAnimation(Door);
		FinishDoorAnimation(Door);
		TestTrue(TEXT("Direct open: door is still open later (no toggle loop)"), Door->IsFullyOpen());
		TestTrue(TEXT("Direct open: lever is still on later"), Lever->bIsActive);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
