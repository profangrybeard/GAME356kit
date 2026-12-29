// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Sequence gates. Ordered (audit item B4): a wrong step drops the levers back down so the puzzle can
// be started again, and only an input that was just turned on counts as a step.
// Solved gates stay solved when momentary buttons pop up (B5), and inputs that start on count at
// the start of play (B6). Collected pickups keep counting after they are destroyed (B19).

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/KeyInventoryComponent.h"
#include "Interactables/InteractableButton.h"
#include "Interactables/InteractableDoor.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableLight.h"
#include "Interactables/InteractablePickup.h"
#include "Interactables/InteractableSequenceGate.h"
#include "Interactables/InteractableTriggerVolume.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356SequenceTests
{
	AInteractableSequenceGate* MakeOrderedGate(UWorld* World, const TArray<AInteractableBase*>& Inputs)
	{
		AInteractableSequenceGate* Gate = World->SpawnActorDeferred<AInteractableSequenceGate>(
			AInteractableSequenceGate::StaticClass(), FTransform::Identity);
		Gate->SequenceMode = ESequenceMode::OrderedSequence;
		Gate->RequiredInteractables = Inputs;
		Gate->FinishSpawning(FTransform::Identity);
		return Gate;
	}

	void Wait(UWorld* World, float Seconds)
	{
		for (float T = 0.0f; T < Seconds - KINDA_SMALL_NUMBER; T += 0.1f)
		{
			GAME356Tests::TickTimers(World, 0.1f);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356OrderedGateLeversTest, "GAME356.Sequence.OrderedLeversResetAfterWrongStep",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356OrderedGateLeversTest::RunTest(const FString& Parameters)
{
	using namespace GAME356SequenceTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AInteractableLever* A = World->SpawnActor<AInteractableLever>();
	AInteractableLever* B = World->SpawnActor<AInteractableLever>();
	AInteractableLever* C = World->SpawnActor<AInteractableLever>();
	A->bIsReusable = false; // one-use levers have to work again after a reset
	AInteractableSequenceGate* Gate = MakeOrderedGate(World, { A, B, C });
	Wait(World, 0.2f);

	// A, then C: wrong.
	A->OnInteract(nullptr);
	TestEqual(TEXT("Lever A is step 1"), Gate->CurrentSequenceIndex, 1);
	C->OnInteract(nullptr);
	TestEqual(TEXT("Lever C too early resets progress"), Gate->CurrentSequenceIndex, 0);
	TestTrue(TEXT("The wrong lever moves before it drops back"), C->bIsActive);
	Wait(World, 1.0f);
	TestFalse(TEXT("Lever A dropped back"), A->bIsActive);
	TestFalse(TEXT("Lever C dropped back"), C->bIsActive);
	TestEqual(TEXT("Dropping back doesn't count as a step"), Gate->CurrentSequenceIndex, 0);

	// B first: the old lever A must not count as step 1.
	B->OnInteract(nullptr);
	TestEqual(TEXT("Lever B first is still wrong"), Gate->CurrentSequenceIndex, 0);
	Wait(World, 1.0f);

	// The right order solves it.
	A->OnInteract(nullptr);
	B->OnInteract(nullptr);
	TestFalse(TEXT("Not solved after two levers"), Gate->bIsActive);
	C->OnInteract(nullptr);
	TestTrue(TEXT("A, B, C solves the gate"), Gate->bIsActive && Gate->bIsGateSatisfied);
	Wait(World, 1.0f);
	TestTrue(TEXT("Stays solved"), Gate->bIsActive && A->bIsActive && B->bIsActive && C->bIsActive);

	// Lowering a lever un-solves it, and the rest drop so it can be solved again.
	B->OnInteract(nullptr);
	TestFalse(TEXT("Lowering a lever un-solves the gate"), Gate->bIsActive);
	Wait(World, 1.0f);
	TestFalse(TEXT("The other levers drop back"), A->bIsActive || C->bIsActive);
	A->OnInteract(nullptr);
	B->OnInteract(nullptr);
	C->OnInteract(nullptr);
	TestTrue(TEXT("Can be solved a second time"), Gate->bIsActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356OrderedGateButtonsTest, "GAME356.Sequence.OrderedMomentaryButtons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356OrderedGateButtonsTest::RunTest(const FString& Parameters)
{
	using namespace GAME356SequenceTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	TArray<AInteractableBase*> Buttons;
	for (int32 i = 0; i < 3; ++i)
	{
		AInteractableButton* Button = World->SpawnActor<AInteractableButton>();
		Button->bIsMomentary = true;
		Buttons.Add(Button);
	}
	AInteractableSequenceGate* Gate = MakeOrderedGate(World, Buttons);
	Wait(World, 0.2f);

	// A wrong press doesn't swallow a quick restart: momentary buttons need no drop-back time.
	Buttons[1]->OnInteract(nullptr);
	TestEqual(TEXT("Button B first is wrong"), Gate->CurrentSequenceIndex, 0);
	Buttons[0]->OnInteract(nullptr);
	TestEqual(TEXT("Pressing A right after counts"), Gate->CurrentSequenceIndex, 1);
	Wait(World, 3.0f);
	Buttons[1]->OnInteract(nullptr);
	Buttons[2]->OnInteract(nullptr);
	TestTrue(TEXT("A, B, C solves the gate"), Gate->bIsGateSatisfied);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356OrderedGateStaysSolvedTest, "GAME356.Sequence.OrderedStaysSolvedAfterRelease",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356OrderedGateStaysSolvedTest::RunTest(const FString& Parameters)
{
	using namespace GAME356SequenceTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	// Momentary button, then a walk-in volume, then a lever
	AInteractableButton* Button = World->SpawnActor<AInteractableButton>();
	Button->bIsMomentary = true;
	AInteractableButton* LastButton = World->SpawnActor<AInteractableButton>();
	LastButton->bIsMomentary = true;
	AInteractableTriggerVolume* Volume = World->SpawnActor<AInteractableTriggerVolume>();
	AInteractableLever* Lever = World->SpawnActor<AInteractableLever>();
	AInteractableSequenceGate* Gate = MakeOrderedGate(World, { Button, Volume, Lever, LastButton });
	Wait(World, 0.2f);

	Button->OnInteract(nullptr);
	Volume->SetActive(true);  // player walks in...
	Volume->SetActive(false); // ...and out
	Lever->OnInteract(nullptr);
	LastButton->OnInteract(nullptr);
	TestTrue(TEXT("Solved"), Gate->bIsActive);
	Wait(World, 3.0f);
	TestFalse(TEXT("The last button popped back up"), LastButton->bIsActive);
	TestTrue(TEXT("Still solved after the button pops up"), Gate->bIsActive && Gate->bIsGateSatisfied);

	Lever->OnInteract(nullptr);
	TestFalse(TEXT("Lowering the lever still un-solves it"), Gate->bIsActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356GateStartingStateTest, "GAME356.Sequence.ChecksInputsThatStartOn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356GateStartingStateTest::RunTest(const FString& Parameters)
{
	using namespace GAME356SequenceTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	auto MakeGate = [World](ESequenceMode Mode, const TArray<AInteractableBase*>& Inputs)
	{
		AInteractableSequenceGate* Gate = World->SpawnActorDeferred<AInteractableSequenceGate>(
			AInteractableSequenceGate::StaticClass(), FTransform::Identity);
		Gate->SequenceMode = Mode;
		Gate->RequiredInteractables = Inputs;
		return Gate;
	};

	AInteractableLight* LitA = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
	AInteractableLight* LitB = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
	AInteractableLight* Unlit = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
	LitA->bIsLit = true;
	LitB->bIsLit = true;
	Unlit->bIsLit = false;

	AInteractableSequenceGate* AllLit = MakeGate(ESequenceMode::AllActive, { LitA, LitB });
	AInteractableSequenceGate* OneUnlit = MakeGate(ESequenceMode::AllActive, { LitA, Unlit });
	AInteractableSequenceGate* AnyOne = MakeGate(ESequenceMode::MinimumCount, { LitA, Unlit });
	AInteractableSequenceGate* Ordered = MakeGate(ESequenceMode::OrderedSequence, { LitA, LitB });
	AInteractableDoor* Door = World->SpawnActor<AInteractableDoor>();
	AllLit->LinkedInteractables = { Door };

	// Gates begin play before their lights do: the worst case for reading the starting state
	for (AActor* Actor : TArray<AActor*>{ AllLit, OneUnlit, AnyOne, Ordered, LitA, LitB, Unlit })
	{
		Actor->FinishSpawning(FTransform::Identity);
	}
	Wait(World, 0.2f);

	TestTrue(TEXT("All Active: solved at start when every light starts lit"), AllLit->bIsActive);
	TestFalse(TEXT("All Active: its linked door opens"), Door->IsFullyClosed());
	TestFalse(TEXT("All Active: not solved with one light unlit"), OneUnlit->bIsActive);
	TestTrue(TEXT("Minimum Count: solved at start with enough lit"), AnyOne->bIsActive);
	TestFalse(TEXT("Ordered: starting lit isn't a step"), Ordered->bIsActive || Ordered->CurrentSequenceIndex != 0);

	LitB->TurnOff();
	TestFalse(TEXT("All Active: putting a light out un-solves it"), AllLit->bIsActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356GateCollectAllTest, "GAME356.Sequence.CountsCollectedPickups",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356GateCollectAllTest::RunTest(const FString& Parameters)
{
	using namespace GAME356SequenceTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AActor* Player = World->SpawnActor<AActor>();
	NewObject<UKeyInventoryComponent>(Player, TEXT("Keys"))->RegisterComponent();
	auto MakeKey = [World]() { return World->SpawnActor<AInteractablePickup>(); };

	// Wait out the 2 s before a collected pickup is destroyed, then let Unreal clear it from memory
	auto WaitUntilGone = [World]()
	{
		Wait(World, 2.5f);
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	};

	auto MakeGate = [World](ESequenceMode Mode, const TArray<AInteractableBase*>& Inputs)
	{
		AInteractableSequenceGate* Gate = World->SpawnActorDeferred<AInteractableSequenceGate>(
			AInteractableSequenceGate::StaticClass(), FTransform::Identity);
		Gate->SequenceMode = Mode;
		Gate->MinimumRequired = 2;
		Gate->RequiredInteractables = Inputs;
		Gate->FinishSpawning(FTransform::Identity);
		return Gate;
	};

	const TArray<AInteractableBase*> Keys = { MakeKey(), MakeKey(), MakeKey() };
	AInteractableSequenceGate* All = MakeGate(ESequenceMode::AllActive, Keys);
	AInteractableSequenceGate* AnyTwo = MakeGate(ESequenceMode::MinimumCount, Keys);
	AInteractableSequenceGate* Broken = MakeGate(ESequenceMode::AllActive,
		{ World->SpawnActor<AInteractableLever>(), World->SpawnActor<AInteractableLever>() });
	Wait(World, 0.2f);

	All->RequiredInteractables[0]->OnInteract(Player);
	WaitUntilGone();
	TestNull(TEXT("The first key is really gone"), All->RequiredInteractables[0]);
	TestFalse(TEXT("One key isn't enough"), All->bIsActive || AnyTwo->bIsActive);

	All->RequiredInteractables[1]->OnInteract(Player);
	TestFalse(TEXT("All Active: two of three isn't enough"), All->bIsActive);
	TestTrue(TEXT("Minimum Count: two keys solve it"), AnyTwo->bIsActive);
	WaitUntilGone();

	All->RequiredInteractables[2]->OnInteract(Player);
	TestTrue(TEXT("All Active: the third key solves it"), All->bIsActive);
	WaitUntilGone();
	TestTrue(TEXT("All Active: still solved once every key is gone"), All->CheckGateCondition() && All->bIsActive);
	TestTrue(TEXT("Minimum Count: still solved once every key is gone"), AnyTwo->CheckGateCondition() && AnyTwo->bIsActive);

	// A lever destroyed before it was ever pulled doesn't count as pulled
	Broken->RequiredInteractables[0]->Destroy();
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	Broken->RequiredInteractables[1]->OnInteract(nullptr);
	TestFalse(TEXT("An unused input that is destroyed doesn't count"), Broken->bIsActive);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
