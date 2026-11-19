// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Components/KeyInventoryComponent.h"

UKeyInventoryComponent::UKeyInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UKeyInventoryComponent::AddKey(FName KeyTag)
{
	if (!KeyTag.IsNone() && !HeldKeys.Contains(KeyTag))
	{
		HeldKeys.Add(KeyTag);
		OnKeyAdded(KeyTag);
	}
}

bool UKeyInventoryComponent::RemoveKey(FName KeyTag)
{
	if (HeldKeys.Remove(KeyTag) > 0)
	{
		OnKeyRemoved(KeyTag);
		return true;
	}
	return false;
}

bool UKeyInventoryComponent::HasKey(FName KeyTag) const
{
	return HeldKeys.Contains(KeyTag);
}

void UKeyInventoryComponent::ClearKeys()
{
	HeldKeys.Empty();
}
