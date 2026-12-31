// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT
//
// Plays a level as the kit's player, with real key events, one step at a time. For tests of things that
// only work in Play mode: the reticle, input, movement, enemies.

#pragma once

#include "CoreMinimal.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "UI/InteractionWidget.h"
#include "UI/TextPanelSubsystem.h"

class AInteractableDialogue;
class AInteractableReadable;

#if WITH_DEV_AUTOMATION_TESTS

namespace GAME356Tests
{
	/** Play tests replace the open level, and the reticle only looks around while the screen is drawn. */
	inline bool CanPlay(FAutomationTestBase& Test)
	{
		if (FApp::IsUnattended() && FApp::CanEverRender())
		{
			return true;
		}
		Test.AddWarning(TEXT("Skipped: run it from the command line with -unattended -RenderOffscreen, not -nullrhi."));
		return false;
	}

	/** Runs steps in order. A step returns true when it's done; the test fails if that takes too long. */
	struct FPlayScript
	{
		explicit FPlayScript(FAutomationTestBase* InTest) : Test(InTest) {}

		FAutomationTestBase* Test;
		struct FStep { FString Name; TFunction<bool()> Run; double Timeout; };
		TArray<FStep> Steps;
		int32 Current = 0;
		double StepStart = 0.0;

		/** What to say about the level when a step never happens */
		TFunction<FString()> Describe;

		/** Runs every frame alongside the steps */
		TFunction<void()> EveryFrame;

		APlayerController* Controller = nullptr;
		AInteractableDialogue* Npc = nullptr;
		AInteractableReadable* Note = nullptr;

		static UWorld* World() { return GEditor->PlayWorld; }
		static UTextPanelSubsystem* Panels() { return UTextPanelSubsystem::Get(World()); }
		ACharacter* Player() const { return Controller ? Cast<ACharacter>(Controller->GetPawn()) : nullptr; }

		/** Find an actor by its name in the Outliner */
		template <typename T>
		T* Find(const FString& Label) const
		{
			for (TActorIterator<T> It(World()); It; ++It)
			{
				if (It->GetActorLabel() == Label)
				{
					return *It;
				}
			}
			Test->AddError(FString::Printf(TEXT("Not in the level: %s"), *Label));
			return nullptr;
		}

		static void Send(const FKey& Key, bool bDown, bool bRepeat = false)
		{
			const uint32* KeyCode = nullptr;
			const uint32* CharCode = nullptr;
			FInputKeyManager::Get().GetCodesFromKey(Key, KeyCode, CharCode);
			const FKeyEvent Event(Key, FModifierKeysState(), 0, bRepeat, CharCode ? *CharCode : 0, KeyCode ? *KeyCode : 0);
			bDown ? FSlateApplication::Get().ProcessKeyDownEvent(Event) : FSlateApplication::Get().ProcessKeyUpEvent(Event);
		}

		/** Turn the camera to a spot. True once the reticle has picked up Target. */
		bool AimAt(const AActor* Target, const FVector& Spot) const
		{
			Controller->SetControlRotation((Spot - Controller->PlayerCameraManager->GetCameraLocation()).Rotation());
			TArray<UUserWidget*> Found;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World(), Found, UInteractionWidget::StaticClass(), false);
			return Found.Num() > 0 && CastChecked<UInteractionWidget>(Found[0])->CurrentTarget == Target;
		}

		bool Aim(const AActor* Target, double Height) const
		{
			return AimAt(Target, Target->GetActorLocation() + FVector(0.0, 0.0, Height));
		}

		void Add(const FString& Name, TFunction<bool()> Run, double Timeout = 10.0) { Steps.Add({ Name, MoveTemp(Run), Timeout }); }

		void AddWait(double Seconds)
		{
			Add(TEXT("wait"), [this, Seconds]() { return World()->GetTimeSeconds() - WaitFrom(Seconds) >= Seconds; }, Seconds + 20.0);
		}

		bool Update()
		{
			if (StepStart == 0.0)
			{
				StepStart = FPlatformTime::Seconds();
			}
			if (EveryFrame && World() && Controller)
			{
				EveryFrame();
			}
			if (!Steps.IsValidIndex(Current))
			{
				return true;
			}
			if (Steps[Current].Run())
			{
				++Current;
				StepStart = FPlatformTime::Seconds();
				WaitStart = -1.0;
				return false;
			}
			if (FPlatformTime::Seconds() - StepStart > Steps[Current].Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Never happened: %s. %s"), *Steps[Current].Name, Describe ? *Describe() : TEXT("")));
				return true;
			}
			return false;
		}

	private:
		double WaitStart = -1.0;

		double WaitFrom(double)
		{
			if (WaitStart < 0.0)
			{
				WaitStart = World()->GetTimeSeconds();
			}
			return WaitStart;
		}
	};

	/** Latent command that runs a script to its end */
	class FPlayScriptCommand : public IAutomationLatentCommand
	{
	public:
		explicit FPlayScriptCommand(TSharedPtr<FPlayScript> InScript) : Script(InScript) {}
		virtual bool Update() override { return Script->Update(); }

	private:
		TSharedPtr<FPlayScript> Script;
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
