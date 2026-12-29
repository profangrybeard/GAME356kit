// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Ordered sequence gates (audit item B4): a wrong step drops the levers back down so the puzzle can
// be started again, and only an input that was just turned on counts as a step.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Interactables/InteractableButton.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableSequenceGate.h"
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

#endif // WITH_DEV_AUTOMATION_TESTS
