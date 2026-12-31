// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Patrol paths visit their waypoints in the right order (audit item B1): loop paths wrap around,
// ping-pong paths walk to the end and back, and each walker keeps its own direction.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/LineBatchComponent.h"
#include "Components/SceneComponent.h"
#include "AI/EncounterTrigger.h"
#include "AI/EnemyCharacterBase.h"
#include "AI/PatrolPath.h"
#include "Components/StaticMeshComponent.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356PatrolTests
{
	APatrolPath* MakePath(UWorld* World, int32 NumPoints, bool bLoop)
	{
		APatrolPath* Path = World->SpawnActor<APatrolPath>(FVector::ZeroVector, FRotator::ZeroRotator);
		Path->bLoopPath = bLoop;
		Path->bDrawDebug = false;
		for (int32 i = 0; i < NumPoints; ++i)
		{
			USceneComponent* Point = NewObject<USceneComponent>(Path, *FString::Printf(TEXT("Waypoint%d"), i));
			Point->SetupAttachment(Path->GetRootComponent());
			Point->RegisterComponent();
			Point->SetRelativeLocation(FVector(100.0 * i, 0.0, 0.0));
			Path->PatrolPoints.Add(Point);
		}
		return Path;
	}

	/** Walk Steps waypoints from index 0 and return the indices visited, e.g. "1 2 3 2 1 0". */
	FString Walk(const APatrolPath* Path, int32 Steps)
	{
		int32 Index = 0;
		int32 Direction = 1;
		FString Visited;
		for (int32 i = 0; i < Steps; ++i)
		{
			Index = Path->AdvanceIndex(Index, Direction);
			if (i > 0) { Visited += TEXT(" "); }
			Visited += FString::FromInt(Index);
		}
		return Visited;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356PatrolOrderTest, "GAME356.Patrol.VisitsWaypointsInOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356PatrolOrderTest::RunTest(const FString& Parameters)
{
	using namespace GAME356PatrolTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	TestEqual(TEXT("Loop, 4 points: wraps back to the start"),
		Walk(MakePath(World, 4, /*bLoop=*/true), 8), FString(TEXT("1 2 3 0 1 2 3 0")));
	TestEqual(TEXT("Ping-pong, 4 points: walks to the end and all the way back"),
		Walk(MakePath(World, 4, /*bLoop=*/false), 10), FString(TEXT("1 2 3 2 1 0 1 2 3 2")));
	TestEqual(TEXT("Ping-pong, 2 points: goes back and forth"),
		Walk(MakePath(World, 2, /*bLoop=*/false), 4), FString(TEXT("1 0 1 0")));
	TestEqual(TEXT("1 point: stays put"),
		Walk(MakePath(World, 1, /*bLoop=*/false), 3), FString(TEXT("0 0 0")));

	// Two enemies on one ping-pong path, one starting at each end, don't disturb each other.
	APatrolPath* Shared = MakePath(World, 3, /*bLoop=*/false);
	int32 IndexA = 0, DirA = 1;
	int32 IndexB = 2, DirB = -1;
	FString VisitedA, VisitedB;
	for (int32 i = 0; i < 4; ++i)
	{
		IndexA = Shared->AdvanceIndex(IndexA, DirA);
		IndexB = Shared->AdvanceIndex(IndexB, DirB);
		VisitedA += FString::Printf(TEXT("%d"), IndexA);
		VisitedB += FString::Printf(TEXT("%d"), IndexB);
	}
	TestEqual(TEXT("Shared path: enemy A walks 0 to 2 and back"), VisitedA, FString(TEXT("1210")));
	TestEqual(TEXT("Shared path: enemy B walks 2 to 0 and back"), VisitedB, FString(TEXT("1012")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356PatrolDebugLinesTest, "GAME356.Patrol.EachPathKeepsItsDebugLines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356PatrolDebugLinesTest::RunTest(const FString& Parameters)
{
	using namespace GAME356PatrolTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;
	const ULineBatchComponent* Lines = World->GetLineBatcher(UWorld::ELineBatcherType::WorldPersistent);
	if (!TestNotNull(TEXT("World has a line batcher"), Lines))
	{
		return false;
	}

	// What the editor does when a path is moved or edited
	auto Redraw = [](APatrolPath* Path) { Path->ExecuteConstruction(Path->GetActorTransform(), nullptr, nullptr); };

	APatrolPath* A = MakePath(World, 3, /*bLoop=*/true);
	APatrolPath* B = MakePath(World, 3, /*bLoop=*/true);
	A->bDrawDebug = true;
	B->bDrawDebug = true;

	Redraw(A);
	const int32 OnePath = Lines->BatchedLines.Num();
	TestTrue(TEXT("A path draws lines"), OnePath > 0);
	Redraw(B);
	TestEqual(TEXT("Drawing path B keeps path A's lines"), Lines->BatchedLines.Num(), 2 * OnePath);
	Redraw(A);
	TestEqual(TEXT("Moving path A replaces its own lines"), Lines->BatchedLines.Num(), 2 * OnePath);

	A->bDrawDebug = false;
	Redraw(A);
	TestEqual(TEXT("Draw Debug off removes only path A's lines"), Lines->BatchedLines.Num(), OnePath);
	B->Destroy();
	TestEqual(TEXT("Deleting path B removes its lines"), Lines->BatchedLines.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356AttachedPointsTest, "GAME356.Patrol.UsesAddedComponents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356AttachedPointsTest::RunTest(const FString& Parameters)
{
	GAME356Tests::FTestWorld TestWorld;

	auto AddPoint = [](AActor* Owner, UClass* Class, const TCHAR* Name, double X)
	{
		USceneComponent* Point = NewObject<USceneComponent>(Owner, Class, Name);
		Point->CreationMethod = EComponentCreationMethod::Instance; // as the Details panel's Add button does
		Owner->AddInstanceComponent(Point);
		Point->SetupAttachment(Owner->GetRootComponent());
		Point->RegisterComponent();
		Point->SetRelativeLocation(FVector(X, 0.0, 0.0));
		return Point;
	};

	// Empty list: the added Scene Components, in name order. Other components aren't waypoints.
	APatrolPath* Path = TestWorld.World->SpawnActor<APatrolPath>();
	Path->bDrawDebug = false;
	TestEqual(TEXT("Nothing added: no points"), Path->GetNumPatrolPoints(), 0);
	AddPoint(Path, USceneComponent::StaticClass(), TEXT("Point10"), 300.0);
	USceneComponent* Second = AddPoint(Path, USceneComponent::StaticClass(), TEXT("Point2"), 200.0);
	AddPoint(Path, USceneComponent::StaticClass(), TEXT("Point"), 100.0);
	AddPoint(Path, UStaticMeshComponent::StaticClass(), TEXT("Marker"), 900.0);
	TestEqual(TEXT("Three points"), Path->GetNumPatrolPoints(), 3);
	TestEqual(TEXT("Point first"), Path->GetPatrolPoint(0).X, 100.0);
	TestEqual(TEXT("Then Point2"), Path->GetPatrolPoint(1).X, 200.0);
	TestEqual(TEXT("Then Point10"), Path->GetPatrolPoint(2).X, 300.0);

	Path->PatrolPoints.Add(Second);
	TestEqual(TEXT("A filled-in list wins"), Path->GetNumPatrolPoints(), 1);

	// Encounters do the same with their spawn points
	AEncounterTrigger* Encounter = TestWorld.World->SpawnActor<AEncounterTrigger>();
	Encounter->EnemyClass = AEnemyCharacterBase::StaticClass();
	Encounter->EnemyCount = 2;
	AddPoint(Encounter, USceneComponent::StaticClass(), TEXT("Point1"), 1000.0);
	AddPoint(Encounter, USceneComponent::StaticClass(), TEXT("Point2"), 2000.0);
	Encounter->StartEncounter();
	if (TestEqual(TEXT("Two enemies"), Encounter->SpawnedEnemies.Num(), 2))
	{
		TestEqual(TEXT("First at Point1"), Encounter->SpawnedEnemies[0]->GetActorLocation().X, 1000.0, 1.0);
		TestEqual(TEXT("Second at Point2"), Encounter->SpawnedEnemies[1]->GetActorLocation().X, 2000.0, 1.0);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
