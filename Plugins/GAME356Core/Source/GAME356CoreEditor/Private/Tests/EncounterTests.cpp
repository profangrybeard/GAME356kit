// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// An encounter clears however its enemies leave (audit item B3): killed, fallen out of the world,
// or destroyed from Blueprint. An enemy that dies and is then destroyed only counts once.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "GameFramework/DamageType.h"
#include "Components/HealthComponent.h"
#include "AI/EncounterTrigger.h"
#include "AI/EnemyCharacterBase.h"
#include "Interactables/InteractableDoor.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356EncounterEnemyRemovedTest, "GAME356.Encounter.ClearsWhenEnemiesRemoved",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356EncounterEnemyRemovedTest::RunTest(const FString& Parameters)
{
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	AInteractableDoor* Door = World->SpawnActor<AInteractableDoor>(FVector::ZeroVector, FRotator::ZeroRotator);
	AEncounterTrigger* Encounter = World->SpawnActor<AEncounterTrigger>(FVector(1000.0, 0.0, 0.0), FRotator::ZeroRotator);
	Encounter->EnemyClass = AEnemyCharacterBase::StaticClass();
	Encounter->EnemyCount = 3;
	Encounter->LinkedInteractables = { Door };

	Encounter->StartEncounter();
	if (!TestEqual(TEXT("Three enemies spawned"), Encounter->SpawnedEnemies.Num(), 3))
	{
		return false;
	}
	AEnemyCharacterBase* Killed = Encounter->SpawnedEnemies[0];
	AEnemyCharacterBase* Faller = Encounter->SpawnedEnemies[1];
	AEnemyCharacterBase* Removed = Encounter->SpawnedEnemies[2];

	// Killed normally, then its body is destroyed: counts once, not twice.
	Killed->HealthComp->Kill(nullptr);
	Killed->Destroy();
	TestEqual(TEXT("A killed enemy whose body is then destroyed counts once"), Encounter->GetEnemiesRemaining(), 2);
	TestTrue(TEXT("Encounter still on with enemies left"), Encounter->bEncounterActive);

	// Falls out of the world (KillZ) without dying.
	Faller->FellOutOfWorld(*GetDefault<UDamageType>());
	TestEqual(TEXT("An enemy that falls out of the world counts as gone"), Encounter->GetEnemiesRemaining(), 1);
	TestTrue(TEXT("Encounter still on with one enemy left"), Encounter->bEncounterActive);
	TestEqual(TEXT("Door still barred mid-fight"), Door->GetLockType(), EDoorLockType::Barred);

	// Destroyed from Blueprint without dying.
	Removed->Destroy();
	TestEqual(TEXT("A destroyed enemy counts as gone"), Encounter->GetEnemiesRemaining(), 0);
	TestFalse(TEXT("Encounter clears when the last enemy is destroyed"), Encounter->bEncounterActive);
	TestEqual(TEXT("Door unlocked again on clear"), Door->GetLockType(), EDoorLockType::None);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
