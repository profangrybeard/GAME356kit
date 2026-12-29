// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableBase.h"
#include "Kismet/GameplayStatics.h"

const FName AInteractableBase::MovingPartTag(TEXT("Moving"));

AInteractableBase::AInteractableBase()
{
	PrimaryActorTick.bCanEverTick = false;

	// Create root component if none exists
	if (!RootComponent)
	{
		RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	}

	// Audio component — always available, no setup needed
	AudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("Audio"));
	AudioComponent->SetupAttachment(RootComponent);
	AudioComponent->bAutoActivate = false;
}

void AInteractableBase::BeginPlay()
{
	Super::BeginPlay();
}

void AInteractableBase::OnInteract_Implementation(AActor* InteractingActor)
{
	SetLastInteractor(InteractingActor);

	// Base implementation: toggle active state if enabled and reusable (or not yet used)
	if (bIsEnabled && (bIsReusable || !bHasBeenUsed))
	{
		ToggleActive();
		bHasBeenUsed = true;

		// Play interaction sound
		PlayInteractableSound(InteractSound);
	}
}

bool AInteractableBase::CanInteract_Implementation(AActor* InteractingActor) const
{
	return bIsEnabled && (bIsReusable || !bHasBeenUsed);
}

void AInteractableBase::OnInteractBlocked_Implementation(AActor* InteractingActor)
{
	// Play blocked sound
	PlayInteractableSound(BlockedSound);
}

void AInteractableBase::OnStateChanged_Implementation(bool bNewActive)
{
	// Play activate/deactivate sound
	PlayInteractableSound(bNewActive ? ActivateSound : DeactivateSound);
}

void AInteractableBase::SetActive(bool bNewActive)
{
	if (bIsActive != bNewActive)
	{
		bIsActive = bNewActive;
		NativeOnStateChanged(bIsActive);
		OnStateChanged(bIsActive);

		// Broadcast delegate for external listeners (e.g., SequenceGate)
		OnActiveStateChanged.Broadcast(bIsActive);

		// Sync linked interactables when state changes
		SyncLinkedInteractables();

		// Whoever drove this change has now been answered
		LinkMaster = nullptr;
	}
}

void AInteractableBase::ToggleActive()
{
	SetActive(!bIsActive);
}

void AInteractableBase::PlayInteractableSound(USoundBase* Sound)
{
	if (Sound && AudioComponent)
	{
		AudioComponent->SetSound(Sound);
		AudioComponent->Play();
	}
}

void AInteractableBase::OnFocused_Implementation(AActor* InteractingActor)
{
	// Override in Blueprint to add highlight/outline effects
}

void AInteractableBase::OnUnfocused_Implementation(AActor* InteractingActor)
{
	// Override in Blueprint to remove highlight/outline effects
}

void AInteractableBase::SyncLinkedInteractables()
{
	// Prevent infinite recursion if linked interactables link back to us
	if (bIsSyncingLinked)
	{
		return;
	}

	bIsSyncingLinked = true;

	// Who set this off. When nobody is known (an encounter clearing, a gate solved at the start of
	// play), it's the player: linked doors check them for a key and open away from them.
	AActor* Interactor = LastInteractor.Get();
	if (!Interactor)
	{
		Interactor = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	for (AInteractableBase* Linked : LinkedInteractables)
	{
		// Skip the master that drove this change: it's already in the new state, and
		// propagating back would bounce the two back and forth forever
		if (Linked && Linked != this && Linked != LinkMaster.Get() && ShouldSyncLinked(Linked))
		{
			// Set the linked interactable's syncing flag to prevent it from syncing back
			Linked->bIsSyncingLinked = true;

			if (bPropagateInteractionToLinked)
			{
				// Let the linked interactable run its own interaction logic
				Linked->SetLastInteractor(Interactor);
				Linked->LinkMaster = this;
				Linked->OnInteract(Interactor);
				Linked->OnLinkedStateChanged(this, bIsActive);
			}
			// Otherwise just sync the active state
			else if (Linked->bIsActive != bIsActive)
			{
				// Pass the player along so a linked door opens away from them
				Linked->SetLastInteractor(Interactor);
				Linked->bIsActive = bIsActive;
				Linked->NativeOnStateChanged(bIsActive);
				Linked->OnStateChanged(bIsActive);

				// Broadcast delegate on linked interactables too
				Linked->OnActiveStateChanged.Broadcast(bIsActive);

				Linked->OnLinkedStateChanged(this, bIsActive);
			}

			Linked->bIsSyncingLinked = false;
		}
	}

	bIsSyncingLinked = false;
}

void AInteractableBase::FindMovingParts()
{
	if (MovingParts.Num() > 0)
	{
		return;
	}

	TInlineComponentArray<USceneComponent*> Components(this);
	for (USceneComponent* Component : Components)
	{
		// Never the root: moving it would move the whole actor
		if (Component == GetRootComponent() || !Component->ComponentHasTag(MovingPartTag))
		{
			continue;
		}

		// A part left on Static or Stationary can't move during play
		if (Component->Mobility != EComponentMobility::Movable)
		{
			Component->SetMobility(EComponentMobility::Movable);
		}

		FMovingPart& Part = MovingParts.AddDefaulted_GetRef();
		Part.Component = Component;
		Part.RestLocation = Component->GetRelativeLocation();
		Part.RestRotation = Component->GetRelativeRotation().Quaternion();
	}
}

void AInteractableBase::PoseMovingParts(const FVector& Offset, const FRotator& Rotation)
{
	for (const FMovingPart& Part : MovingParts)
	{
		if (USceneComponent* Component = Part.Component.Get())
		{
			Component->SetRelativeLocationAndRotation(
				Part.RestLocation + Part.RestRotation.RotateVector(Offset),
				Part.RestRotation * Rotation.Quaternion());
		}
	}
}
