// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "Components/BoxComponent.h"
#include "InteractableTrap.generated.h"

/**
 * A trap that can be triggered by player proximity or interaction.
 * Supports damage, reset behavior, arming/disarming, and overlap detection.
 *
 * When bTriggerOnOverlap is true, the trap creates a collision volume
 * and triggers automatically when a pawn enters it.
 *
 * Students: give spikes, blades or a crusher the component tag "Moving" and they strike by Fired
 * Offset when the trap fires, then go back when it resets or is armed again.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableTrap : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableTrap();

	// ============================================
	// TRAP PROPERTIES
	// ============================================

	/** Damage dealt when trap triggers */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap")
	float Damage = 25.0f;

	/** Seconds between being set off and firing. The trap hurts whoever is inside when it fires, so stepping out in time is safe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap")
	float TriggerDelay = 0.0f;

	/** If true, trap can reset and trigger again */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap")
	bool bCanReset = true;

	/** Time before trap resets (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap", meta = (EditCondition = "bCanReset"))
	float ResetDelay = 3.0f;

	/** Is the trap currently armed and ready to trigger? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap")
	bool bIsArmed = true;

	/** Should trap trigger on overlap (vs requiring manual interaction)? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap")
	bool bTriggerOnOverlap = true;

	/** Extent (half-size) of the overlap trigger area */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap", meta = (EditCondition = "bTriggerOnOverlap"))
	FVector TrapExtent = FVector(50.f, 50.f, 50.f);

	/** How far parts tagged "Moving" travel when the trap fires, along their own axes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap|Moving Parts")
	FVector FiredOffset = FVector(0.f, 0.f, 50.f);

	/** Seconds for the moving parts to strike */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap|Moving Parts", meta = (ClampMin = "0.0"))
	float StrikeTime = 0.1f;

	/** Seconds for the moving parts to go back */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap|Moving Parts", meta = (ClampMin = "0.0"))
	float RetractTime = 0.6f;

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Manually trigger the trap. When it fires it hurts Victim, wherever they are, and anyone inside if bTriggerOnOverlap is on. */
	UFUNCTION(BlueprintCallable, Category = "Trap")
	void TriggerTrap(AActor* Victim);

	/** Arm the trap (make it ready to trigger) */
	UFUNCTION(BlueprintCallable, Category = "Trap")
	void ArmTrap();

	/** Disarm the trap (prevent triggering). During TriggerDelay this stops the trap from firing. It stays disarmed until armed again. */
	UFUNCTION(BlueprintCallable, Category = "Trap")
	void DisarmTrap();

	// ============================================
	// EVENTS
	// ============================================

	/** Called when trap is triggered (before damage) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trap|Events")
	void OnTrapTriggered(AActor* Victim);

	/** Called when trap deals damage, once for each pawn hurt */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trap|Events")
	void OnTrapDamage(AActor* Victim, float DamageDealt);

	/** Called when trap resets and is ready again */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trap|Events")
	void OnTrapReset();

	/** Called when trap is armed */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trap|Events")
	void OnTrapArmed();

	/** Called when trap is disarmed */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trap|Events")
	void OnTrapDisarmed();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;

	/** Collision component for overlap detection (only active when bTriggerOnOverlap is true) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	UBoxComponent* TrapTriggerBox;

	UFUNCTION()
	void OnTrapOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

private:
	/** Disarmed on purpose, so a reset must not arm it again. bIsArmed is also off while the trap is going off. */
	bool bIsDisarmed = false;

	/** Are the moving parts out (or on their way out)? */
	bool bPartsOut = false;

	/** How far out the moving parts are: 0 = at rest, 1 = fully struck */
	float PartsAlpha = 0.0f;

	FTimerHandle TriggerTimerHandle;
	FTimerHandle ResetTimerHandle;

	UPROPERTY()
	TWeakObjectPtr<AActor> PendingVictim;

	UFUNCTION()
	void ExecuteTrigger();

	UFUNCTION()
	void ResetTrap();
};
