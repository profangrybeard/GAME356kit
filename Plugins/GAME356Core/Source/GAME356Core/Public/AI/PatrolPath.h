// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PatrolPath.generated.h"

/**
 * A simple waypoint holder for enemy patrol routes.
 *
 * Place this actor in the level, then add child Scene Components
 * as waypoints in the Details panel. Drag each waypoint to a position
 * in the viewport. Assign this PatrolPath to an EnemyCharacterBase
 * to give it a patrol route.
 *
 * Debug lines are drawn between waypoints in the editor when selected.
 *
 * Students: Place in level → add Scene Component children as waypoints →
 * drag waypoints to positions → assign to enemy's PatrolPath property.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API APatrolPath : public AActor
{
	GENERATED_BODY()

public:
	APatrolPath();

	// ============================================
	// PATROL PROPERTIES
	// ============================================

	/** Waypoint components (add child Scene Components in the editor) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol")
	TArray<USceneComponent*> PatrolPoints;

	/** If true, patrol loops back to the start. If false, reverses (ping-pong). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol")
	bool bLoopPath = true;

	/** Draw debug lines between waypoints in editor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol|Debug")
	bool bDrawDebug = true;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Get a patrol point's world location by index */
	UFUNCTION(BlueprintPure, Category = "Patrol")
	FVector GetPatrolPoint(int32 Index) const;

	/** Get the total number of patrol points */
	UFUNCTION(BlueprintPure, Category = "Patrol")
	int32 GetNumPatrolPoints() const;

	/** Get the next patrol index, handling loop/ping-pong */
	UFUNCTION(BlueprintPure, Category = "Patrol")
	int32 GetNextIndex(int32 CurrentIndex) const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	/** Current direction for ping-pong traversal: 1 = forward, -1 = reverse */
	int32 PingPongDirection = 1;
};
