// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "AI/PatrolPath.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"

APatrolPath::APatrolPath()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

FVector APatrolPath::GetPatrolPoint(int32 Index) const
{
	if (PatrolPoints.IsValidIndex(Index) && PatrolPoints[Index])
	{
		return PatrolPoints[Index]->GetComponentLocation();
	}
	return GetActorLocation();
}

int32 APatrolPath::GetNumPatrolPoints() const
{
	return PatrolPoints.Num();
}

int32 APatrolPath::GetNextIndex(int32 CurrentIndex) const
{
	const int32 Num = PatrolPoints.Num();
	if (Num <= 1)
	{
		return 0;
	}

	if (bLoopPath)
	{
		return (CurrentIndex + 1) % Num;
	}

	// Ping-pong: reverse at endpoints
	int32 NextIndex = CurrentIndex + PingPongDirection;
	if (NextIndex >= Num)
	{
		NextIndex = Num - 2;
	}
	else if (NextIndex < 0)
	{
		NextIndex = 1;
	}
	return FMath::Clamp(NextIndex, 0, Num - 1);
}

void APatrolPath::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (!bDrawDebug)
	{
		return;
	}

	// Draw debug lines between patrol points in the editor
	FlushPersistentDebugLines(GetWorld());

	for (int32 i = 0; i < PatrolPoints.Num(); ++i)
	{
		if (!PatrolPoints[i])
		{
			continue;
		}

		const FVector Current = PatrolPoints[i]->GetComponentLocation();

		// Draw point sphere
		DrawDebugSphere(GetWorld(), Current, 20.0f, 8, FColor::Green, true);

		// Draw line to next point
		int32 NextIdx = (i + 1) % PatrolPoints.Num();
		if (NextIdx != 0 || bLoopPath)
		{
			if (PatrolPoints.IsValidIndex(NextIdx) && PatrolPoints[NextIdx])
			{
				const FVector Next = PatrolPoints[NextIdx]->GetComponentLocation();
				DrawDebugLine(GetWorld(), Current, Next, FColor::Green, true, -1.0f, 0, 2.0f);
			}
		}
	}
}
