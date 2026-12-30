// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

using UnrealBuildTool;

public class GAME356CoreEditor : ModuleRules
{
	public GAME356CoreEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GAME356Core"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"InputCore",
			"UMG",
			"Slate",
			"SlateCore",
			"UnrealEd",
			"PlacementMode",
			"Projects",
			"AssetRegistry"
		});
	}
}
