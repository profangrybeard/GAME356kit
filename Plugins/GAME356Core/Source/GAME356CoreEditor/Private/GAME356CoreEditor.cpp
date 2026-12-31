// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "GAME356CoreEditor.h"

#include "Editor.h"
#include "IPlacementModeModule.h"
#include "ActorFactories/ActorFactory.h"
#include "ActorFactories/ActorFactoryBlueprint.h"
#include "AssetRegistry/AssetData.h"

#include "Interactables/InteractableTriggerVolume.h"
#include "Interactables/InteractableSequenceGate.h"

#include "Quest/QuestActor.h"
#include "AI/EncounterTrigger.h"
#include "AI/PatrolPath.h"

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
		LOCTEXT("DialogueInvCategory", "GAME356: Quest, Dialogue & Inventory"),
		CategoryDialogueInv,
		TEXT("PMGAME356DlgInv"),
		102));
	RegisteredCategoryHandles.Add(CategoryDialogueInv);

	// GAME356: Interactables -------------------------------------------------
	int32 S = 10;
	// Only things that work as soon as they're placed. The plain classes have no mesh, so the player
	// couldn't see or use them: list a Blueprint instead. (The GAME356.Content.PanelItemsAreUsable
	// test checks this.) Volumes and gates are meant to be invisible, so their classes are fine.
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Interactables/BP_Lever.BP_Lever"),         S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Interactables/BP_Button.BP_Button"),       S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Interactables/BP_Torch.BP_Torch"),         S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Interactables/BP_SpikeTrap.BP_SpikeTrap"), S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Interactables/BP_FireTrap.BP_FireTrap"),   S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Interactables/BP_Key.BP_Key"),             S); S += 10;
	RegisterBlueprintItem(CategoryInteractables, TEXT("/Game/_Kit/Blueprints/Interactables/BP_Note.BP_Note"),           S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableTriggerVolume::StaticClass(), S); S += 10;
	RegisterClassItem(CategoryInteractables, AInteractableSequenceGate::StaticClass(),  S); S += 10;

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

	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/AI/BP_CombatEnemy.BP_CombatEnemy"),                 S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/AI/BOTS/BP_Enemy_Melee.BP_Enemy_Melee"),            S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/AI/BP_Combat_EnemySpawner.BP_Combat_EnemySpawner"), S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_ActivationVolume.BP_Combat_ActivationVolume"), S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_CheckpointVolume.BP_Combat_CheckpointVolume"), S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_DamageableBox.BP_Combat_DamageableBox"),       S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_Dummy.BP_Combat_Dummy"),                       S); S += 10;
	RegisterBlueprintItem(CategoryCombat, TEXT("/Game/_Kit/Variant_Combat/Blueprints/Interactables/BP_Combat_LavaFloor.BP_Combat_LavaFloor"),               S); S += 10;

	// GAME356: Quest, Dialogue & Inventory ----------------------------------
	S = 10;
	RegisterClassItem(CategoryDialogueInv, AQuestActor::StaticClass(), S); S += 10;
	RegisterBlueprintItem(CategoryDialogueInv, TEXT("/Game/_Kit/Blueprints/Interactables/BP_TalkingNPC.BP_TalkingNPC"), S); S += 10;
	RegisterBlueprintItem(CategoryDialogueInv, TEXT("/Game/_Kit/Blueprints/Interactables/BP_Gem.BP_Gem"), S); S += 10;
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
