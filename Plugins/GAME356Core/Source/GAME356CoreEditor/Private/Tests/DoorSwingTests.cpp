// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Automation tests for AInteractableDoor swing direction.
// Run headless:
//   UnrealEditor-Cmd <uproject> -ExecCmds="Automation RunTests GAME356; Quit" -unattended -nullrhi -nosplash

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Interactables/InteractableDoor.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356DoorTests
{
	/** A throwaway game world that is torn down when this goes out of scope. */
	struct FTestWorld
	{
		UWorld* World = nullptr;

		FTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("G356_DoorTestWorld"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
		}

		~FTestWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
	};

	struct FDoorRig
	{
		AInteractableDoor* Door = nullptr;
		USceneComponent* Hinge = nullptr;     // what DoorBase rotates (its "Door" component)
		UStaticMeshComponent* Panel = nullptr;
	};

	/** Door at the origin facing +X, with a 120 cm panel extending to local +Y (PanelSide 1) or -Y (PanelSide -1). */
	FDoorRig MakeDoor(UWorld* World, int32 PanelSide)
	{
		FDoorRig Rig;
		Rig.Door = World->SpawnActor<AInteractableDoor>(FVector::ZeroVector, FRotator::ZeroRotator);

		Rig.Hinge = NewObject<USceneComponent>(Rig.Door, TEXT("Hinge"));
		Rig.Hinge->SetupAttachment(Rig.Door->GetRootComponent());
		Rig.Hinge->RegisterComponent();

		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		Rig.Panel = NewObject<UStaticMeshComponent>(Rig.Door, TEXT("Panel"));
		Rig.Panel->SetStaticMesh(Cube);
		Rig.Panel->SetupAttachment(Rig.Hinge);
		Rig.Panel->RegisterComponent();
		// Engine cube is 100 cm centered on its pivot: this spans Y 0..120 (or -120..0), Z 0..200.
		Rig.Panel->SetRelativeLocation(FVector(0.0, PanelSide * 60.0, 100.0));
		Rig.Panel->SetRelativeScale3D(FVector(0.1, 1.2, 2.0));
		return Rig;
	}

	AActor* MakePlayer(UWorld* World, double X)
	{
		const FVector Location(X, 30.0, 0.0);
		return World->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
	}

	/** Open the door, rotate the hinge to the fully open angle the way DoorBase does, and report which X side the panel ended up on. */
	int32 OpenAndMeasureSide(FDoorRig& Rig, AActor* Player)
	{
		Rig.Door->OpenDoor(Player);
		Rig.Hinge->SetRelativeRotation(FRotator(0.0, Rig.Door->OpenAngle * Rig.Door->CurrentOpenDirectionSign, 0.0));
		Rig.Panel->UpdateBounds();
		const double PanelX = Rig.Panel->Bounds.Origin.X - Rig.Door->GetActorLocation().X;
		return PanelX > 0.0 ? 1 : -1;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356DoorSwingTest, "GAME356.Door.SwingDirection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356DoorSwingTest::RunTest(const FString& Parameters)
{
	using namespace GAME356DoorTests;
	FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	struct FCase
	{
		const TCHAR* Name;
		EDoorOpenDirection Mode;
		bool bInvert;
		int32 PanelSide;
		double PlayerX;
		int32 ExpectedSide; // 1 = panel ends on the door's front (+X) side
	};

	const FCase Cases[] = {
		// Away From Player: the panel ends on the side opposite the player, for both left- and right-hand doors.
		{ TEXT("Away, panel -Y, player front"),  EDoorOpenDirection::AwayFromPlayer, false, -1,  200.0, -1 },
		{ TEXT("Away, panel -Y, player behind"), EDoorOpenDirection::AwayFromPlayer, false, -1, -200.0,  1 },
		{ TEXT("Away, panel +Y, player front"),  EDoorOpenDirection::AwayFromPlayer, false,  1,  200.0, -1 },
		{ TEXT("Away, panel +Y, player behind"), EDoorOpenDirection::AwayFromPlayer, false,  1, -200.0,  1 },
		// Toward Player
		{ TEXT("Toward, panel -Y, player front"), EDoorOpenDirection::TowardPlayer, false, -1,  200.0,  1 },
		{ TEXT("Toward, panel +Y, player front"), EDoorOpenDirection::TowardPlayer, false,  1,  200.0,  1 },
		{ TEXT("Toward, panel +Y, player behind"),EDoorOpenDirection::TowardPlayer, false,  1, -200.0, -1 },
		// Fixed directions ignore the player.
		{ TEXT("Forward, panel -Y"),  EDoorOpenDirection::Forward,  false, -1, -200.0,  1 },
		{ TEXT("Forward, panel +Y"),  EDoorOpenDirection::Forward,  false,  1, -200.0,  1 },
		{ TEXT("Backward, panel +Y"), EDoorOpenDirection::Backward, false,  1,  200.0, -1 },
		// bInvertSwing flips the result.
		{ TEXT("Away inverted, panel +Y, player front"), EDoorOpenDirection::AwayFromPlayer, true, 1, 200.0, 1 },
	};

	for (const FCase& Case : Cases)
	{
		FDoorRig Rig = MakeDoor(World, Case.PanelSide);
		Rig.Door->OpenDirection = Case.Mode;
		Rig.Door->bInvertSwing = Case.bInvert;
		AActor* Player = MakePlayer(World, Case.PlayerX);

		const int32 MeasuredSide = OpenAndMeasureSide(Rig, Player);
		TestEqual(FString::Printf(TEXT("%s: panel ends on side"), Case.Name), MeasuredSide, Case.ExpectedSide);
		TestEqual(FString::Printf(TEXT("%s: GetSwingSideSign agrees with geometry"), Case.Name), Rig.Door->GetSwingSideSign(), MeasuredSide);

		Rig.Door->Destroy();
		Player->Destroy();
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
