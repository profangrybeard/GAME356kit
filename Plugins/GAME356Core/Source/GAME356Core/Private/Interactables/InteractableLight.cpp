// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableLight.h"

AInteractableLight::AInteractableLight()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AInteractableLight::BeginPlay()
{
	Super::BeginPlay();

	// Sync bIsActive with bIsLit for linking system
	bIsActive = bIsLit;

	// Set initial prompt
	UpdateLightPrompt();

	// Fire initial state event so Blueprint can set up visuals to match bIsLit
	// Use a tiny delay to ensure Blueprint is fully initialized
	FTimerHandle TimerHandle;
	GetWorldTimerManager().SetTimerForNextTick([this]()
	{
		if (bIsLit)
		{
			OnLightOn();
		}
		else
		{
			OnLightOff();
		}
		OnLightStateChanged(bIsLit);
	});
}

void AInteractableLight::OnInteract_Implementation(AActor* Interactor)
{
	if (!bCanToggle)
	{
		return;
	}

	// Cooldown check to prevent spam
	UWorld* World = GetWorld();
	if (World)
	{
		float CurrentTime = World->GetTimeSeconds();
		if (LastToggleTime >= 0.f && (CurrentTime - LastToggleTime) < ToggleCooldown)
		{
			return;
		}
		LastToggleTime = CurrentTime;
	}

	ToggleLight();
}

void AInteractableLight::ToggleLight()
{
	SetLightState(!bIsLit);
}

void AInteractableLight::TurnOn()
{
	SetLightState(true);
}

void AInteractableLight::TurnOff()
{
	SetLightState(false);
}

void AInteractableLight::SetLightState(bool bLit)
{
	if (bIsLit == bLit || bIsSettingState)
	{
		return;
	}

	bIsSettingState = true;

	bIsLit = bLit;
	UpdateLightPrompt();

	// Fire ONE event based on new state
	if (bIsLit)
	{
		OnLightOn();
	}
	else
	{
		OnLightOff();
	}
	OnLightStateChanged(bIsLit);

	// Sync with base class active state for linking system
	// This will trigger SyncLinkedInteractables
	SetActive(bIsLit);

	bIsSettingState = false;
}

void AInteractableLight::OnStateChanged_Implementation(bool bNewActive)
{
	// When our active state changes (e.g., from a linked master), sync our light state
	if (bIsLit != bNewActive && !bIsSettingState)
	{
		bIsSettingState = true;

		bIsLit = bNewActive;
		UpdateLightPrompt();

		if (bIsLit)
		{
			OnLightOn();
		}
		else
		{
			OnLightOff();
		}
		OnLightStateChanged(bIsLit);

		bIsSettingState = false;
	}
}

void AInteractableLight::UpdateLightPrompt()
{
	InteractionPrompt = bIsLit ? ExtinguishPrompt : LightOnPrompt;
}
