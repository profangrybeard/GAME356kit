// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"

namespace GAME356
{
	/**
	 * The points a patrol path or encounter uses: the ones picked in its list, or, when the list is
	 * empty, the Scene (or Arrow) Components added to the actor, in name order (Point2 before Point10).
	 */
	inline TArray<USceneComponent*> ResolvePoints(const AActor* Owner, const TArray<USceneComponent*>& Picked)
	{
		if (Picked.ContainsByPredicate([](const USceneComponent* Point) { return Point != nullptr; }))
		{
			return Picked;
		}

		TArray<USceneComponent*> Points;
		TInlineComponentArray<USceneComponent*> Components(Owner);
		for (USceneComponent* Component : Components)
		{
			// Skip what the C++ class provides (root, trigger box, audio) and anything that isn't a plain marker
			const bool bMarker = Component->GetClass() == USceneComponent::StaticClass() || Component->IsA<UArrowComponent>();
			if (bMarker && !Component->IsEditorOnly() && Component != Owner->GetRootComponent()
				&& Component->CreationMethod != EComponentCreationMethod::Native)
			{
				Points.Add(Component);
			}
		}

		// Split a trailing number off each name, so 10 sorts after 2
		auto Key = [](const USceneComponent* Component)
		{
			const FString Name = Component->GetName();
			int32 Digits = 0;
			while (Digits < Name.Len() && Digits < 9 && FChar::IsDigit(Name[Name.Len() - 1 - Digits]))
			{
				++Digits;
			}
			FString Text = Name.LeftChop(Digits);
			Text.RemoveFromEnd(TEXT("_"));
			return TPair<FString, int32>(Text, Digits > 0 ? FCString::Atoi(*Name.Right(Digits)) : -1);
		};
		Points.Sort([&Key](const USceneComponent& A, const USceneComponent& B)
		{
			const TPair<FString, int32> KeyA = Key(&A);
			const TPair<FString, int32> KeyB = Key(&B);
			const int32 Text = KeyA.Key.Compare(KeyB.Key, ESearchCase::IgnoreCase);
			return Text != 0 ? Text < 0 : KeyA.Value < KeyB.Value;
		});
		return Points;
	}
}
