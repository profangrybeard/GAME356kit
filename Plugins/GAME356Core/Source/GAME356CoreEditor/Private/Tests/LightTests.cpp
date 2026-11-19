// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// InteractableLight switches its own light and effect components with Is Lit (no Blueprint needed).

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/PointLightComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Interactables/InteractableLight.h"
#include "Interactables/InteractableDoor.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356LightTests
{
	struct FTorch
	{
		AInteractableLight* Light = nullptr;
		UPointLightComponent* Bulb = nullptr;
		UParticleSystemComponent* Flame = nullptr;
	};

	/** A torch built like a student Blueprint: an InteractableLight with a point light and a flame effect. */
	FTorch MakeTorch(UWorld* World, bool bStartLit, bool bAutoToggle = true)
	{
		FTorch T;
		T.Light = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
		T.Light->bIsLit = bStartLit;
		T.Light->bAutoToggleComponents = bAutoToggle;
		T.Bulb = NewObject<UPointLightComponent>(T.Light, TEXT("Bulb"));
		T.Bulb->SetupAttachment(T.Light->GetRootComponent());
		T.Bulb->RegisterComponent();
		T.Flame = NewObject<UParticleSystemComponent>(T.Light, TEXT("Flame"));
		T.Flame->SetupAttachment(T.Light->GetRootComponent());
		T.Flame->RegisterComponent();
		T.Light->FinishSpawning(FTransform::Identity); // runs BeginPlay, which applies Is Lit
		return T;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356LightTogglesComponentsTest, "GAME356.Light.TogglesOwnComponents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356LightTogglesComponentsTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LightTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	FTorch Unlit = MakeTorch(World, /*bStartLit=*/false);
	TestTrue(TEXT("Components registered"), Unlit.Bulb->IsRegistered() && Unlit.Flame->IsRegistered());
	TestFalse(TEXT("Is Lit off: point light starts hidden"), Unlit.Bulb->IsVisible());
	TestFalse(TEXT("Is Lit off: flame starts hidden"), Unlit.Flame->IsVisible());

	Unlit.Light->TurnOn();
	TestTrue(TEXT("Turn On: point light shows"), Unlit.Bulb->IsVisible());
	TestTrue(TEXT("Turn On: flame shows"), Unlit.Flame->IsVisible());

	Unlit.Light->TurnOff();
	TestFalse(TEXT("Turn Off: point light hides"), Unlit.Bulb->IsVisible());
	TestFalse(TEXT("Turn Off: flame hides"), Unlit.Flame->IsVisible());

	FTorch Lit = MakeTorch(World, /*bStartLit=*/true);
	TestTrue(TEXT("Is Lit on: point light starts visible"), Lit.Bulb->IsVisible());

	FTorch Manual = MakeTorch(World, /*bStartLit=*/true, /*bAutoToggle=*/false);
	Manual.Light->TurnOff();
	TestFalse(TEXT("Auto toggle off: Is Lit still changes"), Manual.Light->bIsLit);
	TestTrue(TEXT("Auto toggle off: components are left alone for the Blueprint to handle"), Manual.Bulb->IsVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356LightFollowsDoorTest, "GAME356.Light.FollowsLinkedDoor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356LightFollowsDoorTest::RunTest(const FString& Parameters)
{
	using namespace GAME356LightTests;
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	FTorch Torch = MakeTorch(World, /*bStartLit=*/false);
	AInteractableDoor* Door = World->SpawnActor<AInteractableDoor>(FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator);
	Door->InteractionCooldown = 0.0f;
	Door->LinkedInteractables.Add(Torch.Light);

	Door->OpenDoor(nullptr);
	for (int32 i = 0; i < 4; ++i) { GAME356Tests::TickActor(Door, 0.5f); }
	TestTrue(TEXT("Door fully open: linked torch's light shows"), Torch.Bulb->IsVisible());

	Door->CloseDoor();
	for (int32 i = 0; i < 4; ++i) { GAME356Tests::TickActor(Door, 0.5f); }
	TestFalse(TEXT("Door fully closed: linked torch's light hides"), Torch.Bulb->IsVisible());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
