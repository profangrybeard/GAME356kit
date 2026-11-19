// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableLight.h"
#include "Components/LightComponent.h"
#include "Particles/ParticleSystemComponent.h"

AInteractableLight::AInteractableLight()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AInteractableLight::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Preview Is Lit in the editor viewport
	ApplyLitToComponents();
}

void AInteractableLight::BeginPlay()
{
	Super::BeginPlay();

	// Sync bIsActive with bIsLit for linking system
	bIsActive = bIsLit;

	// Set initial prompt and visuals
	UpdateLightPrompt();
	ApplyLitToComponents();

	// Fire initial state event so Blueprint can set up visuals to match bIsLit
	// Use a tiny delay to ensure Blueprint is fully initialized
	TWeakObjectPtr<AInteractableLight> WeakThis(this);
	GetWorldTimerManager().SetTimerForNextTick([WeakThis]()
	{
		AInteractableLight* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		if (Self->bIsLit)
		{
			Self->OnLightOn();
		}
		else
		{
			Self->OnLightOff();
		}
		Self->OnLightStateChanged(Self->bIsLit);
	});
}

void AInteractableLight::ApplyLitToComponents()
{
	if (!bAutoToggleComponents)
	{
		return;
	}

	TInlineComponentArray<USceneComponent*> Components(this);
	for (USceneComponent* Component : Components)
	{
		if (ULightComponent* Light = Cast<ULightComponent>(Component))
		{
			Light->SetVisibility(bIsLit);
		}
		// Niagara and Cascade both derive from UFXSystemComponent
		else if (UFXSystemComponent* Effect = Cast<UFXSystemComponent>(Component))
		{
			Effect->SetVisibility(bIsLit);
			if (GetWorld() && GetWorld()->IsGameWorld())
			{
				if (bIsLit)
				{
					Effect->Activate(/*bReset=*/true);
				}
				else
				{
					Effect->Deactivate();
				}
			}
		}
	}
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
	ApplyLitToComponents();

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
		ApplyLitToComponents();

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
