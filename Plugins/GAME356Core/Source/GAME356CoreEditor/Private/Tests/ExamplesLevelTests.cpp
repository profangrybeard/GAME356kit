// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Plays every room of Lvl_Examples as the kit's player and checks that it does what its sign says.
// If a room changes in Tools/EditorScripts/build_examples_level.py, change it here too.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AI/EncounterTrigger.h"
#include "AI/EnemyAIControllerBase.h"
#include "AI/EnemyCharacterBase.h"
#include "AI/PatrolPath.h"
#include "Components/DialogueComponent.h"
#include "Components/HealthComponent.h"
#include "Components/InventoryComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interactables/InteractableDialogue.h"
#include "Interactables/InteractableDoor.h"
#include "Interactables/InteractableInventoryItem.h"
#include "Interactables/InteractableLever.h"
#include "Interactables/InteractableLight.h"
#include "Interactables/InteractableReadable.h"
#include "Interactables/InteractableTrap.h"
#include "Interactables/InteractableTriggerVolume.h"
#include "Kismet/GameplayStatics.h"
#include "Quest/QuestActor.h"
#include "Quest/QuestTrackerWidget.h"
#include "Tests/AutomationEditorCommon.h"
#include "GAME356PlayScript.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356ExamplesTests
{
	struct FGalleryScript : GAME356Tests::FPlayScript
	{
		using FPlayScript::FPlayScript;

		float HealthBefore = 0.0f;
		double AimedSince = 0.0;

		UHealthComponent* Health() const { return Player()->FindComponentByClass<UHealthComponent>(); }

		void Start()
		{
			Describe = [this]()
			{
				if (!Player()) { return FString(TEXT("No player.")); }
				FString Out = FString::Printf(TEXT("Player at %s, health %.0f (was %.0f). On or open:"),
					*Player()->GetActorLocation().ToCompactString(), Health()->CurrentHealth, HealthBefore);
				for (TActorIterator<AInteractableBase> It(World()); It; ++It)
				{
					const AInteractableDoor* Door = Cast<AInteractableDoor>(*It);
					if (It->bIsActive || (Door && !Door->IsFullyClosed()))
					{
						Out += TEXT(" ") + It->GetActorLabel();
						if (Door) { Out += FString::Printf(TEXT("(state %d, %.2f, lock %d)"), (int32)Door->DoorState, Door->CurrentOpenProgress, (int32)Door->LockType); }
					}
				}
				return Out;
			};
			Add(TEXT("the kit's player spawns and stands on the floor"), [this]()
			{
				Controller = World() ? World()->GetFirstPlayerController() : nullptr;
				if (!Player() || Player()->GetCharacterMovement()->MovementMode != MOVE_Walking)
				{
					return false;
				}
				Controller->SetInputMode(FInputModeGameOnly());
				return true;
			}, 30.0);
		}

		void MoveTo(const FVector& Floor)
		{
			Player()->GetCharacterMovement()->StopMovementImmediately();
			Player()->SetActorLocation(FVector(Floor.X, Floor.Y, 95.0), false, nullptr, ETeleportType::TeleportPhysics);
		}

		/** Move next to an actor: Ahead of it along its forward axis, Side to its right */
		void Go(const FString& Label, double Ahead = 0.0, double Side = 0.0)
		{
			Add(TEXT("go to ") + Label, [this, Label, Ahead, Side]()
			{
				if (const AActor* Target = Find<AActor>(Label))
				{
					MoveTo(Target->GetActorLocation() + Target->GetActorForwardVector() * Ahead + Target->GetActorRightVector() * Side);
				}
				return true;
			});
		}

		/** Walk up to something, look at it and press E, as a player would. Spot is relative to the actor. */
		void Use(const FString& Label, const FVector& Spot, double Ahead = 150.0, double Side = 0.0)
		{
			Go(Label, Ahead, Side);
			Add(TEXT("face ") + Label, [this]() { AimedSince = 0.0; return true; });
			Add(TEXT("aim at ") + Label, [this, Label, Spot]()
			{
				const AActor* Target = Find<AActor>(Label);
				if (Target && !AimAt(Target, Target->GetActorTransform().TransformPositionNoScale(Spot)))
				{
					AimedSince = 0.0;
					return false;
				}
				// Hold it: the camera is still catching up after the move, and the target could slip away again
				const double Now = World()->GetTimeSeconds();
				AimedSince = AimedSince > 0.0 ? AimedSince : Now;
				return Now - AimedSince > 0.3;
			});
			Add(TEXT("press E at ") + Label, [this]() { Send(EKeys::E, true); return true; });
			AddWait(0.1);
			Add(TEXT("release E"), [this]() { Send(EKeys::E, false); return true; });
		}

		void UseLever(const TCHAR* Label) { Use(Label, FVector(0, 0, 60)); }
		void UseKey(const TCHAR* Label) { Use(Label, FVector(0, 0, 38)); }
		void UseNpc(const TCHAR* Label) { Use(Label, FVector(0, 0, 120)); }

		/** Doors face into their room, so the player stands behind them. Metal panels hang to the left of the hinge. */
		void UseMetalDoor(const TCHAR* Label) { Use(Label, FVector(0, -79, 110), -190.0, -79.0); }

		void Open(const FString& Label)
		{
			Add(Label + TEXT(" opens"), [this, Label]() { const AInteractableDoor* Door = Find<AInteractableDoor>(Label); return !Door || Door->IsFullyOpen(); });
		}

		void Closed(const FString& Label)
		{
			Add(Label + TEXT(" is closed"), [this, Label]() { const AInteractableDoor* Door = Find<AInteractableDoor>(Label); return !Door || Door->IsFullyClosed(); });
		}

		void Lit(const FString& Label, bool bLit = true)
		{
			Add(Label + (bLit ? TEXT(" is lit") : TEXT(" is dark")), [this, Label, bLit]() { const AInteractableLight* Torch = Find<AInteractableLight>(Label); return !Torch || Torch->bIsLit == bLit; });
		}

		/** Something that must be true right now, not eventually */
		void Check(const FString& Name, TFunction<bool()> Condition)
		{
			Add(Name, [this, Name, Condition]() { Test->TestTrue(Name, Condition()); return true; });
		}

		void Press(const FKey& Key)
		{
			Add(TEXT("press ") + Key.ToString(), [this, Key]() { Send(Key, true); Send(Key, false); return true; });
			AddWait(0.2);
		}
	};

	void Play(TSharedPtr<FGalleryScript> Script, const TCHAR* Level = TEXT("/Game/_Kit/Levels/Lvl_Examples"))
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(FString(Level)));
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		ADD_LATENT_AUTOMATION_COMMAND(GAME356Tests::FPlayScriptCommand(Script));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	}
}

#define GAME356_TEST(ClassName, TestName) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(ClassName, TestName, EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter) \
	bool ClassName::RunTest(const FString& Parameters)

GAME356_TEST(FGAME356ExamplesOneTest, "GAME356.Examples.Rooms1To6")
{
	using namespace GAME356ExamplesTests;
	if (!GAME356Tests::CanPlay(*this)) { return true; }
	TSharedPtr<FGalleryScript> S = MakeShared<FGalleryScript>(this);
	FGalleryScript* P = S.Get();
	P->Start();

	// 1. Doors
	P->UseMetalDoor(TEXT("Door_AwayFromPlayer"));
	P->Open(TEXT("Door_AwayFromPlayer"));
	P->UseMetalDoor(TEXT("Door_AutoClose"));
	P->Open(TEXT("Door_AutoClose"));
	P->Go(TEXT("Door_AutoClose"), -500.0);
	P->Closed(TEXT("Door_AutoClose"));
	P->Use(TEXT("Door_DoubleLeft"), FVector(0, 66, 110), -190.0, 66.0);
	P->Open(TEXT("Door_DoubleLeft"));
	P->Open(TEXT("Door_DoubleRight"));

	// 2. Locked door
	P->UseMetalDoor(TEXT("Door_NeedsCellarKey"));
	P->AddWait(1.0);
	P->Closed(TEXT("Door_NeedsCellarKey"));
	P->UseKey(TEXT("Key_CellarKey"));
	P->UseMetalDoor(TEXT("Door_NeedsCellarKey"));
	P->Open(TEXT("Door_NeedsCellarKey"));

	// 3. Lever and door
	P->UseLever(TEXT("Lever_OpensDoor"));
	P->Open(TEXT("Door_FollowsLever"));
	P->UseLever(TEXT("Lever_OpensDoor"));
	P->Closed(TEXT("Door_FollowsLever"));
	P->UseLever(TEXT("Lever_TriesLockedDoor"));
	P->AddWait(1.0);
	P->Closed(TEXT("Door_StillNeedsKey"));
	P->UseKey(TEXT("Key_VaultKey"));
	P->UseLever(TEXT("Lever_TriesLockedDoor"));
	P->Open(TEXT("Door_StillNeedsKey"));

	// 4. Buttons
	P->Use(TEXT("Button_Momentary"), FVector(8, 0, 0));
	P->Open(TEXT("Door_Momentary"));
	P->Closed(TEXT("Door_Momentary"));
	P->Use(TEXT("Button_OnOff"), FVector(8, 0, 0));
	P->Open(TEXT("Door_OnOff"));
	P->AddWait(1.0);
	P->Open(TEXT("Door_OnOff"));
	P->Use(TEXT("Button_OnOff"), FVector(8, 0, 0));
	P->Closed(TEXT("Door_OnOff"));

	// 5. Torches
	P->Lit(TEXT("Torch_Linked1"), false);
	P->Use(TEXT("Torch_LightsTheRest"), FVector(0, 0, 100));
	for (int32 i = 1; i <= 4; ++i) { P->Lit(FString::Printf(TEXT("Torch_Linked%d"), i)); }

	// 6. Traps
	auto Remember = [P]() { P->Add(TEXT("note health"), [P]() { P->HealthBefore = P->Health()->CurrentHealth; return true; }); };
	auto Unhurt = [P](const TCHAR* Name) { P->Check(Name, [P]() { return P->Health()->CurrentHealth == P->HealthBefore; }); };
	Remember();
	P->Go(TEXT("Trap_Instant"));
	P->Add(TEXT("the instant trap hurts"), [P]() { return P->Health()->CurrentHealth == P->HealthBefore - 10.0f; });
	P->Go(TEXT("Trap_Instant"), 250.0);
	Remember();
	P->Go(TEXT("Trap_Delayed"));
	P->AddWait(0.4);
	P->Go(TEXT("Trap_Delayed"), 250.0);
	P->AddWait(1.2);
	Unhurt(TEXT("stepping off the delayed trap in time saves you"));
	P->Go(TEXT("Trap_Delayed"), 250.0);
	P->AddWait(3.5);
	P->Go(TEXT("Trap_Delayed"));
	P->Add(TEXT("staying on the delayed trap hurts"), [P]() { return P->Health()->CurrentHealth == P->HealthBefore - 10.0f; });
	P->Use(TEXT("Trap_Instant"), FVector(0, 120, 60), 200.0, 120.0);
	P->Add(TEXT("the trap is disarmed at its post"), [P]() { const AInteractableTrap* Trap = P->Find<AInteractableTrap>(TEXT("Trap_Instant")); return !Trap || !Trap->bIsArmed; });
	Remember();
	P->Go(TEXT("Trap_Instant"));
	P->AddWait(0.5);
	Unhurt(TEXT("a disarmed trap is safe"));
	P->Go(TEXT("Trap_Fire"), 250.0);
	Remember();
	P->Go(TEXT("Trap_Fire"));
	P->Add(TEXT("the fire keeps hurting"), [P]() { return P->Health()->CurrentHealth <= P->HealthBefore - 12.0f; });
	P->Go(TEXT("Trap_Fire"), 250.0);
	Remember();
	P->Add(TEXT("you still burn after stepping out"), [P]() { return P->Health()->CurrentHealth < P->HealthBefore; });
	P->AddWait(3.0);
	Remember();
	P->AddWait(1.0);
	Unhurt(TEXT("the burn ends"));
	P->Check(TEXT("a burning player can still walk"), [P]() { return P->Player()->GetCharacterMovement()->MovementMode == MOVE_Walking; });

	Play(S);
	return true;
}

GAME356_TEST(FGAME356ExamplesTwoTest, "GAME356.Examples.Rooms7To12")
{
	using namespace GAME356ExamplesTests;
	if (!GAME356Tests::CanPlay(*this)) { return true; }
	TSharedPtr<FGalleryScript> S = MakeShared<FGalleryScript>(this);
	FGalleryScript* P = S.Get();
	P->Start();

	// 7. Trigger volumes. Stepping back 200 leaves every pad.
	P->Go(TEXT("Volume_EnterOnce"));
	P->Lit(TEXT("Torch_EnterOnce"));
	P->Go(TEXT("Volume_EnterOnce"), -200.0);
	P->AddWait(0.5);
	P->Lit(TEXT("Torch_EnterOnce"));
	P->Go(TEXT("Volume_Toggle"));
	P->Lit(TEXT("Torch_Toggle"));
	P->Go(TEXT("Volume_Toggle"), -200.0);
	P->AddWait(0.3);
	P->Go(TEXT("Volume_Toggle"));
	P->Lit(TEXT("Torch_Toggle"), false);
	P->Go(TEXT("Volume_WhileInside"));
	P->AddWait(0.4);
	P->Go(TEXT("Volume_WhileInside"), -200.0);
	P->AddWait(1.2);
	P->Check(TEXT("While Inside: leaving early keeps it dark"), [P]() { return !P->Find<AInteractableLight>(TEXT("Torch_WhileInside"))->bIsLit; });
	P->Go(TEXT("Volume_WhileInside"));
	P->Lit(TEXT("Torch_WhileInside"));
	P->Go(TEXT("Volume_WhileInside"), -200.0);
	P->Lit(TEXT("Torch_WhileInside"), false);
	P->Go(TEXT("Volume_EnterExit"));
	P->AddWait(0.4);
	P->Go(TEXT("Volume_EnterExit"), -200.0);
	P->Lit(TEXT("Torch_EnterExit"));
	P->Lit(TEXT("Torch_EnterExit"), false);

	// 8. Gates
	P->UseLever(TEXT("Lever_All1"));
	P->UseLever(TEXT("Lever_All2"));
	P->AddWait(1.0);
	P->Closed(TEXT("Door_AllActive"));
	P->UseLever(TEXT("Lever_All3"));
	P->Open(TEXT("Door_AllActive"));
	P->UseLever(TEXT("Lever_Any1"));
	P->AddWait(1.0);
	P->Closed(TEXT("Door_AnyTwo"));
	P->UseLever(TEXT("Lever_Any3"));
	P->Open(TEXT("Door_AnyTwo"));

	// 9. In order
	auto LeversDown = [P]()
	{
		P->Add(TEXT("the levers drop back"), [P]()
		{
			for (const TCHAR* Label : { TEXT("Lever_Order1"), TEXT("Lever_Order2"), TEXT("Lever_Order3") })
			{
				if (P->Find<AInteractableLever>(Label)->bIsActive) { return false; }
			}
			return true;
		});
	};
	P->UseLever(TEXT("Lever_Order2"));
	P->AddWait(0.3);
	LeversDown();
	P->Closed(TEXT("Door_InOrder"));
	for (const TCHAR* Label : { TEXT("Lever_Order1"), TEXT("Lever_Order2"), TEXT("Lever_Order3") })
	{
		P->AddWait(0.5);
		P->UseLever(Label);
	}
	P->Open(TEXT("Door_InOrder"));

	// As the sign says: pulling one closes the door, and a wrong order still resets
	P->UseLever(TEXT("Lever_Order1"));
	P->Closed(TEXT("Door_InOrder"));
	LeversDown();

	// 10. Items
	P->Use(TEXT("Gem_1"), FVector(0, 0, 38));
	P->Use(TEXT("Gem_2"), FVector(0, 0, 38));
	P->AddWait(1.0);
	P->Closed(TEXT("Door_NeedsThreeGems"));
	P->Use(TEXT("Gem_3"), FVector(0, 0, 38));
	P->Open(TEXT("Door_NeedsThreeGems"));
	P->Check(TEXT("three gems in the inventory"), [P]() { return P->Player()->FindComponentByClass<UInventoryComponent>()->GetItemCount(TEXT("Gem")) == 3; });

	// 11. Notes
	auto Walking = [P]() { return P->Player()->GetCharacterMovement()->MovementMode == MOVE_Walking; };
	P->Use(TEXT("Note_Default"), FVector(0, 0, 98));
	P->Add(TEXT("the default note opens and you can walk"), [P, Walking]() { return P->Panels()->GetPanel() && Walking(); });
	P->Go(TEXT("Note_Default"), 400.0);
	P->Add(TEXT("walking away closes it"), [P]() { return !P->Panels()->IsTextPanelOpen(); });
	P->Use(TEXT("Note_HoldsPlayer"), FVector(0, 0, 98));
	P->Add(TEXT("the other note holds you still"), [P, Walking]() { return P->Panels()->GetPanel() && !Walking(); });
	P->Press(EKeys::E);
	P->Add(TEXT("E closes it and lets you go"), [P, Walking]() { return !P->Panels()->IsTextPanelOpen() && Walking(); });

	// 12. Dialogue
	auto Choices = [P](int32 Count)
	{
		P->Add(FString::Printf(TEXT("%d choices show"), Count), [P, Count]() { return P->Panels()->GetPanel() && P->Panels()->GetPanel()->GetButtons().Num() == Count; });
	};
	P->UseNpc(TEXT("Npc_Gatekeeper"));
	Choices(2);
	P->Press(EKeys::One);
	P->Open(TEXT("Door_Asked"));
	P->Closed(TEXT("Door_Password"));
	P->UseNpc(TEXT("Npc_Friend"));
	Choices(2);
	P->Press(EKeys::One);
	P->UseNpc(TEXT("Npc_Gatekeeper"));
	Choices(3);
	P->Press(EKeys::Two);
	P->Open(TEXT("Door_Password"));

	Play(S);
	return true;
}

GAME356_TEST(FGAME356ExamplesCombatTest, "GAME356.Examples.Rooms13And14")
{
	using namespace GAME356ExamplesTests;
	if (!GAME356Tests::CanPlay(*this)) { return true; }
	TSharedPtr<FGalleryScript> S = MakeShared<FGalleryScript>(this);
	FGalleryScript* P = S.Get();
	P->Start();

	// 13. Patrol. Watch from the glass: both enemies visit every waypoint and never notice the player.
	TSharedPtr<TMap<FString, TArray<int32>>> Visits = MakeShared<TMap<FString, TArray<int32>>>();
	TSharedPtr<bool> bNoticed = MakeShared<bool>(false);
	const TPair<const TCHAR*, const TCHAR*> Patrols[] = { { TEXT("Enemy_Loop"), TEXT("Path_Loop") }, { TEXT("Enemy_BackAndForth"), TEXT("Path_BackAndForth") } };
	P->Add(TEXT("stand at the glass"), [P]() { P->MoveTo(FVector(5250.0, -250.0, 0.0)); P->Controller->SetControlRotation(FRotator(0.0, 0.0, 0.0)); return true; });
	for (const auto& Patrol : Patrols)
	{
		const FString Enemy = Patrol.Key, Path = Patrol.Value;
		P->Add(Enemy + TEXT(" walks its whole path"), [P, Patrols, Visits, bNoticed, Enemy]()
		{
			for (const auto& Each : Patrols)
			{
				const AEnemyCharacterBase* Walker = P->Find<AEnemyCharacterBase>(Each.Key);
				const APatrolPath* Route = P->Find<APatrolPath>(Each.Value);
				if (!Walker || !Route) { return true; }
				TArray<int32>& Seen = Visits->FindOrAdd(Each.Key);
				for (int32 i = 0; i < Route->GetNumPatrolPoints(); ++i)
				{
					if (FVector::Dist2D(Walker->GetActorLocation(), Route->GetPatrolPoint(i)) < 120.0 && (Seen.Num() == 0 || Seen.Last() != i))
					{
						Seen.Add(i);
					}
				}
				const AEnemyAIControllerBase* Brain = Cast<AEnemyAIControllerBase>(Walker->GetController());
				*bNoticed |= Brain && Brain->GetCurrentState() != EEnemyAIState::Patrolling && Brain->GetCurrentState() != EEnemyAIState::Idle;
			}
			// Back where it started, with every point in between
			return Visits->FindChecked(Enemy).Num() >= 5;
		}, 60.0);
	}
	P->Add(TEXT("in the right order"), [P, Visits, bNoticed]()
	{
		auto Order = [&Visits](const TCHAR* Name)
		{
			TArray<int32> Seen = Visits->FindRef(Name);
			Seen.SetNum(FMath::Min(Seen.Num(), 5));
			return FString::JoinBy(Seen, TEXT(" "), [](int32 i) { return FString::FromInt(i); });
		};
		P->Test->TestEqual(TEXT("Loop"), Order(TEXT("Enemy_Loop")), FString(TEXT("0 1 2 3 0")));
		P->Test->TestEqual(TEXT("Back and forth"), Order(TEXT("Enemy_BackAndForth")), FString(TEXT("0 1 2 1 0")));
		P->Test->TestFalse(TEXT("The enemies can't see through the glass"), *bNoticed);
		return true;
	});

	// 14. Encounter
	auto Arena = [P]() { return P->Find<AEncounterTrigger>(TEXT("Encounter_Arena")); };
	P->Use(TEXT("Door_ArenaLeft"), FVector(0, 66, 110), -190.0, 66.0);
	P->Open(TEXT("Door_ArenaLeft"));
	P->Go(TEXT("Encounter_Arena"), -300.0);
	P->Add(TEXT("two enemies appear at the added points"), [P, Arena]()
	{
		if (Arena()->SpawnedEnemies.Num() != 2) { return false; }
		const FVector Center = Arena()->GetActorLocation();
		P->Test->TestTrue(TEXT("one on each side"), FMath::Abs(Arena()->SpawnedEnemies[0]->GetActorLocation().Y - Arena()->SpawnedEnemies[1]->GetActorLocation().Y) > 400.0);
		P->Test->TestTrue(TEXT("at the far end"), Arena()->SpawnedEnemies[0]->GetActorLocation().X > Center.X + 300.0);
		return true;
	});
	P->Closed(TEXT("Door_ArenaLeft"));
	P->Closed(TEXT("Door_ArenaRight"));
	P->Lit(TEXT("Torch_Arena1"));
	P->Lit(TEXT("Torch_Arena2"));
	P->Add(TEXT("the enemies come for the player"), [Arena]()
	{
		const AEnemyAIControllerBase* Brain = Cast<AEnemyAIControllerBase>(Arena()->SpawnedEnemies[0]->GetController());
		return Brain && Brain->GetCurrentState() != EEnemyAIState::Patrolling && Brain->GetCurrentState() != EEnemyAIState::Idle;
	});
	P->Add(TEXT("the player's own attacks kill the enemies"), [P, Arena]()
	{
		// Keep facing the nearest one and swing. The player can't be hurt: this is about whether the fight can be won.
		P->Health()->CurrentHealth = P->Health()->MaxHealth;
		AEnemyCharacterBase* Nearest = nullptr;
		for (AEnemyCharacterBase* Enemy : Arena()->SpawnedEnemies)
		{
			if (IsValid(Enemy) && !Enemy->HealthComp->bIsDead && (!Nearest || Enemy->GetDistanceTo(P->Player()) < Nearest->GetDistanceTo(P->Player())))
			{
				Nearest = Enemy;
			}
		}
		if (!Nearest) { return true; }
		const FRotator Facing(0.0, (Nearest->GetActorLocation() - P->Player()->GetActorLocation()).Rotation().Yaw, 0.0);
		P->Controller->SetControlRotation(Facing);
		P->Player()->SetActorRotation(Facing);
		const bool bDown = FMath::Fmod(FPlatformTime::Seconds(), 0.5) < 0.1;
		if (Nearest->GetDistanceTo(P->Player()) < 180.0)
		{
			P->Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton, bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f));
		}
		return false;
	}, 60.0);
	P->Open(TEXT("Door_ArenaLeft"));
	P->Open(TEXT("Door_ArenaRight"));
	P->Lit(TEXT("Torch_Arena1"), false);

	Play(S);
	return true;
}

// ---- Lvl_ExampleQuest, built by Tools/EditorScripts/build_example_quest.py ----

namespace GAME356ExamplesTests
{
	/** Play the example quest to its end by one of its two routes. Nothing here touches the quest itself. */
	bool PlayQuest(FAutomationTestBase* Test, bool bQuietWay)
	{
		TSharedPtr<FGalleryScript> S = MakeShared<FGalleryScript>(Test);
		FGalleryScript* P = S.Get();
		P->Start();

		auto Quest = [P]() { return P->Find<AQuestActor>(TEXT("Quest_WardensLetter")); };
		auto At = [P, Quest](const TCHAR* Stage, const TCHAR* Objective)
		{
			const FName Name(Stage);
			const FString Words(Objective);
			P->Add(FString(TEXT("the quest reaches stage ")) + Stage, [Quest, Name]() { return Quest() && Quest()->CurrentStage == Name; });
			P->Check(FString(TEXT("the screen says: ")) + Objective, [Quest, Words]()
			{
				const UQuestTrackerWidget* Tracker = Quest()->GetTracker();
				return Tracker && Tracker->IsInViewport() && Tracker->GetAllText().Contains(Words);
			});
		};
		P->Add(TEXT("the quest has no setup problems"), [P, Quest]() { P->Test->TestEqual(TEXT("Problems"), FString::Join(Quest()->FindProblems(), TEXT(" | ")), FString()); return true; });

		At(TEXT("10"), TEXT("Talk to Marta"));
		P->Check(TEXT("the key is hidden at first"), [P]() { return P->Find<AActor>(TEXT("Key_Cellar"))->IsHidden(); });
		P->UseNpc(TEXT("Npc_Marta"));
		P->AddWait(0.3);
		P->Press(EKeys::E);
		At(TEXT("20"), TEXT("Find the cellar key"));
		P->UseKey(TEXT("Key_Cellar"));
		At(TEXT("30"), TEXT("Ask Tom"));
		P->UseMetalDoor(TEXT("Door_Cellar"));
		P->Open(TEXT("Door_Cellar"));
		P->Closed(TEXT("Door_Quiet"));
		P->Closed(TEXT("Door_Guards"));
		P->UseNpc(TEXT("Npc_Tom"));
		P->AddWait(0.3);
		P->Press(bQuietWay ? EKeys::One : EKeys::Two);
		if (bQuietWay)
		{
			At(TEXT("40A"), TEXT("Pull the lever"));
			P->Open(TEXT("Door_Quiet"));
			P->Closed(TEXT("Door_Guards"));
			P->UseLever(TEXT("Lever_Vault"));
		}
		else
		{
			At(TEXT("40B"), TEXT("Defeat the guards"));
			P->Open(TEXT("Door_Guards"));
			P->Closed(TEXT("Door_Quiet"));
			P->Go(TEXT("Encounter_Guards"), -200.0);
			P->Add(TEXT("both guards appear"), [P]() { return P->Find<AEncounterTrigger>(TEXT("Encounter_Guards"))->SpawnedEnemies.Num() == 2; });
			P->Closed(TEXT("Door_Guards"));
			P->Check(TEXT("the fight has to be won first"), [Quest]() { return Quest()->CurrentStage == FName(TEXT("40B")); });
			P->Add(TEXT("win the fight"), [P]()
			{
				for (AEnemyCharacterBase* Guard : P->Find<AEncounterTrigger>(TEXT("Encounter_Guards"))->SpawnedEnemies)
				{
					if (IsValid(Guard)) { Guard->HealthComp->Kill(P->Player()); }
				}
				return true;
			});
			P->Open(TEXT("Door_Guards"));
		}
		At(TEXT("50"), TEXT("Read the warden"));
		P->Open(TEXT("Door_Vault"));
		P->Use(TEXT("Note_Letter"), FVector(0, 0, 98));
		P->Add(TEXT("the quest is complete"), [Quest]() { return Quest()->bIsComplete && Quest()->GetTracker()->GetAllText().Contains(TEXT("Quest complete")); });

		Play(S, TEXT("/Game/_Kit/Levels/Lvl_ExampleQuest"));
		return true;
	}
}

GAME356_TEST(FGAME356ExampleQuestQuietTest, "GAME356.Examples.QuestQuietWay")
{
	return !GAME356Tests::CanPlay(*this) || GAME356ExamplesTests::PlayQuest(this, true);
}

GAME356_TEST(FGAME356ExampleQuestGuardsTest, "GAME356.Examples.QuestGuardsWay")
{
	return !GAME356Tests::CanPlay(*this) || GAME356ExamplesTests::PlayQuest(this, false);
}

#undef GAME356_TEST

#endif // WITH_DEV_AUTOMATION_TESTS
