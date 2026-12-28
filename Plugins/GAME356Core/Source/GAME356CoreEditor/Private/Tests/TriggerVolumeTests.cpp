// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Trigger volumes with an ActivationDelay (audit item B7). While Inside Only: the player must stay
// inside for the whole delay, and leaving early cancels it. Enter / Exit: entering commits, so the
// volume still turns on after the delay, stays on for MinimumOnTime so linked things visibly react,
// then turns back off if nobody is inside. Neither mode stays on with nobody inside.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "GameFramework/Character.h"
#include "Interactables/InteractableTriggerVolume.h"
#include "Interactables/InteractableDoor.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356TriggerTests
{
	const FVector Outside(0.0, 5000.0, 0.0);

	AInteractableTriggerVolume* MakeVolume(UWorld* World, const FVector& Location, ETriggerActivation Mode)
	{
		AInteractableTriggerVolume* Volume = World->SpawnActorDeferred<AInteractableTriggerVolume>(
			AInteractableTriggerVolume::StaticClass(), FTransform(Location));
		Volume->ActivationMode = Mode;
		Volume->ActivationDelay = 1.0f;
		Volume->BoxExtent = FVector(200.0);
		Volume->FinishSpawning(FTransform(Location));
		return Volume;
	}

	void MoveTo(ACharacter* Player, const FVector& Location)
	{
		Player->SetActorLocation(Location, /*bSweep=*/false, nullptr, ETeleportType::TeleportPhysics);
	}

	/** Run the timers for Seconds in 0.1 s frames, like real play. */
	void Wait(UWorld* World, float Seconds)
	{
		for (float T = 0.0f; T < Seconds - KINDA_SMALL_NUMBER; T += 0.1f)
		{
			GAME356Tests::TickTimers(World, 0.1f);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356TriggerDelayTest, "GAME356.Trigger.ActivationDelayNeedsSomeoneInside",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356TriggerDelayTest::RunTest(const FString& Parameters)
{
	using namespace GAME356TriggerTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACharacter* Player = World->SpawnActor<ACharacter>(ACharacter::StaticClass(), Outside, FRotator::ZeroRotator, Params);
	if (!TestNotNull(TEXT("Player spawned"), Player))
	{
		return false;
	}

	// While Inside Only
	{
		const FVector Center(0.0, 0.0, 0.0);
		AInteractableTriggerVolume* Volume = MakeVolume(World, Center, ETriggerActivation::WhileInside);

		MoveTo(Player, Center);
		TestTrue(TEXT("Player is inside the volume"), Volume->IsOverlappingActor(Player));
		Wait(World, 0.5f);
		TestFalse(TEXT("While Inside: not on before the delay ends"), Volume->bIsActive);
		MoveTo(Player, Outside);
		Wait(World, 2.0f);
		TestFalse(TEXT("While Inside: leaving before the delay ends cancels it"), Volume->bIsActive);

		MoveTo(Player, Center);
		TestTrue(TEXT("Player is inside the volume"), Volume->IsOverlappingActor(Player));
		Wait(World, 1.5f);
		TestTrue(TEXT("While Inside: staying for the whole delay turns it on"), Volume->bIsActive);
		MoveTo(Player, Outside);
		TestFalse(TEXT("While Inside: leaving turns it off"), Volume->bIsActive);
	}

	// Enter / Exit, with a linked door to see the brief turn-on
	{
		const FVector Center(3000.0, 0.0, 0.0);
		AInteractableTriggerVolume* Volume = MakeVolume(World, Center, ETriggerActivation::OnEnterExit);
		AInteractableDoor* Door = World->SpawnActor<AInteractableDoor>(FVector(3000.0, -2000.0, 0.0), FRotator::ZeroRotator);
		Volume->LinkedInteractables = { Door };

		MoveTo(Player, Center);
		TestTrue(TEXT("Player is inside the volume"), Volume->IsOverlappingActor(Player));
		Wait(World, 0.5f);
		MoveTo(Player, Outside);
		Wait(World, 0.7f); // delay (1 s) has ended, MinimumOnTime (1 s) has not
		TestTrue(TEXT("Enter / Exit: entering commits, so it turns on after the delay"), Volume->bIsActive);
		GAME356Tests::TickActor(Door, 0.25f);
		TestTrue(TEXT("Enter / Exit: the linked door is visibly opening"), Door->CurrentOpenProgress > 0.0f);
		Wait(World, 1.5f);
		TestFalse(TEXT("Enter / Exit: doesn't stay on with nobody inside"), Volume->bIsActive);
		for (int32 i = 0; i < 4; ++i)
		{
			GAME356Tests::TickActor(Door, 0.5f);
		}
		TestTrue(TEXT("Enter / Exit: the linked door closes again"), Door->IsFullyClosed());

		MoveTo(Player, Center);
		TestTrue(TEXT("Player is inside the volume"), Volume->IsOverlappingActor(Player));
		Wait(World, 1.5f);
		TestTrue(TEXT("Enter / Exit: on after the delay while inside"), Volume->bIsActive);
		MoveTo(Player, Outside);
		TestFalse(TEXT("Enter / Exit: leaving turns it off"), Volume->bIsActive);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
