// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GAME356EditorTools.generated.h"

class UBlendSpace;

/**
 * Editor-only helpers for kit maintainer scripts (Tools/EditorScripts).
 * Students never need these. Python: unreal.GAME356EditorTools.<function>
 */
UCLASS()
class GAME356COREEDITOR_API UGAME356EditorTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Rebuild a blend space's blending data (triangles or segments), the same thing the
	 * Blend Space editor does after you move a sample. Needed after editing samples from
	 * Python: without it the blend space outputs nothing and the character T-poses.
	 * Marks the package dirty; save it afterward. Returns false if there's no data to blend.
	 */
	UFUNCTION(BlueprintCallable, Category = "GAME356|Editor")
	static bool RebuildBlendSpace(UBlendSpace* BlendSpace);
};
