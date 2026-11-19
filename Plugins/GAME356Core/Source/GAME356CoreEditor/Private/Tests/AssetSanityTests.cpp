// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Content sanity checks for kit assets. Run with the other GAME356 tests:
//   UnrealEditor-Cmd <uproject> -ExecCmds="Automation RunTests GAME356; Quit" -unattended -nullrhi -nosplash

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Animation/BlendSpace.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356BlendSpaceDataTest, "GAME356.Content.BlendSpacesHaveBlendData",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356BlendSpaceDataTest::RunTest(const FString& Parameters)
{
	// A blend space with samples but no triangles/segments outputs nothing at runtime: the character T-poses.
	// This happens when samples are edited from a script without rebuilding (see GAME356EditorTools::RebuildBlendSpace).
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.SearchAllAssets(/*bSynchronousSearch=*/true);

	FARFilter Filter;
	Filter.PackagePaths.Add(TEXT("/Game"));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UBlendSpace::StaticClass()->GetClassPathName());
	Filter.bRecursiveClasses = true; // includes 1D blend spaces and aim offsets

	TArray<FAssetData> Assets;
	Registry.GetAssets(Filter, Assets);
	TestTrue(TEXT("Found blend spaces to check"), Assets.Num() > 0);

	for (const FAssetData& Asset : Assets)
	{
		const UBlendSpace* BlendSpace = Cast<UBlendSpace>(Asset.GetAsset());
		if (!TestNotNull(*FString::Printf(TEXT("%s loads"), *Asset.PackageName.ToString()), BlendSpace))
		{
			continue;
		}
		if (BlendSpace->GetBlendSamples().Num() == 0)
		{
			continue;
		}
		// "Use Grid" blend spaces blend from GridSamples at runtime; the rest use triangles (2D) or segments (1D).
		const FBoolProperty* UseGridProp = FindFProperty<FBoolProperty>(UBlendSpace::StaticClass(), TEXT("bInterpolateUsingGrid"));
		const bool bUsesGrid = UseGridProp && UseGridProp->GetPropertyValue_InContainer(BlendSpace);
		const FBlendSpaceData& Data = BlendSpace->GetBlendSpaceData();
		const bool bHasData = bUsesGrid
			? BlendSpace->GetGridSamples().Num() > 0
			: (Data.Triangles.Num() > 0 || Data.Segments.Num() > 0);
		TestTrue(*FString::Printf(TEXT("%s has blend data (%d samples, %s)"), *Asset.PackageName.ToString(),
			BlendSpace->GetBlendSamples().Num(), bUsesGrid ? TEXT("grid") : TEXT("triangulation")), bHasData);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
