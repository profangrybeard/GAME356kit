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
 * drag waypoints to positions (they are visited in name order) → assign to enemy's PatrolPath property.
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

	/**
	 * Leave empty to use the Scene Components you add to this actor, in name order (Point1, Point2...).
	 * Fill it only to use a different order.
	 */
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

	/**
	 * Get the next patrol index, handling loop and ping-pong. For ping-pong, pass in the direction the
	 * walker is going (1 = forward, -1 = back); it flips when the walker reaches either end. Keep one
	 * Direction per walker, so several enemies can share one path.
	 */
	UFUNCTION(BlueprintCallable, Category = "Patrol")
	int32 AdvanceIndex(int32 CurrentIndex, UPARAM(ref) int32& Direction) const;

	/** Get the next patrol index. For a ping-pong path this assumes the walker is going forward; use Advance Index instead. */
	UFUNCTION(BlueprintPure, Category = "Patrol")
	int32 GetNextIndex(int32 CurrentIndex) const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Destroyed() override;

private:
	/** Where the debug lines are drawn. May be null. */
	class ULineBatchComponent* GetDebugLines() const;

	/** Remove this path's debug lines, leaving other paths' lines alone */
	void ClearDebugLines();
};
