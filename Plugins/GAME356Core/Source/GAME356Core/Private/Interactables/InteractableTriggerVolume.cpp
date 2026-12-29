// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableTriggerVolume.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

AInteractableTriggerVolume::AInteractableTriggerVolume()
{
	// Trigger volumes should not show an interaction prompt
	InteractionPrompt = FText::GetEmpty();
	bIsReusable = true;

	// Create the trigger box
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(RootComponent);
	TriggerBox->SetBoxExtent(BoxExtent);
	TriggerBox->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); // That profile would block the player's look trace to anything inside
	TriggerBox->SetGenerateOverlapEvents(true);
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetHiddenInGame(true); // Hidden by default, overridden in BeginPlay

	// Bind overlap events
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AInteractableTriggerVolume::OnOverlapBegin);
	TriggerBox->OnComponentEndOverlap.AddDynamic(this, &AInteractableTriggerVolume::OnOverlapEnd);
}

void AInteractableTriggerVolume::BeginPlay()
{
	Super::BeginPlay();

	// Apply configuration
	TriggerBox->SetBoxExtent(BoxExtent);
	TriggerBox->SetHiddenInGame(!bShowVolumeInGame);
}

bool AInteractableTriggerVolume::CanInteract_Implementation(AActor* InteractingActor) const
{
	// Trigger volumes are NOT interactable by the interaction widget trace
	return false;
}

bool AInteractableTriggerVolume::PassesFilter(AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}

	// Must be a pawn
	if (!Actor->IsA<APawn>())
	{
		return false;
	}

	// Check tag filter if set
	if (!RequiredActorTag.IsNone() && !Actor->ActorHasTag(RequiredActorTag))
	{
		return false;
	}

	return true;
}

void AInteractableTriggerVolume::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bIsEnabled || !PassesFilter(OtherActor))
	{
		return;
	}

	// Track this actor
	ActorsInVolume.Add(OtherActor);
	SetLastInteractor(OtherActor); // linked doors open away from them and check them for a key

	// Fire enter event
	OnActorEnteredVolume(OtherActor);

	// Handle activation based on mode
	switch (ActivationMode)
	{
	case ETriggerActivation::OnEnterExit:
	case ETriggerActivation::WhileInside:
		// Someone is inside again: the volume stays on until the last pawn leaves
		GetWorldTimerManager().ClearTimer(EmptyOnTimeHandle);
		if (!bIsActive && !GetWorldTimerManager().IsTimerActive(ActivationDelayHandle)) // a second pawn doesn't restart the delay
		{
			if (ActivationDelay > 0.0f)
			{
				PendingActivator = OtherActor;
				GetWorldTimerManager().SetTimer(ActivationDelayHandle, this,
					&AInteractableTriggerVolume::DelayedActivation, ActivationDelay, false);
			}
			else
			{
				SetActive(true);
				OnVolumeActivated(OtherActor);
			}
		}
		break;

	case ETriggerActivation::OnEnterOnce:
		if (!bHasFiredOnce)
		{
			bHasFiredOnce = true;
			if (ActivationDelay > 0.0f)
			{
				PendingActivator = OtherActor;
				GetWorldTimerManager().SetTimer(ActivationDelayHandle, this,
					&AInteractableTriggerVolume::DelayedActivation, ActivationDelay, false);
			}
			else
			{
				SetActive(true);
				OnVolumeActivated(OtherActor);
			}
		}
		break;

	case ETriggerActivation::ToggleOnEnter:
		if (ActivationDelay > 0.0f)
		{
			PendingActivator = OtherActor;
			GetWorldTimerManager().SetTimer(ActivationDelayHandle, this,
				&AInteractableTriggerVolume::DelayedActivation, ActivationDelay, false);
		}
		else
		{
			ToggleActive();
			if (bIsActive)
			{
				OnVolumeActivated(OtherActor);
			}
			else
			{
				OnVolumeDeactivated();
			}
		}
		break;
	}
}

void AInteractableTriggerVolume::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!PassesFilter(OtherActor))
	{
		return;
	}

	// Remove from tracking (clean up invalid refs too)
	ActorsInVolume.RemoveAll([&OtherActor](const TWeakObjectPtr<AActor>& Ref)
	{
		return !Ref.IsValid() || Ref.Get() == OtherActor;
	});

	SetLastInteractor(OtherActor);

	// Fire exit event
	OnActorExitedVolume(OtherActor);

	// Handle deactivation based on mode
	switch (ActivationMode)
	{
	case ETriggerActivation::OnEnterExit:
		// Entering commits: a pending delayed activation still fires (and turns back off after
		// MinimumOnTime if nobody is inside). See DelayedActivation.
		if (bIsActive && ActorsInVolume.Num() == 0)
		{
			SetActive(false);
			OnVolumeDeactivated();
		}
		break;

	case ETriggerActivation::WhileInside:
		if (ActorsInVolume.Num() == 0)
		{
			// Left before the delay ran out: cancel the pending activation.
			GetWorldTimerManager().ClearTimer(ActivationDelayHandle);
			PendingActivator = nullptr;
		}
		if (bIsActive && ActorsInVolume.Num() == 0)
		{
			SetActive(false);
			OnVolumeDeactivated();
		}
		break;

	case ETriggerActivation::OnEnterOnce:
		// Never deactivates
		break;

	case ETriggerActivation::ToggleOnEnter:
		// Only toggles on enter, not exit
		break;
	}
}

void AInteractableTriggerVolume::DelayedActivation()
{
	AActor* Activator = PendingActivator.IsValid() ? PendingActivator.Get() : nullptr;
	SetLastInteractor(Activator);

	switch (ActivationMode)
	{
	case ETriggerActivation::ToggleOnEnter:
		ToggleActive();
		if (bIsActive)
		{
			OnVolumeActivated(Activator);
		}
		else
		{
			OnVolumeDeactivated();
		}
		break;

	default:
		if (!bIsActive)
		{
			SetActive(true);
			OnVolumeActivated(Activator);
		}

		// Enter / Exit: whoever started the delay may have left already. Don't stay on with
		// nobody inside: turn on, hold for MinimumOnTime so linked doors and lights visibly
		// react, then turn back off.
		ActorsInVolume.RemoveAll([](const TWeakObjectPtr<AActor>& Ref) { return !Ref.IsValid(); });
		if (ActivationMode == ETriggerActivation::OnEnterExit && bIsActive && ActorsInVolume.Num() == 0)
		{
			if (MinimumOnTime > 0.0f)
			{
				GetWorldTimerManager().SetTimer(EmptyOnTimeHandle, this,
					&AInteractableTriggerVolume::EndEmptyOnTime, MinimumOnTime, false);
			}
			else
			{
				EndEmptyOnTime();
			}
		}
		break;
	}

	PendingActivator = nullptr;
}

void AInteractableTriggerVolume::EndEmptyOnTime()
{
	ActorsInVolume.RemoveAll([](const TWeakObjectPtr<AActor>& Ref) { return !Ref.IsValid(); });
	if (bIsActive && ActorsInVolume.Num() == 0)
	{
		SetActive(false);
		OnVolumeDeactivated();
	}
}
