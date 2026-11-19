// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "GAME356CoreBlueprintLibrary.h"
#include "GAME356Version.h"

FString UGAME356CoreBlueprintLibrary::GetKitVersion()
{
	return FString(GAME356_VERSION_STRING);
}

FString UGAME356CoreBlueprintLibrary::GetKitVersionDisplay()
{
	return FString::Printf(TEXT("GAME356 Kit v%s"), TEXT(GAME356_VERSION_STRING));
}

int32 UGAME356CoreBlueprintLibrary::GetKitVersionMajor()
{
	return GAME356_VERSION_MAJOR;
}

int32 UGAME356CoreBlueprintLibrary::GetKitVersionMinor()
{
	return GAME356_VERSION_MINOR;
}

int32 UGAME356CoreBlueprintLibrary::GetKitVersionPatch()
{
	return GAME356_VERSION_PATCH;
}
