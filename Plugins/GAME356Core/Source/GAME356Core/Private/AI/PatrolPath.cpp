// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "AI/PatrolPath.h"
#include "AI/AttachedPoints.h"
#include "Components/SceneComponent.h"
#include "Components/LineBatchComponent.h"
#include "Engine/World.h"

APatrolPath::APatrolPath()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

FVector APatrolPath::GetPatrolPoint(int32 Index) const
{
	const TArray<USceneComponent*> Points = GAME356::ResolvePoints(this, PatrolPoints);
	if (Points.IsValidIndex(Index) && Points[Index])
	{
		return Points[Index]->GetComponentLocation();
	}
	return GetActorLocation();
}

int32 APatrolPath::GetNumPatrolPoints() const
{
	return GAME356::ResolvePoints(this, PatrolPoints).Num();
}

int32 APatrolPath::GetNextIndex(int32 CurrentIndex) const
{
	int32 Forward = 1;
	return AdvanceIndex(CurrentIndex, Forward);
}

int32 APatrolPath::AdvanceIndex(int32 CurrentIndex, int32& Direction) const
{
	const int32 Num = GetNumPatrolPoints();
	if (Num <= 1)
	{
		return 0;
	}

	if (bLoopPath)
	{
		return (FMath::Max(CurrentIndex, 0) + 1) % Num;
	}

	// Ping-pong: walk in Direction, turn around at either end
	Direction = (Direction < 0) ? -1 : 1;
	int32 NextIndex = FMath::Clamp(CurrentIndex, 0, Num - 1) + Direction;
	if (NextIndex >= Num)
	{
		Direction = -1;
		NextIndex = Num - 2;
	}
	else if (NextIndex < 0)
	{
		Direction = 1;
		NextIndex = 1;
	}
	return NextIndex;
}

void APatrolPath::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Only this path's lines: other paths keep theirs
	ClearDebugLines();

	ULineBatchComponent* Lines = GetDebugLines();
	if (!bDrawDebug || !Lines)
	{
		return;
	}

	// Draw debug lines between patrol points in the editor
	const uint32 BatchID = GetUniqueID();
	const float Forever = -1.0f;
	const TArray<USceneComponent*> Points = GAME356::ResolvePoints(this, PatrolPoints);

	for (int32 i = 0; i < Points.Num(); ++i)
	{
		if (!Points[i])
		{
			continue;
		}

		const FVector Current = Points[i]->GetComponentLocation();

		// Draw point sphere
		Lines->DrawSphere(Current, 20.0f, 8, FColor::Green, Forever, SDPG_World, 0.0f, BatchID);

		// Draw line to next point
		int32 NextIdx = (i + 1) % Points.Num();
		if (NextIdx != 0 || bLoopPath)
		{
			if (Points.IsValidIndex(NextIdx) && Points[NextIdx])
			{
				const FVector Next = Points[NextIdx]->GetComponentLocation();
				Lines->DrawLine(Current, Next, FColor::Green, SDPG_World, 2.0f, Forever, BatchID);
			}
		}
	}
}

void APatrolPath::Destroyed()
{
	ClearDebugLines();
	Super::Destroyed();
}

ULineBatchComponent* APatrolPath::GetDebugLines() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetLineBatcher(UWorld::ELineBatcherType::WorldPersistent) : nullptr;
}

void APatrolPath::ClearDebugLines()
{
	if (ULineBatchComponent* Lines = GetDebugLines())
	{
		Lines->ClearBatch(GetUniqueID());
	}
}
