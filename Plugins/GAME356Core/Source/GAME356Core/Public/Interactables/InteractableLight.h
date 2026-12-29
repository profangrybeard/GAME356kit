// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "InteractableLight.generated.h"

/**
 * Base class for toggleable lights (candles, torches, lamps, etc.)
 *
 * Students: make a Blueprint child, add a mesh, a Point Light (or Spot Light), and optionally a
 * flame effect. With "Toggle Lights Automatically" on (the default), the light and effect
 * components switch with Is Lit: no Blueprint wiring needed. A mesh that should only show
 * while lit (a flame, a glowing bulb) needs the component tag "LitOnly". Is Lit also previews in
 * the editor.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableLight : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableLight();

#if WITH_EDITOR
	virtual bool CanEditChange(const FProperty* InProperty) const override;
#endif

	// ============================================
	// LIGHT CONFIGURATION
	// ============================================

	/** Is the light on? Also decides Is Active. At the start of play, lights linked to this one match it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|State")
	bool bIsLit = true;

	/**
	 * Switch this actor's light components (point, spot, rect...) and effect components
	 * (Niagara or Cascade flames, smoke) on and off with Is Lit, so no Blueprint is needed.
	 * Any other component with the tag "LitOnly", such as a flame mesh, shows only while lit.
	 * Turn off only if your Blueprint handles OnLightOn/OnLightOff itself.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Config", meta = (DisplayName = "Toggle Lights Automatically"))
	bool bAutoToggleComponents = true;

	/** Can this light be toggled by the player? For a light that works only once, turn off Is Reusable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetCanToggle, Category = "Light|Config")
	bool bCanToggle = true;

	/** Prompt shown when light is off */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|UI")
	FText LightOnPrompt = FText::FromString("Light");

	/** Prompt shown when light is on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|UI")
	FText ExtinguishPrompt = FText::FromString("Extinguish");

	/** Cooldown between toggles to prevent input spam issues */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light|Config", meta = (ClampMin = "0.0"))
	float ToggleCooldown = 0.3f;

	// ============================================
	// LIGHT FUNCTIONS
	// ============================================

	/** Toggle the light on/off */
	UFUNCTION(BlueprintCallable, Category = "Light")
	void ToggleLight();

	/** Turn the light on */
	UFUNCTION(BlueprintCallable, Category = "Light")
	void TurnOn();

	/** Turn the light off */
	UFUNCTION(BlueprintCallable, Category = "Light")
	void TurnOff();

	/** Set light state directly */
	UFUNCTION(BlueprintCallable, Category = "Light")
	void SetLightState(bool bLit);

	/** Set whether the player can toggle this light. Shows or clears its prompt. */
	UFUNCTION(BlueprintSetter)
	void SetCanToggle(bool bNewCanToggle);

	// ============================================
	// BLUEPRINT EVENTS
	// ============================================

	/** Called when the light is turned on. Implement in Blueprint to enable light components, particles, etc. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Light|Events")
	void OnLightOn();

	/** Called when the light is turned off. Implement in Blueprint to disable light components, particles, etc. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Light|Events")
	void OnLightOff();

	/** Called when light state changes. Passes new state. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Light|Events")
	void OnLightStateChanged(bool bNewIsLit);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;
	virtual void OnInteract_Implementation(AActor* Interactor) override;
	virtual void OnStateChanged_Implementation(bool bNewActive) override;

	/** Update the interaction prompt based on current state */
	void UpdateLightPrompt();

	/** Show/hide light components and start/stop effect components to match bIsLit (if bAutoToggleComponents) */
	void ApplyLitToComponents();

private:
	/** At the start of play, make linked lights match this one (not in propagate mode) */
	void SyncLinkedLightsAtStart();

	/** Has this light fired its starting OnLightOn/OnLightOff yet? */
	bool bStartReported = false;

	/** Tracks last toggle time for cooldown */
	float LastToggleTime = -1.f;

	/** Flag to prevent recursive state changes */
	bool bIsSettingState = false;
};
