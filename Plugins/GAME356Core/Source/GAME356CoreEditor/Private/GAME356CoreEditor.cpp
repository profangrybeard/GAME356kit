// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "GAME356CoreEditor.h"

#include "Editor.h"
#include "IPlacementModeModule.h"
#include "ActorFactories/ActorFactory.h"
#include "ActorFactories/ActorFactoryBlueprint.h"
#include "AssetRegistry/AssetData.h"

#include "Interactables/InteractableDoor.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableButton.h"
#include "Interactables/InteractableLight.h"
#include "Interactables/InteractableTrap.h"
#include "Interactables/InteractablePickup.h"
#include "Interactables/InteractableReadable.h"
#include "Interactables/InteractableTriggerVolume.h"
#include "Interactables/InteractableSequenceGate.h"
#include "Interactables/InteractableDialogue.h"
#include "Interactables/InteractableInventoryItem.h"

#include "AI/EncounterTrigger.h"
#include "AI/PatrolPath.h"
#include "AI/EnemyCharacterBase.h"

#define LOCTEXT_NAMESPACE "GAME356CoreEditor"

IMPLEMENT_MODULE(FGAME356CoreEditorModule, GAME356CoreEditor);

namespace
{
	const FName CategoryInteractables = TEXT("GAME356_Interactables");
	const FName CategoryCombat        = TEXT("GAME356_Combat");
	const FName CategoryDialogueInv   = TEXT("GAME356_DialogueInventory");

	void RegisterClassItem(FName Category, UClass* ActorClass, int32 SortOrder)
	{
		if (!ActorClass) return;
		UActorFactory* Factory = GEditor ? GEditor->FindActorFactoryForActorClass(ActorClass) : nullptr;
		IPlacementModeModule::Get().RegisterPlaceableItem(
			Category,
			MakeShared<FPlaceableItem>(Factory, FAssetData(ActorClass), SortOrder));
	}

	void RegisterBlueprintItem(FName Category, const TCHAR* ObjectPath, int32 SortOrder)
	{
		UObject* Asset = LoadObject<UObject>(nullptr, ObjectPath);
		if (!Asset)
		{
			UE_LOG(LogTemp, Warning, TEXT("GAME356CoreEditor: Blueprint not found at %s"), ObjectPath);
			return;
		}
		UActorFactory* BPFactory = GEditor ? GEditor->FindActorFactoryByClass(UActorFactoryBlueprint::StaticClass()) : nullptr;
		IPlacementModeModule::Get().RegisterPlaceableItem(
			Category,
			MakeShared<FPlaceableItem>(BPFactory, FAssetData(Asset), SortOrder));
	}
}

void FGAME356CoreEditorModule::StartupModule()
{
	if (!GIsEditor) return;
	RegisterPlacementCategories();
}

void FGAME356CoreEditorModule::ShutdownModule()
{
	UnregisterPlacementCategories();
}

void FGAME356CoreEditorModule::RegisterPlacementCategories()
{
	IPlacementModeModule& PMM = IPlacementModeModule::Get();

	PMM.RegisterPlacementCategory(FPlacementCategoryInfo(
		LOCTEXT("InteractablesCategory", "GAME356: Interactables"),
		CategoryInteractables,
		TEXT("PMGAME356Interact"),
		100));
	RegisteredCategoryHandles.Add(CategoryInteractables);

	PMM.RegisterPlacementCategory(FPlacementCategoryInfo(
		LOCTEXT("CombatCategory", "GAME356: Combat"),
		CategoryCombat,
		TEXT("PMGAME356Combat"),
		101));
	RegisteredCategoryHandles.Add(CategoryCombat);

	PMM.RegisterPlacementCategory(FPlacementCategoryInfo(
		LOCTEXT("DialogueInvCategory", "GAME356: Dialogue & Inventory"),
		CategoryDialogueInv,
		TEXT("PMGAME356DlgInv"),
		102));
	RegisteredCategoryHandles.Add(CategoryDialogueInv);

	// GAME356: Interactables -------------------------------------------------
	int32 S = 10;
	RegisterClassItem(CategoryInteractables, AInteractableDoor::StaticClass(),          S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableLever::StaticClass(),         S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableButton::StaticClass(),        S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableLight::StaticClass(),         S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableTrap::StaticClass(),          S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractablePickup::StaticClass(),        S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableReadable::StaticClass(),      S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableTriggerVolume::StaticClass(), S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableSequenceGate::StaticClass(),  S); S += 10;

	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Doors/DoorBase.DoorBase"),                 S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Doors/doorMetal.doorMetal"),               S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Doors/doorWooden_left.doorWooden_left"),   S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Doors/doorWooden_right.doorWooden_right"), S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Interactables/InteractableBase_Prop.InteractableBase_Prop"), S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/LevelPrototyping/Interactable/Door/BP_DoorFrame.BP_DoorFrame"),         S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/LevelPrototyping/Interactable/JumpPad/BP_JumpPad.BP_JumpPad"),          S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/LevelPrototyping/Interactable/Target/BP_WobbleTarget.BP_WobbleTarget"), S); S += 10;

	// GAME356: Combat --------------------------------------------------------
	S = 10;
	RegisterClassItem(CategoryCombat, APatrolPath::StaticClass(),         S); S += 10;
	RegisterClassItem(CategoryCombat, AEncounterTrigger::StaticClass(),   S); S += 10;
	RegisterClassItem(CategoryCombat, AEnemyCharacterBase::StaticClass(), S); S += 10;

	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/AI/BP_CombatEnemy.BP_CombatEnemy"),                 S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/AI/BOTS/BP_Enemy_Melee.BP_Enemy_Melee"),            S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/AI/BP_Combat_EnemySpawner.BP_Combat_EnemySpawner"), S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_ActivationVolume.BP_Combat_ActivationVolume"), S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_CheckpointVolume.BP_Combat_CheckpointVolume"), S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_DamageableBox.BP_Combat_DamageableBox"),       S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_Dummy.BP_Combat_Dummy"),                       S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_LavaFloor.BP_Combat_LavaFloor"),               S); S += 10;

	// GAME356: Dialogue & Inventory -----------------------------------------
	S = 10;
	RegisterClassItem(CategoryDialogueInv, AInteractableDialogue::StaticClass(),      S); S += 10;
	RegisterClassItem(CategoryDialogueInv, AInteractableInventoryItem::StaticClass(), S); S += 10;
}

void FGAME356CoreEditorModule::UnregisterPlacementCategories()
{
	if (!IPlacementModeModule::IsAvailable()) return;
	IPlacementModeModule& PMM = IPlacementModeModule::Get();
	for (const FName& Handle : RegisteredCategoryHandles)
	{
		PMM.UnregisterPlacementCategory(Handle);
	}
	RegisteredCategoryHandles.Reset();
}

#undef LOCTEXT_NAMESPACE
