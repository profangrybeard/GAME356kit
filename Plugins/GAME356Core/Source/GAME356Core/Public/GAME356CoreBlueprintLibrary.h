// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GAME356CoreBlueprintLibrary.generated.h"

/**
 * Blueprint function library for GAME356 Kit utilities.
 */
UCLASS()
class GAME356CORE_API UGAME356CoreBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Get the current GAME356 Kit version string (e.g., "1.0.0") */
	UFUNCTION(BlueprintPure, Category = "GAME356")
	static FString GetKitVersion();

	/** Get the full version display string (e.g., "GAME356 Kit v1.0.0") */
	UFUNCTION(BlueprintPure, Category = "GAME356")
	static FString GetKitVersionDisplay();

	/** Get major version number */
	UFUNCTION(BlueprintPure, Category = "GAME356")
	static int32 GetKitVersionMajor();

	/** Get minor version number */
	UFUNCTION(BlueprintPure, Category = "GAME356")
	static int32 GetKitVersionMinor();

	/** Get patch version number */
	UFUNCTION(BlueprintPure, Category = "GAME356")
	static int32 GetKitVersionPatch();
};
