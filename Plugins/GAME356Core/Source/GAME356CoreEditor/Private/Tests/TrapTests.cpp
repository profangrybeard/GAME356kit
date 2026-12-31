// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Traps hurt whoever is inside when they fire (audit item B8). With a TriggerDelay, stepping out in
// time is safe, and someone who walked in after the trap was set off is hurt too.
// Someone who stays put is hit again every time the trap resets (B18). Continuous traps hurt over time.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AI/EnemyCharacterBase.h"
#include "Components/HealthComponent.h"
#include "Interactables/InteractableTrap.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356TrapTests
{
	const FVector Outside(0.0, 5000.0, 0.0);

	AInteractableTrap* MakeTrap(UWorld* World, const FVector& Location, float Delay)
	{
		AInteractableTrap* Trap = World->SpawnActorDeferred<AInteractableTrap>(
			AInteractableTrap::StaticClass(), FTransform(Location));
		Trap->TriggerDelay = Delay;
		Trap->TrapExtent = FVector(300.0);
		Trap->Damage = 25.0f;
		Trap->FinishSpawning(FTransform(Location));
		return Trap;
	}

	AEnemyCharacterBase* MakePawn(UWorld* World, const FVector& Location)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<AEnemyCharacterBase>(AEnemyCharacterBase::StaticClass(), Location, FRotator::ZeroRotator, Params);
	}

	void MoveTo(AActor* Actor, const FVector& Location)
	{
		Actor->SetActorLocation(Location, /*bSweep=*/false, nullptr, ETeleportType::TeleportPhysics);
	}

	void Wait(UWorld* World, float Seconds)
	{
		for (float T = 0.0f; T < Seconds - KINDA_SMALL_NUMBER; T += 0.1f)
		{
			GAME356Tests::TickTimers(World, 0.1f);
		}
	}

	float DamageTaken(const AEnemyCharacterBase* Pawn)
	{
		return Pawn->HealthComp->MaxHealth - Pawn->HealthComp->CurrentHealth;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356TrapDelayTest, "GAME356.Trap.HurtsWhoeverIsInsideWhenItFires",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356TrapDelayTest::RunTest(const FString& Parameters)
{
	using namespace GAME356TrapTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;
	TestWorld.AddGameMode(); // pawns ignore damage without one

	AEnemyCharacterBase* First = MakePawn(World, Outside);
	AEnemyCharacterBase* Second = MakePawn(World, Outside + FVector(1000.0, 0.0, 0.0));

	// Delayed: First sets it off and steps out, Second walks in before it fires.
	AInteractableTrap* Delayed = MakeTrap(World, FVector::ZeroVector, 1.0f);
	MoveTo(First, FVector::ZeroVector);
	TestTrue(TEXT("First is inside the trap"), Delayed->IsOverlappingActor(First));
	Wait(World, 0.5f);
	TestEqual(TEXT("No damage before the delay ends"), DamageTaken(First), 0.0f);
	MoveTo(First, Outside);
	MoveTo(Second, FVector(100.0, 0.0, 0.0));
	TestTrue(TEXT("Second is inside the trap"), Delayed->IsOverlappingActor(Second));
	Wait(World, 1.0f);
	TestTrue(TEXT("The trap fired"), Delayed->bIsActive);
	TestEqual(TEXT("Stepping out in time is safe"), DamageTaken(First), 0.0f);
	TestEqual(TEXT("Whoever is inside gets hurt"), DamageTaken(Second), 25.0f);

	// No delay: the pawn that steps in is hurt at once, exactly once.
	const FVector InstantLocation(10000.0, 0.0, 0.0);
	AInteractableTrap* Instant = MakeTrap(World, InstantLocation, 0.0f);
	MoveTo(First, InstantLocation);
	TestTrue(TEXT("The instant trap fired"), Instant->bIsActive);
	TestEqual(TEXT("Instant trap hurts once"), DamageTaken(First), 25.0f);

	// A Blueprint call names its victim, who is hurt wherever they are, even after a delay.
	AInteractableTrap* Manual = MakeTrap(World, FVector(20000.0, 0.0, 0.0), 1.0f);
	Manual->TriggerTrap(First);
	Wait(World, 1.5f);
	TestEqual(TEXT("TriggerTrap hurts the victim it names"), DamageTaken(First), 50.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356TrapDisarmTest, "GAME356.Trap.DisarmAlwaysDisarms",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356TrapDisarmTest::RunTest(const FString& Parameters)
{
	using namespace GAME356TrapTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;
	TestWorld.AddGameMode();
	AEnemyCharacterBase* Pawn = MakePawn(World, Outside);
	auto Prompt = [](const AInteractableTrap* Trap) { return Trap->InteractionPrompt.ToString(); };

	// Set off, disarmed before it fires: no hit, and it stays disarmed.
	AInteractableTrap* Trap = MakeTrap(World, FVector::ZeroVector, 1.0f);
	Trap->ResetDelay = 1.0f;
	Trap->TriggerTrap(Pawn);
	TestEqual(TEXT("Going off: prompt says Disarm"), Prompt(Trap), FString(TEXT("Disarm")));
	Trap->OnInteract(nullptr);
	TestFalse(TEXT("Disarm during the delay disarms"), Trap->bIsArmed);
	TestEqual(TEXT("Prompt now says Arm"), Prompt(Trap), FString(TEXT("Arm")));
	Wait(World, 3.0f);
	TestEqual(TEXT("The hit was cancelled"), DamageTaken(Pawn), 0.0f);
	TestFalse(TEXT("Still disarmed later"), Trap->bIsArmed);

	// Armed again, fires, disarmed while resetting: the reset must not arm it.
	Trap->OnInteract(nullptr);
	TestTrue(TEXT("Arm arms"), Trap->bIsArmed);
	Trap->TriggerTrap(Pawn);
	Wait(World, 1.5f);
	TestEqual(TEXT("It fired"), DamageTaken(Pawn), 25.0f);
	Trap->OnInteract(nullptr);
	TestFalse(TEXT("Disarm while resetting disarms"), Trap->bIsArmed);
	Wait(World, 2.0f);
	TestFalse(TEXT("The reset leaves it disarmed"), Trap->bIsArmed || Trap->bIsActive);

	// Left alone, it still resets and arms itself.
	Trap->OnInteract(nullptr);
	Trap->TriggerTrap(Pawn);
	Wait(World, 3.0f);
	TestTrue(TEXT("Left alone: armed again after the reset"), Trap->bIsArmed && !Trap->bIsActive);

	// Prompts that start out right
	AInteractableTrap* StartsDisarmed = World->SpawnActorDeferred<AInteractableTrap>(AInteractableTrap::StaticClass(), FTransform::Identity);
	StartsDisarmed->bIsArmed = false;
	StartsDisarmed->bTriggerOnOverlap = false;
	StartsDisarmed->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("Placed disarmed: prompt says Arm"), Prompt(StartsDisarmed), FString(TEXT("Arm")));

	AInteractableTrap* OneShot = MakeTrap(World, FVector(9000.0, 0.0, 0.0), 0.0f);
	OneShot->bCanReset = false;
	OneShot->TriggerTrap(Pawn);
	TestEqual(TEXT("Spent one-shot trap: prompt says Arm"), Prompt(OneShot), FString(TEXT("Arm")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356TrapStandingTest, "GAME356.Trap.HitsAgainOnEveryReset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356TrapStandingTest::RunTest(const FString& Parameters)
{
	using namespace GAME356TrapTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;
	TestWorld.AddGameMode();
	AEnemyCharacterBase* Pawn = MakePawn(World, Outside);
	Pawn->HealthComp->MaxHealth = Pawn->HealthComp->CurrentHealth = 100.0f;

	AInteractableTrap* Trap = MakeTrap(World, FVector::ZeroVector, 0.0f);
	Trap->ResetDelay = 1.0f;
	MoveTo(Pawn, FVector::ZeroVector);
	TestEqual(TEXT("Hit on stepping in"), DamageTaken(Pawn), 25.0f);
	Wait(World, 0.9f);
	TestEqual(TEXT("Not again before it resets"), DamageTaken(Pawn), 25.0f);
	Wait(World, 0.4f);
	TestEqual(TEXT("Standing still: hit again after the reset"), DamageTaken(Pawn), 50.0f);
	Wait(World, 1.2f);
	TestEqual(TEXT("And after the next one"), DamageTaken(Pawn), 75.0f);

	// Disarmed while they stand in it: safe. Armed again: hit without having to step out and in.
	Trap->DisarmTrap();
	Wait(World, 3.0f);
	TestEqual(TEXT("Disarmed: no more hits"), DamageTaken(Pawn), 75.0f);
	Pawn->HealthComp->Heal(75.0f);
	Trap->ArmTrap();
	Wait(World, 0.2f);
	TestEqual(TEXT("Armed under someone: hits them"), DamageTaken(Pawn), 25.0f);

	// Stepping out ends it
	MoveTo(Pawn, Outside);
	Wait(World, 3.0f);
	TestEqual(TEXT("Stepped out: no more hits"), DamageTaken(Pawn), 25.0f);

	// A body doesn't keep the trap going
	MoveTo(Pawn, FVector::ZeroVector);
	Pawn->HealthComp->Kill(nullptr);
	Wait(World, 3.0f);
	TestFalse(TEXT("A body lying in it doesn't set it off again"), Trap->bIsActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356TrapContinuousTest, "GAME356.Trap.ContinuousDamageOverTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356TrapContinuousTest::RunTest(const FString& Parameters)
{
	using namespace GAME356TrapTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;
	TestWorld.AddGameMode();
	AEnemyCharacterBase* Pawn = MakePawn(World, Outside);

	auto MakeFire = [World](double X, float Delay, float Linger)
	{
		AInteractableTrap* Trap = MakeTrap(World, FVector(X, 0.0, 0.0), Delay);
		Trap->DamageMode = ETrapDamageMode::Continuous;
		Trap->Damage = 2.0f;
		Trap->DamageInterval = 0.5f;
		Trap->LingerTime = Linger;
		return Trap;
	};
	auto Run = [](AInteractableTrap* Trap, float Seconds)
	{
		for (int32 i = 0; i < FMath::RoundToInt(Seconds * 20.0f); ++i) { GAME356Tests::TickActor(Trap, 0.05f); }
	};
	auto Fresh = [Pawn]() { MoveTo(Pawn, Outside); Pawn->HealthComp->Heal(1000.0f); };

	// Stand in it for 2 seconds: a hit at once, then one every half second
	AInteractableTrap* Fire = MakeFire(0.0, 0.0f, 0.0f);
	MoveTo(Pawn, FVector::ZeroVector);
	TestEqual(TEXT("Stepping in isn't a full strike"), DamageTaken(Pawn), 0.0f);
	Run(Fire, 0.05f);
	TestEqual(TEXT("First hit at once"), DamageTaken(Pawn), 2.0f);
	TestTrue(TEXT("On while it hurts someone"), Fire->bIsActive && Fire->IsHurting(Pawn));
	Run(Fire, 2.0f);
	TestEqual(TEXT("Then one every half second"), DamageTaken(Pawn), 10.0f);
	MoveTo(Pawn, Outside);
	Run(Fire, 2.0f);
	TestEqual(TEXT("No linger: stops when they step out"), DamageTaken(Pawn), 10.0f);
	TestTrue(TEXT("Off, and still armed"), !Fire->bIsActive && Fire->bIsArmed);

	// Hopping in and out must not hurt faster than standing still
	Fresh();
	for (int32 i = 0; i < 10; ++i)
	{
		MoveTo(Pawn, FVector::ZeroVector);
		Run(Fire, 0.05f);
		MoveTo(Pawn, Outside);
		Run(Fire, 0.05f);
	}
	TestTrue(*FString::Printf(TEXT("A second of hopping hurts at most as much as standing (%.0f)"), DamageTaken(Pawn)), DamageTaken(Pawn) > 0.0f && DamageTaken(Pawn) <= 6.0f);
	Run(Fire, 1.0f);

	// Linger: 2 seconds of burning after stepping out is 4 more hits
	Fresh();
	AInteractableTrap* Burn = MakeFire(10000.0, 0.0f, 2.0f);
	MoveTo(Pawn, FVector(10000.0, 0.0, 0.0));
	Run(Burn, 0.1f);
	TestEqual(TEXT("Caught fire"), DamageTaken(Pawn), 2.0f);
	MoveTo(Pawn, Outside);
	Run(Burn, 1.0f);
	TestTrue(TEXT("Still burning outside"), Burn->IsHurting(Pawn) && DamageTaken(Pawn) == 6.0f);
	Run(Burn, 3.0f);
	TestTrue(*FString::Printf(TEXT("Burns out after about 2 seconds (%.0f)"), DamageTaken(Pawn)), DamageTaken(Pawn) == 8.0f || DamageTaken(Pawn) == 10.0f);
	TestFalse(TEXT("Off once nobody burns"), Burn->bIsActive || Burn->IsHurting(Pawn));

	// Trigger Delay is a grace period
	Fresh();
	AInteractableTrap* Slow = MakeFire(20000.0, 1.0f, 2.0f);
	MoveTo(Pawn, FVector(20000.0, 0.0, 0.0));
	Run(Slow, 0.8f);
	MoveTo(Pawn, Outside);
	Run(Slow, 3.0f);
	TestEqual(TEXT("Out before the delay ends: never hurt, no burn"), DamageTaken(Pawn), 0.0f);

	// Disarming stops it, even with someone inside. A Blueprint can still name a victim.
	MoveTo(Pawn, FVector::ZeroVector);
	Run(Fire, 0.05f);
	Fire->OnInteract(nullptr);
	const float Before = DamageTaken(Pawn);
	Run(Fire, 2.0f);
	TestEqual(TEXT("Disarmed: no more damage"), DamageTaken(Pawn), Before);
	Fire->OnInteract(nullptr);
	Run(Fire, 0.05f);
	TestTrue(TEXT("Armed again under them: hurts again"), DamageTaken(Pawn) > Before);
	Fresh();
	Run(Fire, 1.0f);
	Pawn->HealthComp->Heal(1000.0f);
	Fire->TriggerTrap(Pawn);
	Run(Fire, 2.0f);
	TestEqual(TEXT("TriggerTrap hurts its victim once"), DamageTaken(Pawn), 2.0f);

	Pawn->HealthComp->Kill(nullptr);
	MoveTo(Pawn, FVector::ZeroVector);
	Run(Fire, 1.0f);
	TestFalse(TEXT("A body doesn't keep it on"), Fire->bIsActive);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
