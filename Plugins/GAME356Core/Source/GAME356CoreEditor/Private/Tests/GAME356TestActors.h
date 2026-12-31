// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Actor classes used only by the GAME356 automation tests.

#pragma once

#include "CoreMinimal.h"
#include "Components/HealthComponent.h"
#include "Interactables/InteractableDoor.h"
#include "GAME356TestActors.generated.h"

/**
 * Stands in for a student's Blueprint door that overrides the OnStateChanged event without
 * calling the parent.
 */
UCLASS(NotBlueprintable, NotPlaceable, HideDropdown)
class AGAME356TestOverridingDoor : public AInteractableDoor
{
	GENERATED_BODY()

protected:
	virtual void OnStateChanged_Implementation(bool bNewActive) override { /* no call to the parent, on purpose */ }
};

/** Stands in for a Blueprint whose Event Any Damage passes the hit on to its Health component. */
UCLASS(NotBlueprintable, HideDropdown)
class UGAME356TestDamageForwarder : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void OnDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
	{
		DamagedActor->FindComponentByClass<UHealthComponent>()->ApplyDamage(Damage, DamageCauser);
	}
};
