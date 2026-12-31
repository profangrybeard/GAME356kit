// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Quest/QuestActor.h"
#include "AI/EncounterTrigger.h"
#include "Components/BillboardComponent.h"
#include "Components/DialogueComponent.h"
#include "Components/KeyInventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interactables/InteractableDialogue.h"
#include "Interactables/InteractablePickup.h"
#include "Interactables/InteractableInventoryItem.h"
#include "Kismet/GameplayStatics.h"
#include "Quest/QuestTrackerWidget.h"
#include "TimerManager.h"

AQuestActor::AQuestActor()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	// Something to click on in the editor
	if (UBillboardComponent* Icon = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Icon")))
	{
		Icon->SetupAttachment(RootComponent);
		Icon->bIsScreenSizeScaled = true;
	}
#endif
}

void AQuestActor::BeginPlay()
{
	Super::BeginPlay();

	Prepare();

	const TArray<FString> Problems = FindProblems();
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogTemp, Warning, TEXT("Quest [%s]: %s"), *QuestName.ToString(), *Problem);
	}
	if (Problems.Num() > 0 && GEngine && GetWorld()->IsPlayInEditor())
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 15.0f, FColor::Orange, FString::Printf(
			TEXT("The quest '%s' has %d setup problem(s). Open the console (~) and type kit.Quest to see them."), *QuestName.ToString(), Problems.Num()));
	}

	// The timer also catches what has no event of its own: flags, won fights, destroyed pickups
	GetWorldTimerManager().SetTimer(CheckTimer, this, &AQuestActor::CheckStage, 0.1f, true);

	if (bStartOnPlay)
	{
		// Wait a tick for everything else to begin play: doors have to be ready to open
		GetWorldTimerManager().SetTimerForNextTick(this, &AQuestActor::StartQuest);
	}
}

void AQuestActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Tracker)
	{
		Tracker->RemoveFromParent();
		Tracker = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AQuestActor::Prepare()
{
	LastSeenDone.Reset();
	for (const FQuestStage& Stage : Stages)
	{
		LastSeenDone.AddDefaulted_GetRef().Init(false, Stage.FinishedBy.Num());

		for (const FQuestFinish& Finish : Stage.FinishedBy)
		{
			if (Finish.Interactable)
			{
				Finish.Interactable->OnActiveStateChanged.AddUniqueDynamic(this, &AQuestActor::OnInputChanged);
			}
			if (const AInteractableDialogue* Speaker = Cast<AInteractableDialogue>(Finish.Interactable))
			{
				Speaker->DialogueComp->OnDialogueEnded.AddUniqueDynamic(this, &AQuestActor::OnTalkEnded);
			}
		}
		for (AActor* Actor : Stage.Show)
		{
			SetShown(Actor, false);
		}
	}
}

void AQuestActor::StartQuest()
{
	if (!bIsRunning && !bIsComplete)
	{
		SetStage(FirstStage());
	}
}

bool AQuestActor::SetStage(FName Stage)
{
	const FQuestStage* Found = FindStage(Stage);
	if (!Found)
	{
		return false;
	}
	if (bIsRunning && CurrentStage != Stage)
	{
		DoneStages.AddUnique(CurrentStage);
	}
	StartStage(*Found);
	return true;
}

void AQuestActor::FinishStage(FName GoToStage)
{
	if (!bIsRunning)
	{
		return;
	}

	const FName Next = GoToStage.IsNone() ? NextStage(CurrentStage) : GoToStage;
	if (Next.IsNone())
	{
		Complete();
	}
	else if (!SetStage(Next))
	{
		UE_LOG(LogTemp, Warning, TEXT("Quest [%s]: stage %s goes to %s, which isn't one of its stages, so the quest is stuck."),
			*QuestName.ToString(), *CurrentStage.ToString(), *Next.ToString());
	}
}

void AQuestActor::StartStage(const FQuestStage& StageToStart)
{
	// A copy, because a Blueprint reacting to the stage could change the list
	const FQuestStage Stage = StageToStart;
	{
		// Turning things on below can finish this stage or another. The next check picks that up.
		TGuardValue<bool> Guard(bIsChanging, true);

		bIsRunning = true;
		bIsComplete = false;
		CurrentStage = Stage.Stage;
		DoneStages.Remove(Stage.Stage);
		if (!Stage.JournalEntry.IsEmpty())
		{
			Journal.Add(Stage.JournalEntry);
		}

		for (AActor* Actor : Stage.Show)
		{
			SetShown(Actor, true);
		}
		for (AActor* Actor : Stage.Hide)
		{
			SetShown(Actor, false);
		}

		AActor* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		for (AInteractableBase* Linked : Stage.TurnOff)
		{
			if (Linked)
			{
				Linked->SetLastInteractor(Player);
				Linked->SetActive(false);
			}
		}
		for (AInteractableBase* Linked : Stage.TurnOn)
		{
			if (AEncounterTrigger* Encounter = Cast<AEncounterTrigger>(Linked))
			{
				Encounter->StartEncounter();
			}
			else if (Linked)
			{
				Linked->SetLastInteractor(Player);
				Linked->SetActive(true);
			}
		}
	}

	UpdateTracker(Stage.JournalEntry);
	OnStageStarted(Stage.Stage);
	OnQuestStageStarted.Broadcast(this, Stage.Stage);
}

void AQuestActor::Complete()
{
	DoneStages.AddUnique(CurrentStage);
	CurrentStage = NAME_None;
	bIsRunning = false;
	bIsComplete = true;

	UpdateTracker(FText::GetEmpty());
	OnQuestCompleted();
	OnQuestFinished.Broadcast(this);
}

void AQuestActor::ResetQuest()
{
	{
		TGuardValue<bool> Guard(bIsChanging, true);
		AActor* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		UKeyInventoryComponent* Keys = Player ? Player->FindComponentByClass<UKeyInventoryComponent>() : nullptr;

		for (const FQuestStage& Stage : Stages)
		{
			for (const FQuestFinish& Finish : Stage.FinishedBy)
			{
				if (Keys && !Finish.Flag.IsNone())
				{
					Keys->RemoveKey(Finish.Flag);
				}
				// Like a sequence gate's reset. A collected pickup has nothing left to switch off.
				AInteractableBase* Input = Finish.Interactable;
				if (IsValid(Input) && !Input->IsA<AEncounterTrigger>() && !Input->IsA<AInteractablePickup>() && !Input->IsA<AInteractableInventoryItem>())
				{
					Input->bHasBeenUsed = false;
					Input->SetActive(false);
					if (const AInteractableDialogue* Speaker = Cast<AInteractableDialogue>(Input))
					{
						Speaker->DialogueComp->bHasBeenCompleted = false;
					}
				}
			}
			for (AActor* Actor : Stage.Hide)
			{
				SetShown(Actor, true);
			}
		}

		bIsRunning = false;
		bIsComplete = false;
		CurrentStage = NAME_None;
		DoneStages.Reset();
		Journal.Reset();
		Prepare(); // hides what later stages show
	}
	StartQuest();
}

// ---- Finishing stages ----

void AQuestActor::OnTalkEnded(UDialogueComponent* DialogueComp)
{
	if (DialogueComp && DialogueComp->WasLastTalkFinished())
	{
		TGuardValue<TWeakObjectPtr<UDialogueComponent>> Guard(JustFinishedTalk, DialogueComp);
		CheckStage();
	}
}

void AQuestActor::CheckStage()
{
	if (bIsChanging)
	{
		return;
	}
	RememberInputs();

	if (bIsRunning && bShowTracker && !Tracker)
	{
		UpdateTracker(FText::GetEmpty()); // there was no player to show it to yet
	}

	const int32 Index = bIsRunning ? Stages.IndexOfByPredicate([this](const FQuestStage& Stage) { return Stage.Stage == CurrentStage; }) : INDEX_NONE;
	if (!Stages.IsValidIndex(Index))
	{
		return;
	}

	for (int32 i = 0; i < Stages[Index].FinishedBy.Num(); ++i)
	{
		const FQuestFinish& Finish = Stages[Index].FinishedBy[i];
		const bool bSeenDone = LastSeenDone.IsValidIndex(Index) && LastSeenDone[Index].IsValidIndex(i) && LastSeenDone[Index][i];
		if (IsDone(Finish) || bSeenDone)
		{
			// One stage per check, so a loop of finished stages can't hang the game
			FinishStage(FName(Finish.GoToStage));
			return;
		}
	}
}

void AQuestActor::RememberInputs()
{
	for (int32 s = 0; s < Stages.Num() && s < LastSeenDone.Num(); ++s)
	{
		for (int32 i = 0; i < Stages[s].FinishedBy.Num() && i < LastSeenDone[s].Num(); ++i)
		{
			const FQuestFinish& Finish = Stages[s].FinishedBy[i];
			if (IsValid(Finish.Interactable))
			{
				LastSeenDone[s][i] = IsDone(Finish);
			}
		}
	}
}

bool AQuestActor::IsDone(const FQuestFinish& Finish) const
{
	if (!Finish.Flag.IsNone() && PlayerHasFlag(Finish.Flag))
	{
		return true;
	}

	const AInteractableBase* Input = Finish.Interactable;
	if (!IsValid(Input))
	{
		return false;
	}
	if (const AEncounterTrigger* Encounter = Cast<AEncounterTrigger>(Input))
	{
		return Encounter->bHasBeenCleared; // on means the fight has only started
	}
	if (const AInteractableDialogue* Speaker = Cast<AInteractableDialogue>(Input))
	{
		// A talk from an earlier stage doesn't count, unless they have nothing more to say
		return JustFinishedTalk == Speaker->DialogueComp || (Speaker->DialogueComp->bHasBeenCompleted && !Speaker->CanInteract(nullptr) && Speaker->bIsEnabled);
	}
	// Something used up before its stage came can't be used again, so it counts
	return Input->bIsActive || (!Input->bIsReusable && Input->bHasBeenUsed);
}

bool AQuestActor::PlayerHasFlag(FName Flag) const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const UKeyInventoryComponent* Keys = Player ? Player->FindComponentByClass<UKeyInventoryComponent>() : nullptr;
	return Keys && Keys->HasKey(Flag);
}

void AQuestActor::SetShown(AActor* Actor, bool bShown)
{
	if (Actor)
	{
		Actor->SetActorHiddenInGame(!bShown);
		Actor->SetActorEnableCollision(bShown);
	}
}

// ---- Stage numbers ----

bool AQuestActor::ParseStage(FName Stage, int32& OutNumber, FString& OutLetter)
{
	const FString Text = Stage.IsNone() ? FString() : Stage.ToString().TrimStartAndEnd();
	int32 Digits = 0;
	while (Digits < Text.Len() && FChar::IsDigit(Text[Digits]))
	{
		++Digits;
	}
	OutNumber = Digits > 0 && Digits < 9 ? FCString::Atoi(*Text.Left(Digits)) : INDEX_NONE;
	OutLetter = Text.Mid(Digits).ToUpper();
	return OutNumber != INDEX_NONE && (OutLetter.IsEmpty() || (OutLetter.Len() == 1 && FChar::IsAlpha(OutLetter[0])));
}

const FQuestStage* AQuestActor::FindStage(FName Stage) const
{
	return Stage.IsNone() ? nullptr : Stages.FindByPredicate([Stage](const FQuestStage& Entry) { return Entry.Stage == Stage; });
}

FName AQuestActor::FirstStage() const
{
	return NextStage(NAME_None);
}

FName AQuestActor::NextStage(FName After, bool* OutAmbiguous) const
{
	int32 AfterNumber = INDEX_NONE;
	FString AfterLetter;
	ParseStage(After, AfterNumber, AfterLetter);

	// The lowest number above this one
	int32 Lowest = MAX_int32;
	for (const FQuestStage& Entry : Stages)
	{
		int32 Number;
		FString Letter;
		if (ParseStage(Entry.Stage, Number, Letter) && Number > AfterNumber)
		{
			Lowest = FMath::Min(Lowest, Number);
		}
	}

	// If that number is a branch, stay on the same route: 30A goes to 40A
	FName First;
	FName SameRoute;
	int32 Count = 0;
	for (const FQuestStage& Entry : Stages)
	{
		int32 Number;
		FString Letter;
		if (ParseStage(Entry.Stage, Number, Letter) && Number == Lowest)
		{
			++Count;
			First = First.IsNone() ? Entry.Stage : First;
			if (Letter == AfterLetter)
			{
				SameRoute = Entry.Stage;
			}
		}
	}
	if (OutAmbiguous)
	{
		*OutAmbiguous = Count > 1 && SameRoute.IsNone();
	}
	return SameRoute.IsNone() ? First : SameRoute;
}

// ---- What the player and testers see ----

FText AQuestActor::GetObjective() const
{
	const FQuestStage* Stage = bIsRunning ? FindStage(CurrentStage) : nullptr;
	return Stage ? Stage->Objective : FText::GetEmpty();
}

void AQuestActor::UpdateTracker(const FText& NewEntry)
{
	if (!bShowTracker)
	{
		return;
	}
	if (!Tracker)
	{
		APlayerController* Controller = GetWorld()->GetFirstPlayerController();
		if (!Controller || !Controller->IsLocalPlayerController())
		{
			return;
		}
		Tracker = CreateWidget<UQuestTrackerWidget>(Controller, UQuestTrackerWidget::StaticClass());
		if (!Tracker)
		{
			return;
		}
	}

	// A tracker made late still shows the entry the player missed
	const FQuestStage* Stage = FindStage(CurrentStage);
	Tracker->Show(QuestName, GetObjective(), NewEntry.IsEmpty() && Stage ? Stage->JournalEntry : NewEntry, bIsComplete);
	if (!Tracker->IsInViewport())
	{
		Tracker->AddToViewport(10); // under notes and dialogue
	}
}

TArray<FString> AQuestActor::FindProblems() const
{
	TArray<FString> Problems;
	if (Stages.Num() == 0)
	{
		Problems.Add(TEXT("It has no stages. Add some under Stages in the Details panel."));
		return Problems;
	}

	TSet<FName> Seen;
	TMap<FName, TArray<FName>> LeadsTo;
	for (const FQuestStage& Stage : Stages)
	{
		const FString Name = Stage.Stage.IsNone() ? TEXT("(empty)") : Stage.Stage.ToString();
		int32 Number;
		FString Letter;
		if (!ParseStage(Stage.Stage, Number, Letter))
		{
			Problems.Add(FString::Printf(TEXT("Stage '%s' needs a number, or a number and one letter: 30 or 30A."), *Name));
			continue;
		}
		bool bRepeated = false;
		Seen.Add(Stage.Stage, &bRepeated);
		if (bRepeated)
		{
			Problems.Add(FString::Printf(TEXT("There are two stages called %s. Only the first is used."), *Name));
			continue;
		}

		if (Stage.FinishedBy.Num() == 0)
		{
			Problems.Add(FString::Printf(TEXT("Stage %s has nothing in Finished By, so it only ends if a Blueprint calls Finish Stage."), *Name));
		}
		for (const FQuestFinish& Finish : Stage.FinishedBy)
		{
			if (!Finish.Interactable && Finish.Flag.IsNone())
			{
				Problems.Add(FString::Printf(TEXT("Stage %s has an empty entry in Finished By. Pick an Interactable or type a Flag."), *Name));
			}
			if (Finish.GoToStage.IsNone())
			{
				bool bAmbiguous = false;
				const FName Next = NextStage(Stage.Stage, &bAmbiguous);
				if (bAmbiguous)
				{
					Problems.Add(FString::Printf(TEXT("The quest branches after stage %s. Fill in Go To Stage, or it always goes to %s."), *Name, *Next.ToString()));
				}
				LeadsTo.FindOrAdd(Stage.Stage).AddUnique(Next);
			}
			else if (!FindStage(Finish.GoToStage))
			{
				Problems.Add(FString::Printf(TEXT("Stage %s goes to %s, which doesn't exist."), *Name, *Finish.GoToStage.ToString()));
			}
			else
			{
				LeadsTo.FindOrAdd(Stage.Stage).AddUnique(Finish.GoToStage);
			}
		}
		if (Stage.FinishedBy.Num() == 0)
		{
			LeadsTo.FindOrAdd(Stage.Stage).AddUnique(NextStage(Stage.Stage));
		}
	}

	// Follow every route from the start
	TSet<FName> Reached;
	TArray<FName> ToVisit = { FirstStage() };
	while (ToVisit.Num() > 0)
	{
		const FName Stage = ToVisit.Pop();
		bool bBeenHere = false;
		Reached.Add(Stage, &bBeenHere);
		if (const TArray<FName>* Next = bBeenHere ? nullptr : LeadsTo.Find(Stage))
		{
			ToVisit.Append(*Next);
		}
	}
	for (const FName Stage : Seen)
	{
		if (!Reached.Contains(Stage))
		{
			Problems.Add(FString::Printf(TEXT("Nothing leads to stage %s. Set Go To Stage to %s on the stage before it."), *Stage.ToString(), *Stage.ToString()));
		}
	}
	return Problems;
}

FString AQuestActor::Describe() const
{
	FString Out = FString::Printf(TEXT("%s: %s\n"), *QuestName.ToString(),
		bIsComplete ? TEXT("complete") : bIsRunning ? *FString::Printf(TEXT("at stage %s"), *CurrentStage.ToString()) : TEXT("not started"));
	for (const FQuestStage& Stage : Stages)
	{
		Out += FString::Printf(TEXT("  %s %s  %s\n"),
			bIsRunning && Stage.Stage == CurrentStage ? TEXT("[now] ") : IsStageDone(Stage.Stage) ? TEXT("[done]") : TEXT("[    ]"),
			*Stage.Stage.ToString(), *Stage.Objective.ToString());
	}
	for (const FString& Problem : FindProblems())
	{
		Out += TEXT("  Problem: ") + Problem + TEXT("\n");
	}
	return Out;
}
