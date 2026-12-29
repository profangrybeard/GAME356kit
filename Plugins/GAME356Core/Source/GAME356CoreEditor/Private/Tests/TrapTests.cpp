// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Traps hurt whoever is inside when they fire (audit item B8). With a TriggerDelay, stepping out in
// time is safe, and someone who walked in after the trap was set off is hurt too.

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

#endif // WITH_DEV_AUTOMATION_TESTS
