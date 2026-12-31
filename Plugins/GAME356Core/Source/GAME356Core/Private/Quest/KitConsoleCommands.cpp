// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Console commands for testing a level. During Play, open the console with ~ and type "kit." to list them.

#include "CoreMinimal.h"
#include "AI/EnemyCharacterBase.h"
#include "Components/HealthComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Quest/QuestActor.h"

namespace
{
	/** Say it in the console and on the screen */
	void Say(FOutputDevice& Out, const FString& Text)
	{
		Out.Log(Text);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 8.0f, FColor::Cyan, Text);
		}
	}

	bool IsPlaying(const UWorld* World, FOutputDevice& Out)
	{
		if (World && World->IsGameWorld())
		{
			return true;
		}
		Out.Log(TEXT("Press Play first, then type this in the game's console (~)."));
		return false;
	}

	/** The quest being played, or else the first one in the level */
	AQuestActor* FindQuest(UWorld* World, FOutputDevice& Out)
	{
		if (!IsPlaying(World, Out))
		{
			return nullptr;
		}
		AQuestActor* First = nullptr;
		for (TActorIterator<AQuestActor> It(World); It; ++It)
		{
			if (It->bIsRunning)
			{
				return *It;
			}
			First = First ? First : *It;
		}
		if (!First)
		{
			Say(Out, TEXT("There's no Quest in this level."));
		}
		return First;
	}

	using FArgs = const TArray<FString>&;
	using FCommand = FAutoConsoleCommandWithWorldArgsAndOutputDevice;
	using FRun = FConsoleCommandWithWorldArgsAndOutputDeviceDelegate;

	FCommand QuestCommand(TEXT("kit.Quest"), TEXT("Show the quest's stages, where it is, and any setup problems."),
		FRun::CreateStatic([](FArgs, UWorld* World, FOutputDevice& Out)
		{
			if (const AQuestActor* Quest = FindQuest(World, Out))
			{
				Say(Out, Quest->Describe());
			}
		}));

	FCommand StageCommand(TEXT("kit.Stage"), TEXT("Jump to a quest stage: kit.Stage 30A. The stages in between are skipped, not played."),
		FRun::CreateStatic([](FArgs Args, UWorld* World, FOutputDevice& Out)
		{
			AQuestActor* Quest = FindQuest(World, Out);
			if (!Quest)
			{
				return;
			}
			if (Args.Num() == 0 || !Quest->SetStage(FName(Args[0])))
			{
				Say(Out, (Args.Num() == 0 ? FString(TEXT("Which stage? For example: kit.Stage 20")) : FString::Printf(TEXT("There's no stage %s."), *Args[0]))
					+ TEXT("\n") + Quest->Describe());
				return;
			}
			Say(Out, FString::Printf(TEXT("Now at stage %s."), *Quest->CurrentStage.ToString()));
		}));

	FCommand NextCommand(TEXT("kit.Next"), TEXT("Finish the current quest stage, as if the player had done it."),
		FRun::CreateStatic([](FArgs, UWorld* World, FOutputDevice& Out)
		{
			if (AQuestActor* Quest = FindQuest(World, Out))
			{
				Quest->FinishStage(NAME_None);
				Say(Out, Quest->bIsComplete ? FString(TEXT("Quest complete.")) : FString::Printf(TEXT("Now at stage %s."), *Quest->CurrentStage.ToString()));
			}
		}));

	FCommand ResetCommand(TEXT("kit.Reset"), TEXT("Start the quest again. Collected keys and won fights stay as they are; stop and press Play for a fresh level."),
		FRun::CreateStatic([](FArgs, UWorld* World, FOutputDevice& Out)
		{
			if (AQuestActor* Quest = FindQuest(World, Out))
			{
				Quest->ResetQuest();
				Say(Out, FString::Printf(TEXT("Quest reset. Now at stage %s."), *Quest->CurrentStage.ToString()));
			}
		}));

	FCommand GodCommand(TEXT("kit.God"), TEXT("Take no damage. Type it again to turn it off."),
		FRun::CreateStatic([](FArgs, UWorld* World, FOutputDevice& Out)
		{
			APawn* Player = IsPlaying(World, Out) ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
			if (Player)
			{
				Player->SetCanBeDamaged(!Player->CanBeDamaged());
				Say(Out, Player->CanBeDamaged() ? TEXT("You can be hurt again.") : TEXT("You take no damage."));
			}
		}));

	FCommand KillAllCommand(TEXT("kit.KillAll"), TEXT("Kill every enemy in the level that's based on EnemyCharacterBase."),
		FRun::CreateStatic([](FArgs, UWorld* World, FOutputDevice& Out)
		{
			if (!IsPlaying(World, Out))
			{
				return;
			}
			int32 Killed = 0;
			for (TActorIterator<AEnemyCharacterBase> It(World); It; ++It)
			{
				if (It->HealthComp && !It->HealthComp->bIsDead)
				{
					It->HealthComp->Kill(UGameplayStatics::GetPlayerPawn(World, 0));
					++Killed;
				}
			}
			Say(Out, FString::Printf(TEXT("Killed %d."), Killed));
		}));
}
