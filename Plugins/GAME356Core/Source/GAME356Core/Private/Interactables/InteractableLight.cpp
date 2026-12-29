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

	// Is Lit is the one setting for the starting state. Is Active just follows it.
	bIsActive = bIsLit;

	// Preview Is Lit in the editor viewport
	ApplyLitToComponents();
}

#if WITH_EDITOR
bool AInteractableLight::CanEditChange(const FProperty* InProperty) const
{
	// Grey out Is Active on lights: Is Lit decides it
	if (InProperty && InProperty->GetFName() == GET_MEMBER_NAME_CHECKED(AInteractableBase, bIsActive))
	{
		return false;
	}
	return Super::CanEditChange(InProperty);
}
#endif

void AInteractableLight::BeginPlay()
{
	Super::BeginPlay();

	// Sync bIsActive with bIsLit for linking system
	bIsActive = bIsLit;

	// Set initial prompt and visuals
	UpdateLightPrompt();
	ApplyLitToComponents();
	SyncLinkedLightsAtStart();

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
		Self->bStartReported = true;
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

void AInteractableLight::SyncLinkedLightsAtStart()
{
	// With propagate on, linked lights toggle instead of copying, so they may start different on purpose
	if (bPropagateInteractionToLinked)
	{
		return;
	}

	for (AInteractableBase* Linked : LinkedInteractables)
	{
		AInteractableLight* Light = Cast<AInteractableLight>(Linked);
		if (!Light || Light->bIsLit == bIsLit)
		{
			continue;
		}

		if (Light->bStartReported)
		{
			// Already in play (this light was spawned later): a normal state change
			Light->SetLightState(bIsLit);
		}
		else
		{
			// Correct its starting state quietly. It fires its own starting events next tick.
			Light->bIsLit = bIsLit;
			Light->bIsActive = bIsLit;
			Light->UpdateLightPrompt();
			Light->ApplyLitToComponents();
			Light->SyncLinkedLightsAtStart();
		}
	}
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
		// A flame mesh, a glowing bulb
		else if (Component->ComponentHasTag(TEXT("LitOnly")))
		{
			Component->SetVisibility(bIsLit, /*bPropagateToChildren=*/true);
		}
	}
}

bool AInteractableLight::CanInteract_Implementation(AActor* InteractingActor) const
{
	return bCanToggle && Super::CanInteract_Implementation(InteractingActor);
}

void AInteractableLight::SetCanToggle(bool bNewCanToggle)
{
	bCanToggle = bNewCanToggle;
	UpdateLightPrompt();
}

void AInteractableLight::OnInteract_Implementation(AActor* Interactor)
{
	if (!bCanToggle || (!bIsReusable && bHasBeenUsed))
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

	bHasBeenUsed = true;
	ToggleLight();

	PlayInteractableSound(InteractSound);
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
	Super::OnStateChanged_Implementation(bNewActive); // ActivateSound / DeactivateSound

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
	// The prompt shows whenever the player looks at the light, so clear it if they can't use it
	if (!bCanToggle || (!bIsReusable && bHasBeenUsed))
	{
		InteractionPrompt = FText::GetEmpty();
		return;
	}

	InteractionPrompt = bIsLit ? ExtinguishPrompt : LightOnPrompt;
}
