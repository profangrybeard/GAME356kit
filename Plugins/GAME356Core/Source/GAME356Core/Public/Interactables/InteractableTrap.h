// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "Components/BoxComponent.h"
#include "InteractableTrap.generated.h"

/** How a trap hurts */
UENUM(BlueprintType)
enum class ETrapDamageMode : uint8
{
	/** Strikes, resets, and strikes again. Spikes, blades, darts. */
	SingleHit UMETA(DisplayName = "Single Hit"),

	/** Damage over time (DOT): keeps hurting, a little at a time. Fire, poison, acid. */
	Continuous UMETA(DisplayName = "Continuous (Damage Over Time)")
};

/**
 * A trap that can be triggered by player proximity or interaction.
 * Supports damage, reset behavior, arming/disarming, and overlap detection.
 *
 * When bTriggerOnOverlap is true, the trap creates a collision volume
 * and triggers automatically when a pawn enters it.
 *
 * Students: give spikes, blades or a crusher the component tag "Moving" and they strike by Fired
 * Offset when the trap fires, then go back when it resets or is armed again. Give flames or gas the
 * tag "LitOnly" and they show only while the trap is armed.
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

	/** Single Hit strikes and resets. Continuous is damage over time: it hurts again every Damage Interval. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap")
	ETrapDamageMode DamageMode = ETrapDamageMode::SingleHit;

	/** Damage dealt by each hit. For damage per second in Continuous mode, divide this by Damage Interval. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap")
	float Damage = 25.0f;

	/** Continuous only: seconds between hits */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap", meta = (EditCondition = "DamageMode == ETrapDamageMode::Continuous", ClampMin = "0.1"))
	float DamageInterval = 0.5f;

	/** Continuous only: how many seconds it keeps hurting someone after they step out, like a burn or poison. 0 stops at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap", meta = (EditCondition = "DamageMode == ETrapDamageMode::Continuous", ClampMin = "0.0"))
	float LingerTime = 0.0f;

	/**
	 * Seconds between being set off and firing. The trap hurts whoever is inside when it fires, so stepping
	 * out in time is safe. In Continuous mode, how long someone can stand in it before it starts to hurt.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap")
	float TriggerDelay = 0.0f;

	/** If true, trap can reset and trigger again. Anyone still standing in it is hit again. (Single Hit only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap", meta = (EditCondition = "DamageMode == ETrapDamageMode::SingleHit"))
	bool bCanReset = true;

	/** Time before trap resets (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trap", meta = (EditCondition = "bCanReset && DamageMode == ETrapDamageMode::SingleHit"))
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

	/** Is this trap hurting someone right now? In Continuous mode that includes someone who left but is still burning. */
	UFUNCTION(BlueprintPure, Category = "Trap")
	bool IsHurting(const AActor* Victim) const;

	/** Arm the trap (make it ready to trigger). Anyone already standing in it sets it off. */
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

	FTimerHandle StrikeAgainTimerHandle;

	/** Set off by someone who is already inside: they stayed put, so no overlap event will come */
	void StrikeAgain();

	/** Pawns standing in the trap that can still be hurt */
	TArray<AActor*> FindPawnsInside() const;

	void HurtVictim(AActor* Victim);

	/** Someone a Continuous trap is hurting, or is about to */
	struct FSufferer
	{
		/** Seconds until the next hit. Kept after they step out, so hopping in and out doesn't hurt faster. */
		float NextHit = 0.0f;

		/** Seconds the damage still lasts now that they're out */
		float LingerLeft = 0.0f;

		/** A Blueprint named them as the victim: hit them once even if they're not inside */
		bool bOwedHit = false;

		bool bWasHit = false;
	};
	TMap<TWeakObjectPtr<AActor>, FSufferer> Sufferers;

	void UpdateContinuous(float DeltaTime);

	/** Show the parts tagged "LitOnly" (flames, gas) only while the trap is armed */
	void ShowArmedParts();
};
