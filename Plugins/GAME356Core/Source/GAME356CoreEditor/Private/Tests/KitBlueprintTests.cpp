// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Interactables move their own parts (component tags "Moving" and "LitOnly"), and the kit's ready-made
// Blueprints and Place Actors items can be seen, targeted and used as soon as they're placed (audit A1).

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "IPlacementModeModule.h"
#include "Engine/Blueprint.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/HealthComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/KeyInventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "PlayerCharacterBase.h"
#include "AI/EncounterTrigger.h"
#include "Interactables/InteractableButton.h"
#include "Interactables/InteractableDialogue.h"
#include "Interactables/InteractableInventoryItem.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableLight.h"
#include "Interactables/InteractablePickup.h"
#include "Interactables/InteractableReadable.h"
#include "Interactables/InteractableSequenceGate.h"
#include "Interactables/InteractableTrap.h"
#include "Interactables/InteractableTriggerVolume.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356KitBlueprintTests
{
	const TCHAR* Folder = TEXT("/Game/_Kit/Blueprints/Interactables/");

	/** Spawn a kit Blueprint by name, or null if it's missing. */
	template <typename T>
	T* SpawnKit(UWorld* World, const TCHAR* Name, TFunctionRef<void(T*)> Setup = [](T*) {})
	{
		UClass* Class = LoadClass<T>(nullptr, *FString::Printf(TEXT("%s%s.%s_C"), Folder, Name, Name));
		if (!Class)
		{
			return nullptr;
		}
		T* Actor = World->SpawnActorDeferred<T>(Class, FTransform::Identity);
		Setup(Actor);
		Actor->FinishSpawning(FTransform::Identity);
		return Actor;
	}

	/** Spawn a plain class with one tagged part, placed at Rest. */
	template <typename T>
	USceneComponent* SpawnWithPart(UWorld* World, T*& OutActor, const TCHAR* Tag, const FTransform& Rest)
	{
		OutActor = World->SpawnActorDeferred<T>(T::StaticClass(), FTransform::Identity);
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(OutActor, TEXT("Part"));
		Part->ComponentTags.Add(Tag);
		Part->SetupAttachment(OutActor->GetRootComponent());
		Part->SetRelativeTransform(Rest);
		Part->RegisterComponent();
		return Part;
	}

	USceneComponent* FindTagged(AActor* Actor, const TCHAR* Tag)
	{
		TArray<UActorComponent*> Found = Actor->GetComponentsByTag(USceneComponent::StaticClass(), Tag);
		return Found.Num() == 1 ? Cast<USceneComponent>(Found[0]) : nullptr;
	}

	void Animate(AActor* Actor, float Seconds)
	{
		for (float T = 0.0f; T < Seconds; T += 0.05f)
		{
			GAME356Tests::TickActor(Actor, 0.05f);
		}
	}

	/** Can the player's interaction trace hit any part of this actor? */
	bool BlocksInteractionTrace(const AActor* Actor)
	{
		TInlineComponentArray<UPrimitiveComponent*> Parts(Actor);
		for (const UPrimitiveComponent* Part : Parts)
		{
			if (Part->IsQueryCollisionEnabled() && Part->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block)
			{
				const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Part);
				if (!Mesh || Mesh->GetStaticMesh())
				{
					return true;
				}
			}
		}
		return false;
	}

	/** Is there a mesh the player can see? */
	bool HasVisibleMesh(const AActor* Actor)
	{
		TInlineComponentArray<UMeshComponent*> Meshes(Actor);
		for (const UMeshComponent* Mesh : Meshes)
		{
			const UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Mesh);
			if (Mesh->IsVisible() && (!Static || Static->GetStaticMesh()))
			{
				return true;
			}
		}
		return false;
	}
}

#define GAME356_TEST(ClassName, TestName) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(ClassName, TestName, EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter) \
	bool ClassName::RunTest(const FString& Parameters)

GAME356_TEST(FGAME356LeverPartTest, "GAME356.Parts.LeverSwingsTaggedPart")
{
	using namespace GAME356KitBlueprintTests;
	GAME356Tests::FTestWorld TestWorld;

	AInteractableLever* Lever = nullptr;
	USceneComponent* Part = SpawnWithPart(TestWorld.World, Lever, TEXT("Moving"),
		FTransform(FRotator(-30.0, 0.0, 0.0), FVector(0.0, 0.0, 80.0), FVector(0.1)));
	Lever->OffAngle = 0.0f;
	Lever->OnAngle = 60.0f;
	Lever->FinishSpawning(FTransform::Identity);

	TestEqual(TEXT("Off: where it was placed"), Part->GetRelativeRotation().Pitch, -30.0, 0.1);
	Lever->OnInteract(nullptr);
	Animate(Lever, 0.5f);
	TestEqual(TEXT("On: swung by On Angle from where it was placed"), Part->GetRelativeRotation().Pitch, 30.0, 0.1);
	TestTrue(TEXT("The pivot stays put"), Part->GetRelativeLocation().Equals(FVector(0.0, 0.0, 80.0), 0.1));
	Lever->OnInteract(nullptr);
	Animate(Lever, 0.5f);
	TestEqual(TEXT("Off again: back where it was"), Part->GetRelativeRotation().Pitch, -30.0, 0.1);

	AInteractableLever* StartsOn = nullptr;
	USceneComponent* OnPart = SpawnWithPart(TestWorld.World, StartsOn, TEXT("Moving"), FTransform::Identity);
	StartsOn->bIsActive = true;
	StartsOn->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("A lever placed on starts swung"), OnPart->GetRelativeRotation().Pitch, 45.0, 0.1);

	AInteractableLever* Untagged = nullptr;
	USceneComponent* Other = SpawnWithPart(TestWorld.World, Untagged, TEXT("SomethingElse"), FTransform::Identity);
	Untagged->FinishSpawning(FTransform::Identity);
	Untagged->OnInteract(nullptr);
	Animate(Untagged, 0.5f);
	TestTrue(TEXT("Parts without the tag are left alone"), Other->GetRelativeTransform().Equals(FTransform::Identity));
	return true;
}

GAME356_TEST(FGAME356ButtonPartTest, "GAME356.Parts.ButtonPressesTaggedPart")
{
	using namespace GAME356KitBlueprintTests;
	GAME356Tests::FTestWorld TestWorld;

	// Mounted on a wall facing +X, and scaled, like a real cap: it must still press in by whole units
	AInteractableButton* Button = nullptr;
	USceneComponent* Part = SpawnWithPart(TestWorld.World, Button, TEXT("Moving"),
		FTransform(FRotator(-90.0, 0.0, 0.0), FVector(10.0, 0.0, 0.0), FVector(0.2)));
	Button->PressDepth = 5.0f;
	Button->FinishSpawning(FTransform::Identity);

	Button->OnInteract(nullptr);
	Animate(Button, 0.3f);
	TestTrue(TEXT("Pressed: 5 units into the wall"), Part->GetRelativeLocation().Equals(FVector(5.0, 0.0, 0.0), 0.1));
	Button->OnInteract(nullptr);
	Animate(Button, 0.3f);
	TestTrue(TEXT("Released: back out"), Part->GetRelativeLocation().Equals(FVector(10.0, 0.0, 0.0), 0.1));
	return true;
}

GAME356_TEST(FGAME356TrapPartTest, "GAME356.Parts.TrapStrikesWithTaggedPart")
{
	using namespace GAME356KitBlueprintTests;
	GAME356Tests::FTestWorld TestWorld;

	for (const bool bCanReset : { true, false })
	{
		const FString Case = bCanReset ? TEXT("Resets: ") : TEXT("Fires once: ");
		AInteractableTrap* Trap = nullptr;
		USceneComponent* Part = SpawnWithPart(TestWorld.World, Trap, TEXT("Moving"), FTransform(FVector(0.0, 0.0, -20.0)));
		Trap->bCanReset = bCanReset;
		Trap->ResetDelay = 1.0f;
		Trap->FinishSpawning(FTransform::Identity);

		Animate(Trap, 0.5f);
		TestEqual(*(Case + TEXT("armed, parts rest")), Part->GetRelativeLocation().Z, -20.0, 0.1);

		// Twice, because a trap that can't reset stays active after the first time
		for (int32 Shot = 1; Shot <= 2; ++Shot)
		{
			Trap->TriggerTrap(nullptr);
			Animate(Trap, 0.5f);
			TestEqual(*FString::Printf(TEXT("%sshot %d, parts out"), *Case, Shot), Part->GetRelativeLocation().Z, 30.0, 0.1);

			if (bCanReset)
			{
				for (int32 i = 0; i < 15; ++i) { GAME356Tests::TickTimers(TestWorld.World, 0.1f); }
			}
			else
			{
				Trap->ArmTrap();
			}
			Animate(Trap, 1.0f);
			TestEqual(*FString::Printf(TEXT("%sready after shot %d, parts back"), *Case, Shot), Part->GetRelativeLocation().Z, -20.0, 0.1);
		}
	}
	return true;
}

GAME356_TEST(FGAME356LitOnlyTest, "GAME356.Parts.LitOnlyPartShowsWhileLit")
{
	using namespace GAME356KitBlueprintTests;
	GAME356Tests::FTestWorld TestWorld;

	AInteractableLight* Light = nullptr;
	USceneComponent* Flame = SpawnWithPart(TestWorld.World, Light, TEXT("LitOnly"), FTransform::Identity);
	UStaticMeshComponent* Post = NewObject<UStaticMeshComponent>(Light, TEXT("Post"));
	Post->SetupAttachment(Light->GetRootComponent());
	Post->RegisterComponent();
	Light->bIsLit = false;
	Light->FinishSpawning(FTransform::Identity);

	TestFalse(TEXT("Starts unlit: flame hidden"), Flame->IsVisible());
	Light->TurnOn();
	TestTrue(TEXT("Lit: flame shows"), Flame->IsVisible());
	Light->TurnOff();
	TestFalse(TEXT("Unlit: flame hidden"), Flame->IsVisible());
	TestTrue(TEXT("The post always shows"), Post->IsVisible());
	return true;
}

GAME356_TEST(FGAME356KitBlueprintsTest, "GAME356.Content.ReadyMadeInteractablesWork")
{
	using namespace GAME356KitBlueprintTests;
	GAME356Tests::FTestWorld TestWorld;
	TestWorld.AddGameMode(); // pawns ignore damage without one
	UWorld* World = TestWorld.World;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APlayerCharacterBase* Player = World->SpawnActor<APlayerCharacterBase>(
		APlayerCharacterBase::StaticClass(), FVector(5000.0, 0.0, 0.0), FRotator::ZeroRotator, Params);
	UKeyInventoryComponent* Keys = Player->GetKeyInventory();
	UInventoryComponent* Items = Player->GetInventory();
	UHealthComponent* Health = Player->GetHealthComponent();

	auto Usable = [this](const AInteractableBase* Actor, const TCHAR* Name)
	{
		if (!TestNotNull(*FString::Printf(TEXT("%s exists"), Name), Actor))
		{
			return false;
		}
		TestTrue(*FString::Printf(TEXT("%s: the player can see it"), Name), HasVisibleMesh(Actor));
		TestTrue(*FString::Printf(TEXT("%s: the player can target it"), Name), BlocksInteractionTrace(Actor));
		return true;
	};

	if (AInteractableLever* Lever = SpawnKit<AInteractableLever>(World, TEXT("BP_Lever")); Usable(Lever, TEXT("BP_Lever")))
	{
		USceneComponent* Handle = FindTagged(Lever, TEXT("Moving"));
		if (TestNotNull(TEXT("BP_Lever has one moving part"), Handle))
		{
			const double Start = Handle->GetRelativeRotation().Pitch;
			Lever->OnInteract(Player);
			Animate(Lever, 0.5f);
			TestTrue(TEXT("BP_Lever: the handle swings when pulled"), FMath::Abs(Handle->GetRelativeRotation().Pitch - Start) > 30.0);
		}
	}

	if (AInteractableButton* Button = SpawnKit<AInteractableButton>(World, TEXT("BP_Button")); Usable(Button, TEXT("BP_Button")))
	{
		USceneComponent* Cap = FindTagged(Button, TEXT("Moving"));
		if (TestNotNull(TEXT("BP_Button has one moving part"), Cap))
		{
			const FVector Start = Cap->GetRelativeLocation();
			Button->OnInteract(Player);
			Animate(Button, 0.3f);
			const FVector Moved = Cap->GetRelativeLocation() - Start;
			TestTrue(TEXT("BP_Button: the cap presses into the wall, not sideways"), Moved.X < -3.0 && FMath::Abs(Moved.Y) < 0.1 && FMath::Abs(Moved.Z) < 0.1);
		}
	}

	if (AInteractableLight* Torch = SpawnKit<AInteractableLight>(World, TEXT("BP_Torch")); Usable(Torch, TEXT("BP_Torch")))
	{
		USceneComponent* Flame = FindTagged(Torch, TEXT("LitOnly"));
		UPointLightComponent* Bulb = Torch->FindComponentByClass<UPointLightComponent>();
		if (TestNotNull(TEXT("BP_Torch has a flame"), Flame) && TestNotNull(TEXT("BP_Torch has a light"), Bulb))
		{
			TestTrue(TEXT("BP_Torch starts lit"), Flame->IsVisible() && Bulb->IsVisible());
			Torch->OnInteract(Player);
			TestFalse(TEXT("BP_Torch: putting it out hides the flame"), Flame->IsVisible());
			TestFalse(TEXT("BP_Torch: putting it out turns off the light"), Bulb->IsVisible());
		}
	}

	if (AInteractableTrap* Trap = SpawnKit<AInteractableTrap>(World, TEXT("BP_SpikeTrap")); Usable(Trap, TEXT("BP_SpikeTrap")))
	{
		USceneComponent* Spikes = FindTagged(Trap, TEXT("Moving"));
		if (TestNotNull(TEXT("BP_SpikeTrap has one moving part"), Spikes))
		{
			const double Start = Spikes->GetRelativeLocation().Z;
			const float Before = Health->CurrentHealth;
			Trap->TriggerTrap(Player);
			Animate(Trap, 0.5f);
			TestTrue(TEXT("BP_SpikeTrap: the spikes rise when it fires"), Spikes->GetRelativeLocation().Z - Start > 20.0);
			TestTrue(TEXT("BP_SpikeTrap hurts"), Health->CurrentHealth < Before);
		}
	}

	if (AInteractableTrap* Fire = SpawnKit<AInteractableTrap>(World, TEXT("BP_FireTrap")); Usable(Fire, TEXT("BP_FireTrap")))
	{
		USceneComponent* Flame = Cast<USceneComponent>(Fire->FindComponentByTag(USceneComponent::StaticClass(), TEXT("LitOnly")));
		if (TestNotNull(TEXT("BP_FireTrap has flames"), Flame))
		{
			const float Before = Health->CurrentHealth;
			Fire->TriggerTrap(Player);
			Animate(Fire, 1.2f);
			TestTrue(TEXT("BP_FireTrap hurts more than once: they burn for a while"), Health->CurrentHealth <= Before - 2.0f * Fire->Damage);
			TestTrue(TEXT("BP_FireTrap burns while armed"), Flame->IsVisible());
			Fire->OnInteract(Player);
			TestFalse(TEXT("BP_FireTrap: disarming puts the flames out"), Flame->IsVisible());
		}
	}

	if (AInteractablePickup* Key = SpawnKit<AInteractablePickup>(World, TEXT("BP_Key")); Usable(Key, TEXT("BP_Key")))
	{
		Key->OnInteract(Player);
		TestTrue(TEXT("BP_Key gives a key"), !Key->KeyTag.IsNone() && Keys->HasKey(Key->KeyTag));
		TestTrue(TEXT("BP_Key disappears"), Key->IsHidden());
	}

	if (AInteractableInventoryItem* Gem = SpawnKit<AInteractableInventoryItem>(World, TEXT("BP_Gem")); Usable(Gem, TEXT("BP_Gem")))
	{
		Gem->OnInteract(Player);
		TestEqual(TEXT("BP_Gem adds one Gem"), Items->GetItemCount(TEXT("Gem")), 1);
		TestTrue(TEXT("BP_Gem disappears"), Gem->IsHidden());
	}

	if (AInteractableReadable* Note = SpawnKit<AInteractableReadable>(World, TEXT("BP_Note")); Usable(Note, TEXT("BP_Note")))
	{
		TestFalse(TEXT("BP_Note comes with text"), Note->Title.IsEmpty() || Note->BodyText.IsEmpty());
		Note->OnInteract(Player);
		TestTrue(TEXT("BP_Note opens"), Note->bIsBeingRead);
	}

	if (AInteractableDialogue* Npc = SpawnKit<AInteractableDialogue>(World, TEXT("BP_TalkingNPC")); Usable(Npc, TEXT("BP_TalkingNPC")))
	{
		const USkeletalMeshComponent* Body = Npc->FindComponentByClass<USkeletalMeshComponent>();
		TestTrue(TEXT("BP_TalkingNPC has a body and an idle animation"), Body && Body->GetSkeletalMeshAsset() && Body->AnimationData.AnimToPlay);
		TestFalse(TEXT("BP_TalkingNPC comes with text"), Npc->DialogueComp->SpeakerName.IsEmpty() || Npc->DialogueComp->BodyText.IsEmpty());
		TestEqual(TEXT("BP_TalkingNPC comes with two choices"), Npc->DialogueComp->Choices.Num(), 2);
		Npc->OnInteract(Player);
		TestTrue(TEXT("BP_TalkingNPC talks"), Npc->DialogueComp->bIsDialogueActive);
	}
	return true;
}

GAME356_TEST(FGAME356TraceHitsKitBlueprintsTest, "GAME356.Content.InteractionTraceHitsReadyMadeInteractables")
{
	using namespace GAME356KitBlueprintTests;

	// The same line trace the interaction widget does, from in front and slightly above.
	// The trap must be offered at its post, not from the plate.
	struct FAim { const TCHAR* Name; FVector From; FVector To; bool bShouldHit; };
	const FAim Aims[] = {
		{ TEXT("BP_Lever"),     FVector(200, 0, 150), FVector(0, 0, 60),     true },
		{ TEXT("BP_Button"),    FVector(200, 0, 50),  FVector(8, 0, 0),      true },
		{ TEXT("BP_Torch"),     FVector(200, 0, 150), FVector(0, 0, 100),    true },
		{ TEXT("BP_SpikeTrap"), FVector(200, 120, 150), FVector(0, 120, 60), true },
		{ TEXT("BP_SpikeTrap"), FVector(200, 0, 150), FVector(0, 0, 2),      false },
		{ TEXT("BP_FireTrap"),  FVector(200, 120, 150), FVector(0, 120, 60), true },
		{ TEXT("BP_FireTrap"),  FVector(200, 0, 150), FVector(0, 0, 2),      false },
		{ TEXT("BP_Key"),       FVector(200, 0, 150), FVector(0, 0, 38),     true },
		{ TEXT("BP_Gem"),       FVector(200, 0, 150), FVector(0, 0, 38),     true },
		{ TEXT("BP_Note"),      FVector(200, 0, 150), FVector(0, 0, 98),     true },
		{ TEXT("BP_TalkingNPC"), FVector(200, 0, 150), FVector(0, 0, 120),  true },
	};
	for (const FAim& Aim : Aims)
	{
		GAME356Tests::FTestWorld TestWorld;
		AInteractableBase* Actor = SpawnKit<AInteractableBase>(TestWorld.World, Aim.Name);
		if (!TestNotNull(*FString::Printf(TEXT("%s exists"), Aim.Name), Actor))
		{
			continue;
		}
		const FVector End = Aim.From + (Aim.To - Aim.From) * 1.2;
		FHitResult Hit;
		const bool bHit = TestWorld.World->LineTraceSingleByChannel(Hit, Aim.From, End, ECC_Visibility) && Hit.GetActor() == Actor;
		TestEqual(*FString::Printf(TEXT("%s: looking at %s"), Aim.Name, *Aim.To.ToString()), bHit, Aim.bShouldHit);
	}
	return true;
}

GAME356_TEST(FGAME356PanelItemsTest, "GAME356.Content.PanelItemsAreUsable")
{
	using namespace GAME356KitBlueprintTests;
	GAME356Tests::FTestWorld TestWorld;

	// Everything in the kit's Place Actors categories that a player interacts with must be visible and
	// targetable. Volumes and gates work without being touched, so they're exempt.
	int32 Checked = 0;
	for (const FName Category : { FName("GAME356_Interactables"), FName("GAME356_Combat"), FName("GAME356_DialogueInventory") })
	{
		TArray<TSharedPtr<FPlaceableItem>> PanelItems;
		IPlacementModeModule::Get().GetItemsForCategory(Category, PanelItems);
		TestTrue(*FString::Printf(TEXT("%s has items"), *Category.ToString()), PanelItems.Num() > 0);

		for (const TSharedPtr<FPlaceableItem>& Item : PanelItems)
		{
			UObject* Asset = Item->AssetData.GetAsset();
			UClass* Class = Cast<UClass>(Asset);
			if (const UBlueprint* Blueprint = Cast<UBlueprint>(Asset))
			{
				Class = Blueprint->GeneratedClass;
			}
			if (!TestNotNull(*FString::Printf(TEXT("%s loads"), *Item->AssetData.AssetName.ToString()), Class))
			{
				continue;
			}

			const bool bCharacter = Class->IsChildOf<APawn>();
			const bool bInteractable = Class->IsChildOf<AInteractableBase>()
				&& !Class->IsChildOf<AInteractableTriggerVolume>() && !Class->IsChildOf<AInteractableSequenceGate>()
				&& !Class->IsChildOf<AEncounterTrigger>();
			if (!bCharacter && !bInteractable)
			{
				continue;
			}

			// Look at an actor before play starts, as it is when placed
			AActor* Actor = TestWorld.World->SpawnActorDeferred<AActor>(Class, FTransform::Identity, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			TInlineComponentArray<USkeletalMeshComponent*> Skeletal(Actor);
			const bool bHasBody = Skeletal.ContainsByPredicate([](const USkeletalMeshComponent* M) { return M->GetSkeletalMeshAsset() != nullptr; });
			if (bCharacter)
			{
				TestTrue(*FString::Printf(TEXT("%s has a body"), *Class->GetName()), bHasBody);
			}
			else
			{
				Actor->FinishSpawning(FTransform::Identity);
				TestTrue(*FString::Printf(TEXT("%s: the player can see it"), *Class->GetName()), HasVisibleMesh(Actor));
				TestTrue(*FString::Printf(TEXT("%s: the player can target it"), *Class->GetName()), BlocksInteractionTrace(Actor));
			}
			Actor->Destroy();
			++Checked;
		}
	}
	TestTrue(TEXT("Checked the ready-made items"), Checked >= 8);
	return true;
}

GAME356_TEST(FGAME356ZonesDontBlockAimTest, "GAME356.Interaction.ZonesDontBlockAim")
{
	using namespace GAME356KitBlueprintTests;

	// Something usable inside a trigger volume, an encounter, a trap or a pickup radius can still be aimed at,
	// from outside the zone and from inside it.
	const TPair<const TCHAR*, TFunction<void(UWorld*)>> Zones[] = {
		{ TEXT("trigger volume"), [](UWorld* World)
			{
				auto* Zone = World->SpawnActorDeferred<AInteractableTriggerVolume>(AInteractableTriggerVolume::StaticClass(), FTransform::Identity);
				Zone->BoxExtent = FVector(300.0);
				Zone->FinishSpawning(FTransform::Identity);
			} },
		{ TEXT("encounter"), [](UWorld* World)
			{
				auto* Zone = World->SpawnActorDeferred<AEncounterTrigger>(AEncounterTrigger::StaticClass(), FTransform::Identity);
				Zone->TriggerExtent = FVector(300.0);
				Zone->FinishSpawning(FTransform::Identity);
			} },
		{ TEXT("trap"), [](UWorld* World)
			{
				auto* Zone = World->SpawnActorDeferred<AInteractableTrap>(AInteractableTrap::StaticClass(), FTransform::Identity);
				Zone->TrapExtent = FVector(300.0);
				Zone->FinishSpawning(FTransform::Identity);
			} },
		{ TEXT("auto-collected key"), [](UWorld* World)
			{
				auto* Zone = World->SpawnActorDeferred<AInteractablePickup>(AInteractablePickup::StaticClass(), FTransform::Identity);
				Zone->bAutoPickupOnOverlap = true;
				Zone->PickupRadius = 300.0f;
				Zone->FinishSpawning(FTransform::Identity);
			} },
		{ TEXT("auto-collected item"), [](UWorld* World)
			{
				auto* Zone = World->SpawnActorDeferred<AInteractableInventoryItem>(AInteractableInventoryItem::StaticClass(), FTransform::Identity);
				Zone->bAutoPickupOnOverlap = true;
				Zone->PickupRadius = 300.0f;
				Zone->FinishSpawning(FTransform::Identity);
			} },
	};
	for (const auto& Zone : Zones)
	{
		GAME356Tests::FTestWorld TestWorld;
		Zone.Value(TestWorld.World);
		AInteractableLever* Lever = SpawnKit<AInteractableLever>(TestWorld.World, TEXT("BP_Lever"));
		if (!TestNotNull(TEXT("BP_Lever exists"), Lever))
		{
			return false;
		}
		for (const double Distance : { 450.0, 150.0 })
		{
			FHitResult Hit;
			TestWorld.World->LineTraceSingleByChannel(Hit, FVector(Distance, 0.0, 60.0), FVector(0.0, 0.0, 60.0), ECC_Visibility);
			TestTrue(*FString::Printf(TEXT("Lever in a %s can be aimed at from %.0f units"), Zone.Key, Distance), Hit.GetActor() == Lever);
		}
	}
	return true;
}

#undef GAME356_TEST

#endif // WITH_DEV_AUTOMATION_TESTS
