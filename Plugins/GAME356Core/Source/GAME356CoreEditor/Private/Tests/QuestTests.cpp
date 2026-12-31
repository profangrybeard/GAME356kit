// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Quests: stages finish when they should, branches go the right way, setup mistakes are reported, and the
// kit.* console commands work. GAME356.Examples.Quest* plays the example quest for real.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AI/EncounterTrigger.h"
#include "AI/EnemyCharacterBase.h"
#include "Components/DialogueComponent.h"
#include "Components/HealthComponent.h"
#include "Components/KeyInventoryComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interactables/InteractableDialogue.h"
#include "Interactables/InteractableDoor.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractablePickup.h"
#include "Interactables/InteractableReadable.h"
#include "Interactables/InteractableTriggerVolume.h"
#include "PlayerCharacterBase.h"
#include "Quest/QuestActor.h"
#include "Quest/QuestTrackerWidget.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356QuestTests
{
	/** A world with a controlled player, so quests can find their flags */
	struct FQuestWorld : GAME356Tests::FTestWorld
	{
		APlayerCharacterBase* Player = nullptr;

		FQuestWorld()
		{
			AddGameMode();
			Player = World->SpawnActor<APlayerCharacterBase>();
			World->SpawnActor<APlayerController>()->Possess(Player);
		}

		void Wait(float Seconds = 0.3f)
		{
			for (float T = 0.0f; T < Seconds - KINDA_SMALL_NUMBER; T += 0.1f)
			{
				GAME356Tests::TickTimers(World, 0.1f);
			}
		}

		AQuestActor* MakeQuest(const TArray<FQuestStage>& Stages)
		{
			AQuestActor* Quest = World->SpawnActorDeferred<AQuestActor>(AQuestActor::StaticClass(), FTransform::Identity);
			Quest->Stages = Stages;
			Quest->FinishSpawning(FTransform::Identity);
			Wait();
			return Quest;
		}
	};

	FQuestFinish By(AInteractableBase* Interactable, const TCHAR* GoTo = TEXT(""))
	{
		FQuestFinish Finish;
		Finish.Interactable = Interactable;
		Finish.GoToStage = FName(GoTo);
		return Finish;
	}

	FQuestFinish ByFlag(const TCHAR* Flag, const TCHAR* GoTo = TEXT(""))
	{
		FQuestFinish Finish = By(nullptr, GoTo);
		Finish.Flag = Flag;
		return Finish;
	}

	FQuestStage Stage(const TCHAR* Number, const TArray<FQuestFinish>& FinishedBy)
	{
		FQuestStage Out;
		Out.Stage = Number;
		Out.Objective = FText::FromString(FString(TEXT("Do ")) + Number);
		Out.JournalEntry = FText::FromString(FString(TEXT("Entry ")) + Number);
		Out.FinishedBy = FinishedBy;
		return Out;
	}

	bool Command(UWorld* World, const TCHAR* Text)
	{
		return IConsoleManager::Get().ProcessUserConsoleInput(Text, *GLog, World);
	}
}

#define GAME356_TEST(ClassName, TestName) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(ClassName, TestName, EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter) \
	bool ClassName::RunTest(const FString& Parameters)

GAME356_TEST(FGAME356QuestStagesTest, "GAME356.Quest.RunsStagesInOrder")
{
	using namespace GAME356QuestTests;
	FQuestWorld W;
	AInteractableLever* First = W.World->SpawnActor<AInteractableLever>();
	AInteractablePickup* Key = W.World->SpawnActor<AInteractablePickup>();
	AInteractableReadable* Note = W.World->SpawnActor<AInteractableReadable>();
	AInteractableDoor* Door = W.World->SpawnActor<AInteractableDoor>(FVector(3000.0, 0.0, 0.0), FRotator::ZeroRotator);
	AActor* Appears = W.World->SpawnActor<AInteractableLever>();
	AActor* Leaves = W.World->SpawnActor<AInteractableLever>();

	// Listed out of order on purpose: the numbers decide
	FQuestStage Last = Stage(TEXT("30"), { By(Note) });
	Last.TurnOn = { Door };
	Last.Show = { Appears };
	Last.Hide = { Leaves };
	AQuestActor* Quest = W.MakeQuest({ Last, Stage(TEXT("10"), { By(First) }), Stage(TEXT("20"), { By(Key) }) });

	TestEqual(TEXT("Starts at the lowest number"), Quest->CurrentStage, FName(TEXT("10")));
	TestEqual(TEXT("Shows its objective"), Quest->GetObjective().ToString(), FString(TEXT("Do 10")));
	TestTrue(TEXT("Hidden until its stage"), Appears->IsHidden() && !Appears->GetActorEnableCollision());

	// The key is collected early and destroys itself. Its stage must still finish when it comes.
	Key->OnInteract(W.Player);
	W.Wait();
	TestEqual(TEXT("A later stage's key doesn't skip ahead"), Quest->CurrentStage, FName(TEXT("10")));
	Key->Destroy();
	W.Wait();

	First->OnInteract(W.Player);
	W.Wait();
	TestEqual(TEXT("The lever finishes 10, and the key already collected finishes 20"), Quest->CurrentStage, FName(TEXT("30")));
	TestTrue(TEXT("Both are done"), Quest->IsStageDone(TEXT("10")) && Quest->IsStageDone(TEXT("20")));
	TestTrue(TEXT("Stage 30 opens its door"), Door->bIsActive || Door->DoorState == EDoorState::Opening);
	TestTrue(TEXT("Stage 30 shows and hides"), !Appears->IsHidden() && Appears->GetActorEnableCollision() && Leaves->IsHidden());

	Note->OnInteract(W.Player);
	W.Wait();
	TestTrue(TEXT("Reading the note completes the quest"), Quest->bIsComplete && !Quest->bIsRunning);
	TestEqual(TEXT("Every journal entry was kept"), Quest->Journal.Num(), 3);

	Quest->ResetQuest();
	W.Wait();
	TestEqual(TEXT("Reset starts again"), Quest->CurrentStage, FName(TEXT("10")));
	TestTrue(TEXT("Reset switches the lever off and hides things again"), !First->bIsActive && Appears->IsHidden() && !Leaves->IsHidden());
	return true;
}

GAME356_TEST(FGAME356QuestBranchTest, "GAME356.Quest.BranchesAndRejoins")
{
	using namespace GAME356QuestTests;
	for (const TCHAR* Route : { TEXT("A"), TEXT("B") })
	{
		FQuestWorld W;
		AInteractableLever* Levers[3];
		for (AInteractableLever*& Lever : Levers) { Lever = W.World->SpawnActor<AInteractableLever>(); }
		AQuestActor* Quest = W.MakeQuest({
			Stage(TEXT("10"), { ByFlag(TEXT("PickedA")), ByFlag(TEXT("PickedB"), TEXT("20B")) }),
			Stage(TEXT("20A"), { By(Levers[0]) }), Stage(TEXT("20B"), { By(Levers[0]) }),
			Stage(TEXT("30A"), { By(Levers[1]) }), Stage(TEXT("30B"), { By(Levers[1]) }),
			Stage(TEXT("40"), { By(Levers[2]) }) });

		W.Player->GetKeyInventory()->AddKey(FName(FString(TEXT("Picked")) + Route));
		W.Wait();
		TestEqual(TEXT("The choice picks the route"), Quest->CurrentStage.ToString(), FString(TEXT("20")) + Route);
		Levers[0]->OnInteract(W.Player);
		W.Wait();
		TestEqual(TEXT("It stays on its route"), Quest->CurrentStage.ToString(), FString(TEXT("30")) + Route);
		Levers[1]->OnInteract(W.Player);
		W.Wait();
		TestEqual(TEXT("The routes rejoin"), Quest->CurrentStage, FName(TEXT("40")));
		Levers[2]->OnInteract(W.Player);
		W.Wait();
		TestTrue(TEXT("Complete"), Quest->bIsComplete);
		TestFalse(TEXT("The other route was never done"), Quest->IsStageDone(FName(FString(TEXT("20")) + (Route[0] == 'A' ? TEXT("B") : TEXT("A")))));
	}
	return true;
}

GAME356_TEST(FGAME356QuestFightTalkTest, "GAME356.Quest.FightsAndTalksCountWhenFinished")
{
	using namespace GAME356QuestTests;
	FQuestWorld W;
	AInteractableDialogue* Speaker = W.World->SpawnActor<AInteractableDialogue>();
	AEncounterTrigger* Fight = W.World->SpawnActor<AEncounterTrigger>(FVector(5000.0, 0.0, 0.0), FRotator::ZeroRotator);
	Fight->EnemyClass = AEnemyCharacterBase::StaticClass();
	Fight->EnemyCount = 1;

	// The same person twice: the first talk must not count for stage 30
	FQuestStage Fighting = Stage(TEXT("20"), { By(Fight) });
	Fighting.TurnOn = { Fight };
	AQuestActor* Quest = W.MakeQuest({ Stage(TEXT("10"), { By(Speaker) }), Fighting, Stage(TEXT("30"), { By(Speaker) }) });

	Speaker->OnInteract(W.Player);
	W.Wait();
	TestEqual(TEXT("Still talking"), Quest->CurrentStage, FName(TEXT("10")));
	Speaker->DialogueComp->CancelDialogue();
	W.Wait();
	TestEqual(TEXT("Walking out doesn't count"), Quest->CurrentStage, FName(TEXT("10")));
	Speaker->OnInteract(W.Player);
	Speaker->DialogueComp->ContinueDialogue();
	W.Wait();
	TestEqual(TEXT("Finishing the talk counts"), Quest->CurrentStage, FName(TEXT("20")));

	TestTrue(TEXT("The stage starts its fight"), Fight->bEncounterActive);
	W.Wait();
	TestEqual(TEXT("A fight that has only started doesn't count"), Quest->CurrentStage, FName(TEXT("20")));
	Fight->SpawnedEnemies[0]->HealthComp->Kill(W.Player);
	W.Wait();
	TestEqual(TEXT("Winning it counts, and the earlier talk doesn't finish 30"), Quest->CurrentStage, FName(TEXT("30")));

	Speaker->OnInteract(W.Player);
	Speaker->DialogueComp->ContinueDialogue();
	W.Wait();
	TestTrue(TEXT("Talking again completes it"), Quest->bIsComplete);
	return true;
}

GAME356_TEST(FGAME356QuestProblemsTest, "GAME356.Quest.ReportsSetupProblems")
{
	using namespace GAME356QuestTests;
	FQuestWorld W;
	AInteractableLever* Lever = W.World->SpawnActor<AInteractableLever>();
	AQuestActor* Quest = W.World->SpawnActorDeferred<AQuestActor>(AQuestActor::StaticClass(), FTransform::Identity);

	auto Expect = [&](const TCHAR* Name, const TArray<FQuestStage>& Stages, const TCHAR* Text)
	{
		Quest->Stages = Stages;
		const FString All = FString::Join(Quest->FindProblems(), TEXT(" | "));
		TestTrue(*FString::Printf(TEXT("%s: got '%s'"), Name, *All), Text ? All.Contains(Text) : All.IsEmpty());
	};
	const FQuestStage End = Stage(TEXT("30"), { By(Lever) });
	Expect(TEXT("Good quest"), { Stage(TEXT("10"), { By(Lever) }), End }, nullptr);
	Expect(TEXT("Good branch"), { Stage(TEXT("10"), { By(Lever, TEXT("20A")), ByFlag(TEXT("F"), TEXT("20B")) }), Stage(TEXT("20A"), { By(Lever) }), Stage(TEXT("20B"), { By(Lever) }), End }, nullptr);
	Expect(TEXT("Empty"), {}, TEXT("no stages"));
	Expect(TEXT("Bad number"), { Stage(TEXT("First"), { By(Lever) }), End }, TEXT("'First' needs a number"));
	Expect(TEXT("Repeated"), { Stage(TEXT("10"), { By(Lever) }), Stage(TEXT("10"), { By(Lever) }), End }, TEXT("two stages called 10"));
	Expect(TEXT("Never finishes"), { Stage(TEXT("10"), {}), End }, TEXT("Stage 10 has nothing in Finished By"));
	Expect(TEXT("Empty entry"), { Stage(TEXT("10"), { By(nullptr) }), End }, TEXT("Stage 10 has an empty entry"));
	Expect(TEXT("Missing stage"), { Stage(TEXT("10"), { By(Lever, TEXT("25")) }), End }, TEXT("goes to 25, which doesn't exist"));
	Expect(TEXT("Branch not filled in"), { Stage(TEXT("10"), { By(Lever) }), Stage(TEXT("20A"), { By(Lever) }), Stage(TEXT("20B"), { By(Lever) }), End }, TEXT("branches after stage 10"));
	Expect(TEXT("Unreachable route"), { Stage(TEXT("10"), { By(Lever, TEXT("20A")) }), Stage(TEXT("20A"), { By(Lever) }), Stage(TEXT("20B"), { By(Lever) }), End }, TEXT("Nothing leads to stage 20B"));

	// A quest that loops back to a stage that's already finished must not hang
	Quest->Stages = { Stage(TEXT("10"), { By(Lever) }), Stage(TEXT("20"), { By(Lever, TEXT("10")) }) };
	Quest->FinishSpawning(FTransform::Identity);
	W.Wait();
	Lever->OnInteract(W.Player);
	W.Wait(1.0f);
	TestTrue(TEXT("Still running"), Quest->bIsRunning);
	return true;
}

GAME356_TEST(FGAME356QuestCommandsTest, "GAME356.Quest.TestCommandsWork")
{
	using namespace GAME356QuestTests;
	FQuestWorld W;
	AInteractableLever* Lever = W.World->SpawnActor<AInteractableLever>();
	AQuestActor* Quest = W.MakeQuest({ Stage(TEXT("10"), { By(Lever, TEXT("20A")), ByFlag(TEXT("F"), TEXT("20B")) }), Stage(TEXT("20A"), { By(Lever) }), Stage(TEXT("20B"), { By(Lever) }) });

	TestTrue(TEXT("kit.Stage exists"), Command(W.World, TEXT("kit.Stage 20b")));
	TestEqual(TEXT("kit.Stage jumps, whatever the case"), Quest->CurrentStage, FName(TEXT("20B")));
	Command(W.World, TEXT("kit.Stage 99"));
	TestEqual(TEXT("A stage that doesn't exist changes nothing"), Quest->CurrentStage, FName(TEXT("20B")));
	Command(W.World, TEXT("kit.Next"));
	TestTrue(TEXT("kit.Next finishes the last stage"), Quest->bIsComplete);
	Command(W.World, TEXT("kit.Reset"));
	TestEqual(TEXT("kit.Reset starts again"), Quest->CurrentStage, FName(TEXT("10")));
	TestTrue(TEXT("kit.Quest runs"), Command(W.World, TEXT("kit.Quest")));
	TestTrue(TEXT("It says where the quest is"), Quest->Describe().Contains(TEXT("at stage 10")));

	UHealthComponent* Health = W.Player->GetHealthComponent();
	Command(W.World, TEXT("kit.God"));
	Health->ApplyDamage(10.0f, nullptr);
	TestEqual(TEXT("kit.God: no damage"), Health->CurrentHealth, Health->MaxHealth);
	Command(W.World, TEXT("kit.God"));
	Health->ApplyDamage(10.0f, nullptr);
	TestEqual(TEXT("kit.God again: damage is back"), Health->CurrentHealth, Health->MaxHealth - 10.0f);

	AEnemyCharacterBase* Enemy = W.World->SpawnActor<AEnemyCharacterBase>();
	Command(W.World, TEXT("kit.KillAll"));
	TestTrue(TEXT("kit.KillAll kills enemies, not the player"), Enemy->HealthComp->bIsDead && !Health->bIsDead);
	return true;
}

GAME356_TEST(FGAME356QuestTrackerTest, "GAME356.Quest.TrackerShowsObjective")
{
	GAME356Tests::FTestWorld TestWorld;
	UQuestTrackerWidget* Tracker = CreateWidget<UQuestTrackerWidget>(TestWorld.World, UQuestTrackerWidget::StaticClass());
	auto T = [](const TCHAR* Text) { return FText::FromString(Text); };
	Tracker->Show(T(TEXT("The Name")), T(TEXT("Find it")), T(TEXT("Dear diary")), false);
	for (const TCHAR* Expected : { TEXT("The Name"), TEXT("Find it"), TEXT("Dear diary") })
	{
		TestTrue(*FString::Printf(TEXT("Shows '%s'"), Expected), Tracker->GetAllText().Contains(Expected));
	}
	Tracker->Show(T(TEXT("The Name")), FText::GetEmpty(), FText::GetEmpty(), true);
	TestTrue(TEXT("Says when it's complete"), Tracker->GetAllText().Contains(TEXT("Quest complete")));
	TestFalse(TEXT("The old entry is gone"), Tracker->GetAllText().Contains(TEXT("diary")));
	TestTrue(TEXT("Never in the way of the mouse"), Tracker->GetVisibility() == ESlateVisibility::HitTestInvisible);
	return true;
}

#undef GAME356_TEST

#endif // WITH_DEV_AUTOMATION_TESTS
