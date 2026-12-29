// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// InteractableLight switches its own light and effect components with Is Lit (no Blueprint needed).

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Algo/Reverse.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Components/PointLightComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Interactables/InteractableLight.h"
#include "Interactables/InteractableSequenceGate.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356LightStartSyncTest, "GAME356.Light.LinkedLightsStartInSync",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356LightStartSyncTest::RunTest(const FString& Parameters)
{
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	auto MakeLight = [World](bool bLit)
	{
		AInteractableLight* Light = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
		Light->bIsLit = bLit;
		return Light;
	};

	// Linked light begins play before or after its master: same result. Chain: Master > Middle > Last.
	for (const bool bMasterFirst : { true, false })
	{
		const FString Order = bMasterFirst ? TEXT("Master first: ") : TEXT("Master last: ");
		AInteractableLight* Master = MakeLight(true);
		AInteractableLight* Middle = MakeLight(false);
		AInteractableLight* Last = MakeLight(false);
		Master->LinkedInteractables = { Middle };
		Middle->LinkedInteractables = { Last };

		AInteractableSequenceGate* Gate = World->SpawnActorDeferred<AInteractableSequenceGate>(
			AInteractableSequenceGate::StaticClass(), FTransform::Identity);
		Gate->RequiredInteractables = { Middle };

		TArray<AActor*> StartOrder = { Master, Middle, Last, Gate };
		if (!bMasterFirst) { Algo::Reverse(StartOrder); }
		for (AActor* Actor : StartOrder) { Actor->FinishSpawning(FTransform::Identity); }
		GAME356Tests::TickTimers(World, 0.1f);

		TestTrue(Order + TEXT("linked light starts lit like its master"), Middle->bIsLit && Middle->bIsActive);
		TestTrue(Order + TEXT("and so does the light linked to that one"), Last->bIsLit && Last->bIsActive);
		TestTrue(Order + TEXT("a gate sees the corrected state"), Gate->bIsActive);

		Master->TurnOff();
		TestFalse(Order + TEXT("turning the master off turns the linked light off"), Middle->bIsLit);
	}

	// Propagate mode toggles each light, so opposite starting states are kept
	AInteractableLight* Master = MakeLight(true);
	AInteractableLight* Opposite = MakeLight(false);
	Master->bPropagateInteractionToLinked = true;
	Master->LinkedInteractables = { Opposite };
	Master->FinishSpawning(FTransform::Identity);
	Opposite->FinishSpawning(FTransform::Identity);
	GAME356Tests::TickTimers(World, 0.1f);
	TestFalse(TEXT("Propagate mode: opposite start is kept"), Opposite->bIsLit);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356LightSettingsTest, "GAME356.Light.SettingsAreHonored",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356LightSettingsTest::RunTest(const FString& Parameters)
{
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	// Is Reusable off: the player can use it once. Links and Blueprint still work.
	AInteractableLight* OneUse = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
	OneUse->bIsLit = false;
	OneUse->bIsReusable = false;
	OneUse->ToggleCooldown = 0.0f;
	OneUse->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("One-use light can be used"), OneUse->CanInteract(nullptr));
	OneUse->OnInteract(nullptr);
	TestTrue(TEXT("First use lights it"), OneUse->bIsLit);
	TestFalse(TEXT("No longer usable"), OneUse->CanInteract(nullptr));
	OneUse->OnInteract(nullptr);
	TestTrue(TEXT("Second use does nothing"), OneUse->bIsLit);
	OneUse->TurnOff();
	TestFalse(TEXT("Blueprint can still turn it off"), OneUse->bIsLit);

	// Is Active follows Is Lit and can't be set by hand on a light
	const FProperty* IsActive = AInteractableBase::StaticClass()->FindPropertyByName(TEXT("bIsActive"));
	TestFalse(TEXT("Is Active is greyed out on lights"), OneUse->CanEditChange(IsActive));
	TestTrue(TEXT("Is Active is editable on doors"), World->SpawnActor<AInteractableDoor>()->CanEditChange(IsActive));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGAME356LightSoundPromptTest, "GAME356.Light.PlaysSoundsAndClearsPrompt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGAME356LightSoundPromptTest::RunTest(const FString& Parameters)
{
	GAME356Tests::FTestWorld TestWorld;
	UWorld* World = TestWorld.World;

	auto MakeLight = [World](bool bCanToggle, bool bReusable)
	{
		AInteractableLight* Light = World->SpawnActorDeferred<AInteractableLight>(AInteractableLight::StaticClass(), FTransform::Identity);
		Light->bIsLit = false;
		Light->bCanToggle = bCanToggle;
		Light->bIsReusable = bReusable;
		Light->ToggleCooldown = 0.0f;
		Light->FinishSpawning(FTransform::Identity);
		return Light;
	};

	// Sounds
	USoundWave* On = NewObject<USoundWave>();
	USoundWave* Off = NewObject<USoundWave>();
	USoundWave* Use = NewObject<USoundWave>();
	AInteractableLight* Light = MakeLight(true, true);
	Light->ActivateSound = On;
	Light->DeactivateSound = Off;
	TestTrue(TEXT("Silent at the start"), Light->AudioComponent->Sound == nullptr);
	Light->TurnOn();
	TestTrue(TEXT("Turning on plays Activate Sound"), Light->AudioComponent->Sound == On);
	Light->TurnOff();
	TestTrue(TEXT("Turning off plays Deactivate Sound"), Light->AudioComponent->Sound == Off);

	AInteractableLight* Master = MakeLight(true, true);
	Master->LinkedInteractables = { Light };
	Master->TurnOn();
	TestTrue(TEXT("Lit by a link: plays Activate Sound"), Light->bIsLit && Light->AudioComponent->Sound == On);

	Light->InteractSound = Use;
	Light->OnInteract(nullptr);
	TestTrue(TEXT("Using it plays Interact Sound"), !Light->bIsLit && Light->AudioComponent->Sound == Use);

	// Prompts
	TestFalse(TEXT("Usable light has a prompt"), Light->InteractionPrompt.IsEmpty());
	AInteractableLight* Fixed = MakeLight(false, true);
	TestFalse(TEXT("Can Toggle off: not usable"), Fixed->CanInteract(nullptr));
	TestTrue(TEXT("Can Toggle off: no prompt"), Fixed->InteractionPrompt.IsEmpty());
	Fixed->TurnOn();
	TestTrue(TEXT("Can Toggle off: Blueprint and links still work, still no prompt"), Fixed->bIsLit && Fixed->InteractionPrompt.IsEmpty());
	Fixed->SetCanToggle(true);
	TestTrue(TEXT("Can Toggle turned on in play: usable, with a prompt"), Fixed->CanInteract(nullptr) && !Fixed->InteractionPrompt.IsEmpty());

	// One-use light: prompt goes after its use, and comes back if a gate resets it
	AInteractableLight* First = MakeLight(true, false);
	AInteractableLight* Second = MakeLight(true, false);
	AInteractableLight* Third = MakeLight(true, false);
	AInteractableSequenceGate* Gate = World->SpawnActorDeferred<AInteractableSequenceGate>(
		AInteractableSequenceGate::StaticClass(), FTransform::Identity);
	Gate->SequenceMode = ESequenceMode::OrderedSequence;
	Gate->RequiredInteractables = { First, Second, Third };
	Gate->FinishSpawning(FTransform::Identity);
	GAME356Tests::TickTimers(World, 0.1f);
	First->OnInteract(nullptr);
	TestTrue(TEXT("Used up: no prompt"), First->InteractionPrompt.IsEmpty());
	Third->OnInteract(nullptr); // wrong order
	for (int32 i = 0; i < 10; ++i) { GAME356Tests::TickTimers(World, 0.1f); }
	TestTrue(TEXT("Reset by a gate: usable, with a prompt again"),
		!First->bIsLit && First->CanInteract(nullptr) && !First->InteractionPrompt.IsEmpty());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
