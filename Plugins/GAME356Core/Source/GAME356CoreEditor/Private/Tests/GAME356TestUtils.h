// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Shared helpers for GAME356 automation tests.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "TimerManager.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356Tests
{
	/** A throwaway game world, begun play, torn down when this goes out of scope. */
	struct FTestWorld
	{
		UWorld* World = nullptr;

		FTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("G356_TestWorld"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			// With no game mode, UWorld::BeginPlay never marks play as begun, so spawned actors
			// would never get BeginPlay (sequence gates bind their listeners there). Do what the
			// game mode's StartPlay would.
			if (!World->HasBegunPlay())
			{
				World->GetWorldSettings()->NotifyBeginPlay();
			}
		}

		~FTestWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/** Give the world a game mode. Pawns ignore all damage without one. */
		void AddGameMode()
		{
			World->SetGameInstance(NewObject<UGameInstance>(GEngine));
			World->GetWorldSettings()->DefaultGameMode = AGameModeBase::StaticClass();
			World->SetGameMode(FURL());
		}

		FTestWorld(const FTestWorld&) = delete;
		FTestWorld& operator=(const FTestWorld&) = delete;
	};

	/** Advance one actor by DeltaSeconds (tests don't run the world tick). */
	inline void TickActor(AActor* Actor, float DeltaSeconds)
	{
		Actor->Tick(DeltaSeconds);
	}

	/** Advance the world's timers. The timer manager only ticks once per engine frame, so step the frame counter. */
	inline void TickTimers(UWorld* World, float DeltaSeconds)
	{
		++GFrameCounter;
		World->GetTimerManager().Tick(DeltaSeconds);
	}
}

#endif // WITH_DEV_AUTOMATION_TESTS
