// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Notes and dialogue show their text by themselves, and always give control back (audit A2).

#include "CoreMinimal.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DialogueComponent.h"
#include "Components/HealthComponent.h"
#include "Components/KeyInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Interactables/InteractableDialogue.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableReadable.h"
#include "Kismet/GameplayStatics.h"
#include "PlayerCharacterBase.h"
#include "Tests/AutomationEditorCommon.h"
#include "UI/InteractionWidget.h"
#include "UI/TextPanelSubsystem.h"
#include "UI/TextPanelWidget.h"
#include "GAME356TestUtils.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356TextPanelTests
{
	APlayerCharacterBase* SpawnPlayer(UWorld* World, const FVector& Location = FVector(200.0, 0.0, 0.0))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		APlayerCharacterBase* Player = World->SpawnActor<APlayerCharacterBase>(APlayerCharacterBase::StaticClass(), Location, FRotator::ZeroRotator, Params);
		Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		return Player;
	}

	AInteractableDialogue* SpawnDialogue(UWorld* World, const TArray<FName>& RequiredFlags)
	{
		AInteractableDialogue* Speaker = World->SpawnActor<AInteractableDialogue>();
		for (const FName Flag : RequiredFlags)
		{
			FDialogueChoice Choice;
			Choice.ChoiceText = FText::FromString(TEXT("Choice"));
			Choice.RequiredFlag = Flag;
			Speaker->DialogueComp->Choices.Add(Choice);
		}
		return Speaker;
	}

	EMovementMode Mode(const ACharacter* Character)
	{
		return Character->GetCharacterMovement()->MovementMode;
	}

	/** Press or release a key on a panel, as Slate would */
	void Key(UTextPanelWidget* Panel, const FKey& Key, bool bDown, bool bRepeat = false)
	{
		const FKeyEvent Event(Key, FModifierKeysState(), 0, bRepeat, 0, 0);
		const TSharedRef<SWidget> Widget = Panel->TakeWidget();
		bDown ? Widget->OnKeyDown(FGeometry(), Event) : Widget->OnKeyUp(FGeometry(), Event);
	}
}

#define GAME356_TEST(ClassName, TestName) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(ClassName, TestName, EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter) \
	bool ClassName::RunTest(const FString& Parameters)

GAME356_TEST(FGAME356TextPanelKeysTest, "GAME356.TextPanel.ShowsContentAndTakesKeys")
{
	using namespace GAME356TextPanelTests;
	GAME356Tests::FTestWorld TestWorld;

	TArray<int32> Picked;
	int32 Left = 0;
	auto MakePanel = [&](std::initializer_list<const TCHAR*> Choices, bool bTakesInput)
	{
		Picked.Reset();
		Left = 0;
		FTextPanelContent Content;
		Content.Title = FText::FromString(TEXT("The Title"));
		Content.Body = FText::FromString(TEXT("The body."));
		Content.bTakesInput = bTakesInput;
		for (const TCHAR* Choice : Choices) { Content.Choices.Add(FText::FromString(Choice)); }
		UTextPanelWidget* Panel = CreateWidget<UTextPanelWidget>(TestWorld.World);
		Panel->Build(Content);
		Panel->OnPicked = [&Picked](int32 Index) { Picked.Add(Index); };
		Panel->OnLeave = [&Left]() { ++Left; };
		return Panel;
	};

	UTextPanelWidget* Panel = MakePanel({ TEXT("First"), TEXT("Second") }, true);
	const FString Text = Panel->GetAllText();
	for (const TCHAR* Expected : { TEXT("The Title"), TEXT("The body."), TEXT("1.  First"), TEXT("2.  Second") })
	{
		TestTrue(*FString::Printf(TEXT("Shows '%s'"), Expected), Text.Contains(Expected));
	}

	// The E that opened the panel is still held: its repeats and its release must not close it
	Key(Panel, EKeys::E, true, true);
	Key(Panel, EKeys::E, false);
	TestEqual(TEXT("The press that opened it doesn't close it"), Left, 0);

	Key(Panel, EKeys::E, true);
	TestEqual(TEXT("Not closed while E is still down"), Left, 0);
	Key(Panel, EKeys::E, false);
	TestEqual(TEXT("E leaves"), Left, 1);

	Key(Panel, EKeys::Two, true);
	Key(Panel, EKeys::Two, false);
	Key(Panel, EKeys::NumPadOne, true);
	Key(Panel, EKeys::NumPadOne, false);
	Key(Panel, EKeys::Three, true);
	Key(Panel, EKeys::Three, false);
	Panel->GetButtons()[1]->OnClicked.Broadcast();
	TestTrue(TEXT("Numbers and clicks pick; a number with no choice does nothing"), Picked == TArray<int32>({ 1, 0, 1 }));

	Panel = MakePanel({}, true);
	TestEqual(TEXT("No choices: one button"), Panel->GetButtons().Num(), 1);
	TestTrue(TEXT("It says Continue"), Panel->GetAllText().Contains(TEXT("Continue")));
	Key(Panel, EKeys::E, true);
	Key(Panel, EKeys::E, false);
	Panel->GetButtons()[0]->OnClicked.Broadcast();
	TestTrue(TEXT("No choices: E and the button both continue"), Left == 0 && Picked == TArray<int32>({ INDEX_NONE, INDEX_NONE }));

	Panel = MakePanel({}, false);
	TestEqual(TEXT("A note has no buttons"), Panel->GetButtons().Num(), 0);
	TestTrue(TEXT("A note doesn't block the mouse"), Panel->GetVisibility() == ESlateVisibility::HitTestInvisible);
	return true;
}

GAME356_TEST(FGAME356DialogueFinishTest, "GAME356.Dialogue.FinishesAndRespectsSettings")
{
	using namespace GAME356TextPanelTests;
	GAME356Tests::FTestWorld TestWorld;
	APlayerCharacterBase* Player = SpawnPlayer(TestWorld.World);

	AInteractableDialogue* Disabled = SpawnDialogue(TestWorld.World, {});
	Disabled->bIsEnabled = false;
	TestFalse(TEXT("Is Enabled off: can't be used"), Disabled->CanInteract(Player));

	UTextPanelSubsystem* Panels = UTextPanelSubsystem::Get(TestWorld.World);

	AInteractableDialogue* Once = SpawnDialogue(TestWorld.World, {});
	Once->DialogueComp->bIsRepeatable = false;
	Once->OnInteract(Player);
	TestTrue(TEXT("Opens"), Once->DialogueComp->bIsDialogueActive);
	Panels->CloseTextPanel();
	TestTrue(TEXT("Interrupted: can be opened again"), Once->CanInteract(Player));
	Once->OnInteract(Player);
	Once->DialogueComp->ContinueDialogue();
	TestFalse(TEXT("Continue closes it"), Once->DialogueComp->bIsDialogueActive);
	TestFalse(TEXT("No choices, not repeatable: used up after Continue"), Once->CanInteract(Player));

	AInteractableDialogue* NeedsLetter = SpawnDialogue(TestWorld.World, { TEXT("HasLetter") });
	NeedsLetter->DialogueComp->bIsRepeatable = false;
	NeedsLetter->OnInteract(Player);
	NeedsLetter->DialogueComp->ContinueDialogue();
	TestTrue(TEXT("Every choice hidden: the player can come back"), NeedsLetter->CanInteract(Player));
	Player->GetKeyInventory()->AddKey(TEXT("HasLetter"));
	NeedsLetter->OnInteract(Player);
	NeedsLetter->DialogueComp->SelectChoice(0);
	TestFalse(TEXT("After a choice it's used up"), NeedsLetter->CanInteract(Player));
	return true;
}

GAME356_TEST(FGAME356DialogueControlTest, "GAME356.Dialogue.AlwaysGivesControlBack")
{
	using namespace GAME356TextPanelTests;

	// Everything that can end a conversation. Afterwards nothing is open and the player can walk.
	struct FCase { const TCHAR* Name; TFunction<void(APlayerCharacterBase*, AInteractableDialogue*, UTextPanelSubsystem*)> End; };
	const FCase Cases[] = {
		{ TEXT("choice"), [](APlayerCharacterBase*, AInteractableDialogue* Speaker, UTextPanelSubsystem*) { Speaker->DialogueComp->SelectChoice(0); } },
		{ TEXT("leave"), [](APlayerCharacterBase*, AInteractableDialogue*, UTextPanelSubsystem* Panels) { Panels->CloseTextPanel(); } },
		{ TEXT("hit"), [](APlayerCharacterBase* Player, AInteractableDialogue*, UTextPanelSubsystem*) { UGameplayStatics::ApplyDamage(Player, 10.0f, nullptr, nullptr, nullptr); } },
		{ TEXT("damage straight to Health"), [](APlayerCharacterBase* Player, AInteractableDialogue*, UTextPanelSubsystem* Panels)
			{ Player->GetHealthComponent()->ApplyDamage(10.0f, nullptr); Panels->Tick(0.1f); } },
		{ TEXT("speaker destroyed"), [](APlayerCharacterBase*, AInteractableDialogue* Speaker, UTextPanelSubsystem*) { Speaker->Destroy(); } },
	};
	for (const FCase& Case : Cases)
	{
		GAME356Tests::FTestWorld TestWorld;
		TestWorld.AddGameMode();
		UTextPanelSubsystem* Panels = UTextPanelSubsystem::Get(TestWorld.World);
		APlayerCharacterBase* Player = SpawnPlayer(TestWorld.World);
		AInteractableDialogue* Speaker = SpawnDialogue(TestWorld.World, { NAME_None });

		Speaker->OnInteract(Player);
		Panels->Tick(0.1f);
		TestTrue(*FString::Printf(TEXT("%s: open first"), Case.Name), Panels->IsTextPanelOpen() && Mode(Player) == MOVE_None);
		Case.End(Player, Speaker, Panels);
		TestFalse(*FString::Printf(TEXT("%s: closed"), Case.Name), Panels->IsTextPanelOpen());
		TestTrue(*FString::Printf(TEXT("%s: the player can walk"), Case.Name), Mode(Player) == MOVE_Walking);
	}

	GAME356Tests::FTestWorld TestWorld;
	UTextPanelSubsystem* Panels = UTextPanelSubsystem::Get(TestWorld.World);

	// In the air: land first, then stand still
	APlayerCharacterBase* Player = SpawnPlayer(TestWorld.World);
	AInteractableDialogue* Speaker = SpawnDialogue(TestWorld.World, {});
	Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Speaker->OnInteract(Player);
	TestTrue(TEXT("Opened mid-jump: keeps falling"), Mode(Player) == MOVE_Falling);
	Panels->CloseTextPanel();
	TestTrue(TEXT("Closed mid-jump: still falling"), Mode(Player) == MOVE_Falling);
	Speaker->OnInteract(Player);
	Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Panels->Tick(0.1f);
	TestTrue(TEXT("Landed: held still"), Mode(Player) == MOVE_None);

	// Opening another conversation closes the first and keeps the player held
	AInteractableDialogue* Other = SpawnDialogue(TestWorld.World, {});
	Other->OnInteract(Player);
	TestTrue(TEXT("One at a time"), !Speaker->DialogueComp->bIsDialogueActive && Other->DialogueComp->bIsDialogueActive);
	TestTrue(TEXT("Still held still"), Mode(Player) == MOVE_None);

	Player->Destroy();
	Panels->Tick(0.1f);
	TestFalse(TEXT("Player gone: closed"), Panels->IsTextPanelOpen() || Other->DialogueComp->bIsDialogueActive);

	// A level torn down with a conversation open must not crash
	{
		GAME356Tests::FTestWorld Closing;
		SpawnDialogue(Closing.World, {})->OnInteract(SpawnPlayer(Closing.World));
		TestTrue(TEXT("Open while the level closes"), UTextPanelSubsystem::Get(Closing.World)->IsTextPanelOpen());
	}
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	return true;
}

GAME356_TEST(FGAME356ReadableTest, "GAME356.Readable.OpensAndCloses")
{
	using namespace GAME356TextPanelTests;
	GAME356Tests::FTestWorld TestWorld;
	UTextPanelSubsystem* Panels = UTextPanelSubsystem::Get(TestWorld.World);
	APlayerCharacterBase* Player = SpawnPlayer(TestWorld.World);

	auto SpawnNote = [&](TFunctionRef<void(AInteractableReadable*)> Setup)
	{
		AInteractableReadable* Note = TestWorld.World->SpawnActorDeferred<AInteractableReadable>(AInteractableReadable::StaticClass(), FTransform::Identity);
		Setup(Note);
		Note->FinishSpawning(FTransform::Identity);
		return Note;
	};

	AInteractableReadable* Note = SpawnNote([](AInteractableReadable* N) { N->InteractionPrompt = FText::FromString(TEXT("Read the diary")); });
	Note->OnInteract(Player);
	TestTrue(TEXT("Open, and the player can still walk"), Panels->IsTextPanelOpen() && Mode(Player) == MOVE_Walking);
	TestEqual(TEXT("Prompt while open"), Note->InteractionPrompt.ToString(), FString(TEXT("Close")));

	Player->SetActorLocation(FVector(300.0, 0.0, 0.0));
	Panels->Tick(0.1f);
	TestTrue(TEXT("A few steps back: still open"), Note->bIsBeingRead);
	Player->SetActorLocation(FVector(400.0, 0.0, 0.0));
	Panels->Tick(0.1f);
	TestFalse(TEXT("Walked away: closed"), Note->bIsBeingRead || Panels->IsTextPanelOpen());
	TestEqual(TEXT("A custom Interaction Prompt comes back"), Note->InteractionPrompt.ToString(), FString(TEXT("Read the diary")));

	AInteractableReadable* Custom = SpawnNote([](AInteractableReadable* N) { N->ReadPrompt = FText::FromString(TEXT("Study")); });
	TestEqual(TEXT("A custom Read Prompt shows from the start"), Custom->InteractionPrompt.ToString(), FString(TEXT("Study")));

	// The interact key closes an open note wherever the player is looking
	Custom->OnInteract(Player);
	UInteractionWidget* Reticle = CreateWidget<UInteractionWidget>(TestWorld.World, UInteractionWidget::StaticClass());
	TestTrue(TEXT("Interact closes the open note"), Reticle->TryInteract() && !Custom->bIsBeingRead);

	AInteractableReadable* Once = SpawnNote([](AInteractableReadable* N) { N->bIsReusable = false; });
	Once->OnInteract(Player);
	Once->CloseReadable();
	TestFalse(TEXT("Is Reusable off: one read"), Once->CanInteract(Player));

	Note->OnInteract(Player);
	Note->Destroy();
	TestFalse(TEXT("Destroyed while open: closed"), Panels->IsTextPanelOpen());
	return true;
}

// ---- The real thing: Play In Editor, the kit's player, real key events ----

namespace GAME356TextPanelTests
{
	/** Runs steps in order. A step returns true when it's done; it fails if that takes too long. */
	struct FPlayScript : TSharedFromThis<FPlayScript>
	{
		FAutomationTestBase* Test = nullptr;
		struct FStep { FString Name; TFunction<bool()> Run; };
		TArray<FStep> Steps;
		int32 Current = 0;
		double StepStart = 0.0;

		AInteractableDialogue* Npc = nullptr;
		AInteractableReadable* Note = nullptr;
		APlayerController* Controller = nullptr;

		static UWorld* World() { return GEditor->PlayWorld; }
		static UTextPanelSubsystem* Panels() { return UTextPanelSubsystem::Get(World()); }

		static void Send(const FKey& Key, bool bDown, bool bRepeat = false)
		{
			const uint32* KeyCode = nullptr;
			const uint32* CharCode = nullptr;
			FInputKeyManager::Get().GetCodesFromKey(Key, KeyCode, CharCode);
			const FKeyEvent Event(Key, FModifierKeysState(), 0, bRepeat, CharCode ? *CharCode : 0, KeyCode ? *KeyCode : 0);
			bDown ? FSlateApplication::Get().ProcessKeyDownEvent(Event) : FSlateApplication::Get().ProcessKeyUpEvent(Event);
		}

		/** Turn the camera until the interaction trace points at an actor */
		bool Aim(const AActor* Target, double Height) const
		{
			const FVector From = Controller->PlayerCameraManager->GetCameraLocation();
			Controller->SetControlRotation((Target->GetActorLocation() + FVector(0.0, 0.0, Height) - From).Rotation());
			TArray<UUserWidget*> Found;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World(), Found, UInteractionWidget::StaticClass(), false);
			return Found.Num() > 0 && CastChecked<UInteractionWidget>(Found[0])->CurrentTarget == Target;
		}

		void Add(const TCHAR* Name, TFunction<bool()> Run) { Steps.Add({ Name, MoveTemp(Run) }); }

		void AddWait(double Seconds)
		{
			Add(TEXT("wait"), [this, Seconds]() { return FPlatformTime::Seconds() - StepStart > Seconds; });
		}

		bool Update()
		{
			if (StepStart == 0.0)
			{
				StepStart = FPlatformTime::Seconds();
			}
			if (!Steps.IsValidIndex(Current))
			{
				return true;
			}
			if (Steps[Current].Run())
			{
				++Current;
				StepStart = FPlatformTime::Seconds();
				return false;
			}
			if (FPlatformTime::Seconds() - StepStart > 10.0)
			{
				Test->AddError(FString::Printf(TEXT("Never happened: %s"), *Steps[Current].Name));
				return true;
			}
			return false;
		}
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FGAME356PlayScriptCommand, TSharedPtr<GAME356TextPanelTests::FPlayScript>, Script);
bool FGAME356PlayScriptCommand::Update()
{
	return Script->Update();
}

GAME356_TEST(FGAME356TextPanelPlayTest, "GAME356.TextPanel.WorksInPlayWithRealKeys")
{
	using namespace GAME356TextPanelTests;
	if (!FApp::IsUnattended() || !FApp::CanEverRender())
	{
		// It replaces the open level, and the reticle only looks around while the screen is drawn
		AddWarning(TEXT("Skipped: run it from the command line with -unattended -RenderOffscreen, not -nullrhi."));
		return true;
	}

	UWorld* Level = FAutomationEditorCommonUtils::CreateNewMap();
	UClass* NpcClass = LoadClass<AInteractableDialogue>(nullptr, TEXT("/Game/_Kit/Blueprints/Interactables/BP_TalkingNPC.BP_TalkingNPC_C"));
	UClass* NoteClass = LoadClass<AInteractableReadable>(nullptr, TEXT("/Game/_Kit/Blueprints/Interactables/BP_Note.BP_Note_C"));
	if (!TestNotNull(TEXT("BP_TalkingNPC exists"), NpcClass) || !TestNotNull(TEXT("BP_Note exists"), NoteClass))
	{
		return false;
	}
	AStaticMeshActor* Floor = Level->SpawnActor<AStaticMeshActor>(FVector(0.0, 0.0, -50.0), FRotator::ZeroRotator);
	Floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Floor->SetActorScale3D(FVector(40.0, 40.0, 1.0));
	Level->SpawnActor<APlayerStart>(FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
	Level->SpawnActor<AActor>(NpcClass, FVector(180.0, 0.0, 0.0), FRotator(0.0, 180.0, 0.0));
	Level->SpawnActor<AActor>(NoteClass, FVector(0.0, 220.0, 0.0), FRotator(0.0, -90.0, 0.0));

	TSharedPtr<FPlayScript> S = MakeShared<FPlayScript>();
	FPlayScript* P = S.Get();
	P->Test = this;
	auto Pawn = [P]() { return Cast<ACharacter>(P->Controller->GetPawn()); };

	P->Add(TEXT("the kit's player spawns"), [P, Pawn]()
	{
		UWorld* World = P->World();
		P->Controller = World ? World->GetFirstPlayerController() : nullptr;
		if (!P->Controller || !Pawn() || Mode(Pawn()) != MOVE_Walking)
		{
			return false;
		}
		P->Npc = Cast<AInteractableDialogue>(UGameplayStatics::GetActorOfClass(World, AInteractableDialogue::StaticClass()));
		P->Note = Cast<AInteractableReadable>(UGameplayStatics::GetActorOfClass(World, AInteractableReadable::StaticClass()));
		P->Controller->SetInputMode(FInputModeGameOnly());
		return P->Npc && P->Note;
	});
	P->Add(TEXT("the player can aim at the NPC"), [P]() { return P->Aim(P->Npc, 100.0); });
	P->Add(TEXT("press E"), [P]() { P->Send(EKeys::E, true); return true; });
	P->Add(TEXT("E opens the NPC's panel"), [P]() { return P->Panels()->GetPanel() && P->Panels()->GetPanel()->IsInViewport(); });
	P->Add(TEXT("the panel has the keyboard and the mouse shows"), [P]()
	{
		return P->Controller->bShowMouseCursor && P->Panels()->GetPanel()->HasUserFocus(P->Controller);
	});
	P->Add(TEXT("keep holding E"), [P]() { for (int32 i = 0; i < 5; ++i) { P->Send(EKeys::E, true, true); } P->Send(EKeys::E, false); return true; });
	P->AddWait(0.3);
	P->Add(TEXT("it's still open, and the player is held still"), [P, Pawn]() { return P->Npc->DialogueComp->bIsDialogueActive && Mode(Pawn()) == MOVE_None; });
	P->Add(TEXT("press 1"), [P]() { P->Send(EKeys::One, true); P->Send(EKeys::One, false); return true; });
	P->Add(TEXT("1 picks the first choice and closes the panel"), [P, Pawn]()
	{
		const UKeyInventoryComponent* Keys = Pawn()->FindComponentByClass<UKeyInventoryComponent>();
		return !P->Panels()->IsTextPanelOpen() && !P->Panels()->GetPanel() && Keys && Keys->HasKey(TEXT("MetVillager"))
			&& !P->Controller->bShowMouseCursor && Mode(Pawn()) == MOVE_Walking;
	});
	P->Add(TEXT("aim at the NPC again"), [P]() { return P->Aim(P->Npc, 100.0); });
	P->Add(TEXT("press E again"), [P]() { P->Send(EKeys::E, true); return true; });
	P->Add(TEXT("it opens again, so the game has the keyboard back"), [P]() { return P->Npc->DialogueComp->bIsDialogueActive; });
	P->Add(TEXT("release, then press and hold E to leave"), [P]() { P->Send(EKeys::E, false); P->Send(EKeys::E, true); P->Send(EKeys::E, true, true); P->Send(EKeys::E, false); return true; });
	P->AddWait(0.5);
	P->Add(TEXT("E left the conversation and it did not reopen"), [P]() { return !P->Panels()->IsTextPanelOpen(); });
	P->Add(TEXT("talk once more"), [P]() { if (!P->Aim(P->Npc, 100.0)) { return false; } P->Send(EKeys::E, true); return true; });
	P->Add(TEXT("open for the hit"), [P]() { return P->Npc->DialogueComp->bIsDialogueActive; });
	P->Add(TEXT("get hit"), [P, Pawn]() { P->Send(EKeys::E, false); UGameplayStatics::ApplyDamage(Pawn(), 1.0f, nullptr, nullptr, nullptr); return true; });
	P->Add(TEXT("a hit closes the conversation"), [P]() { return !P->Panels()->IsTextPanelOpen() && !P->Controller->bShowMouseCursor; });
	P->Add(TEXT("talk for the click"), [P]() { P->Npc->DialogueComp->bHasBeenCompleted = false; if (!P->Aim(P->Npc, 100.0)) { return false; } P->Send(EKeys::E, true); P->Send(EKeys::E, false); return true; });
	P->AddWait(0.5);
	P->Add(TEXT("click the second choice"), [P]()
	{
		if (!P->Panels()->GetPanel()) { return false; }
		const FGeometry& Button = P->Panels()->GetPanel()->GetButtons()[1]->GetCachedGeometry();
		const FVector2D At = Button.LocalToAbsolute(Button.GetLocalSize() * 0.5);
		FSlateApplication& Slate = FSlateApplication::Get();
		Slate.SetCursorPos(At);
		const TSet<FKey> Down = { EKeys::LeftMouseButton };
		Slate.ProcessMouseMoveEvent(FPointerEvent(0, At, At, TSet<FKey>(), EKeys::Invalid, 0, FModifierKeysState()));
		Slate.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, At, At, Down, EKeys::LeftMouseButton, 0, FModifierKeysState()));
		Slate.ProcessMouseButtonUpEvent(FPointerEvent(0, At, At, TSet<FKey>(), EKeys::LeftMouseButton, 0, FModifierKeysState()));
		return true;
	});
	P->Add(TEXT("the click picks a choice and closes the panel"), [P]() { return !P->Panels()->IsTextPanelOpen() && P->Npc->DialogueComp->bHasBeenCompleted; });
	P->Add(TEXT("the player can aim at the note"), [P]() { return P->Aim(P->Note, 98.0); });
	P->Add(TEXT("press E at the note"), [P]() { P->Send(EKeys::E, true); return true; });
	P->Add(TEXT("the note shows, and the player keeps the controls"), [P, Pawn]()
	{
		return P->Note->bIsBeingRead && P->Panels()->GetPanel() && !P->Controller->bShowMouseCursor && Mode(Pawn()) == MOVE_Walking;
	});
	P->Add(TEXT("look away"), [P]() { P->Send(EKeys::E, false); return !P->Aim(P->Note, 2000.0); });
	P->AddWait(0.2);
	P->Add(TEXT("press E looking away"), [P]() { P->Send(EKeys::E, true); return true; });
	P->Add(TEXT("E closes the note"), [P]() { P->Send(EKeys::E, false); return !P->Note->bIsBeingRead && !P->Panels()->GetPanel(); });

	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FGAME356PlayScriptCommand(S));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#undef GAME356_TEST

#endif // WITH_DEV_AUTOMATION_TESTS
