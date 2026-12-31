// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// A hit takes its damage off once, whether or not the Blueprint also handles Event Any Damage (audit B23).

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AI/EnemyCharacterBase.h"
#include "Components/HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PlayerCharacterBase.h"
#include "GAME356TestActors.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356DamageOnceTest, "GAME356.Damage.EachHitCountsOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356DamageOnceTest::RunTest(const FString& Parameters)
{
	GAME356Tests::FTestWorld TestWorld;
	TestWorld.AddGameMode(); // pawns ignore damage without one

	double X = 0.0;
	for (UClass* Class : { APlayerCharacterBase::StaticClass(), AEnemyCharacterBase::StaticClass() })
	{
		for (const bool bForwards : { false, true })
		{
			const FString Case = Class->GetName() + (bForwards ? TEXT(", Blueprint handles it too: ") : TEXT(": "));
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AActor* Target = TestWorld.World->SpawnActor<AActor>(Class, FVector(X += 500.0, 0.0, 0.0), FRotator::ZeroRotator, Params);
			if (bForwards)
			{
				UGAME356TestDamageForwarder* Forwarder = NewObject<UGAME356TestDamageForwarder>(Target);
				Forwarder->RegisterComponent();
				Target->OnTakeAnyDamage.AddDynamic(Forwarder, &UGAME356TestDamageForwarder::OnDamage);
			}
			UHealthComponent* Health = Target->FindComponentByClass<UHealthComponent>();
			const float Full = Health->CurrentHealth;
			UGameplayStatics::ApplyDamage(Target, 10.0f, nullptr, nullptr, nullptr);
			TestEqual(*(Case + TEXT("10 damage takes 10")), Health->CurrentHealth, Full - 10.0f);
			UGameplayStatics::ApplyDamage(Target, 10000.0f, nullptr, nullptr, nullptr);
			TestTrue(*(Case + TEXT("a big hit kills")), Health->bIsDead);
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
