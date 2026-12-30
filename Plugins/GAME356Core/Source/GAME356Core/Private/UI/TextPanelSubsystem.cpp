// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "UI/TextPanelSubsystem.h"
#include "Components/HealthComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

UTextPanelSubsystem* UTextPanelSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UTextPanelSubsystem>() : nullptr;
}

AActor* UTextPanelSubsystem::FindReader(const UObject* WorldContext, AActor* Asked)
{
	if (!Asked)
	{
		return UGameplayStatics::GetPlayerPawn(WorldContext, 0);
	}
	// An enemy that walks into a linked trigger volume can't read
	const APawn* Pawn = Cast<APawn>(Asked);
	return Pawn && Pawn->GetController() && !Pawn->IsPlayerControlled() ? nullptr : Asked;
}

bool UTextPanelSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UTextPanelSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UTextPanelSubsystem, STATGROUP_Tickables);
}

void UTextPanelSubsystem::Open(const FTextPanelSession& NewSession, const FTextPanelContent& Content)
{
	CloseTextPanel();

	if (bOpen)
	{
		TearDown();
	}

	Session = NewSession;
	bOpen = true;

	AActor* Viewer = Session.Viewer.Get();
	if (!Viewer)
	{
		return;
	}
	StartDistance = Session.SourceActor.IsValid() ? FVector::Dist(Viewer->GetActorLocation(), Session.SourceActor->GetActorLocation()) : 0.0;
	if (Session.bCloseWhenHurt)
	{
		Viewer->OnTakeAnyDamage.AddUniqueDynamic(this, &UTextPanelSubsystem::OnViewerHurt);
	}
	const UHealthComponent* Health = Viewer->FindComponentByClass<UHealthComponent>();
	LastHealth = Health ? Health->CurrentHealth : 0.0f;

	HoldStill();
	if (Session.bShowPanel)
	{
		ShowPanel(Content);
	}
}

void UTextPanelSubsystem::HoldStill()
{
	ACharacter* Character = Session.bHoldStill ? Cast<ACharacter>(Session.Viewer.Get()) : nullptr;
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;

	// Someone in the air has to land first (Tick tries again), or they'd hang there
	if (Movement && HeldMovementMode == MOVE_None && Movement->MovementMode != MOVE_None && !Movement->IsFalling())
	{
		HeldMovementMode = Movement->MovementMode;
		Movement->DisableMovement();
	}
}

void UTextPanelSubsystem::ShowPanel(const FTextPanelContent& Content)
{
	const APawn* Pawn = Cast<APawn>(Session.Viewer.Get());
	APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!Controller || !Controller->IsLocalPlayerController())
	{
		return;
	}

	Panel = CreateWidget<UTextPanelWidget>(Controller, UTextPanelWidget::StaticClass());
	if (!Panel)
	{
		return;
	}
	Panel->Build(Content);
	Panel->OnPicked = Session.Pick;
	Panel->OnLeave = [this]() { CloseTextPanel(); };
	Panel->AddToViewport(50); // above the reticle and health bars

	if (Content.bTakesInput)
	{
		InputOwner = Controller;
		bCursorWasShown = Controller->bShowMouseCursor;
		Controller->FlushPressedKeys(); // or held keys would still count as held afterwards
		Controller->SetShowMouseCursor(true);
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Panel->TakeWidget());
		Controller->SetInputMode(Mode);
	}
}

void UTextPanelSubsystem::CloseTextPanel()
{
	if (!bOpen)
	{
		return;
	}
	const TWeakObjectPtr<UObject> Source = Session.Source;
	const TFunction<void()> RequestClose = Session.RequestClose;
	if (Source.IsValid() && RequestClose)
	{
		RequestClose();
	}
	// Normally the source has already called Finish. If it's gone, clean up here.
	if (bOpen && Session.Source == Source)
	{
		TearDown();
	}
}

void UTextPanelSubsystem::Finish(const UObject* Source)
{
	if (bOpen && Session.Source.Get(/*bEvenIfPendingKill*/ true) == Source)
	{
		TearDown();
	}
}

void UTextPanelSubsystem::TearDown()
{
	bOpen = false;

	if (AActor* Viewer = Session.Viewer.Get())
	{
		Viewer->OnTakeAnyDamage.RemoveDynamic(this, &UTextPanelSubsystem::OnViewerHurt);

		const ACharacter* Character = Cast<ACharacter>(Viewer);
		UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
		const UHealthComponent* Health = Viewer->FindComponentByClass<UHealthComponent>();
		const bool bDead = Health && Health->bIsDead;

		// Only undo our own hold: leave a movement mode someone else has set since, and the dead
		if (Movement && HeldMovementMode != MOVE_None && Movement->MovementMode == MOVE_None && !bDead)
		{
			Movement->SetMovementMode(HeldMovementMode);
		}
	}
	HeldMovementMode = MOVE_None;

	if (Panel)
	{
		Panel->RemoveFromParent();
		Panel = nullptr;
	}
	if (APlayerController* Controller = InputOwner.Get())
	{
		Controller->SetShowMouseCursor(bCursorWasShown);
		Controller->SetInputMode(FInputModeGameOnly());
	}
	InputOwner = nullptr;
	Session = FTextPanelSession();
}

void UTextPanelSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bOpen)
	{
		return;
	}

	const AActor* Viewer = Session.Viewer.Get();
	if (!Viewer || !Session.Source.IsValid() || !Session.SourceActor.IsValid())
	{
		CloseTextPanel();
		return;
	}

	if (Session.WalkAwayDistance > 0.0f
		&& FVector::Dist(Viewer->GetActorLocation(), Session.SourceActor->GetActorLocation()) > StartDistance + Session.WalkAwayDistance)
	{
		CloseTextPanel();
		return;
	}

	if (const UHealthComponent* Health = Viewer->FindComponentByClass<UHealthComponent>())
	{
		// Catches damage dealt straight to the Health component, which skips OnTakeAnyDamage
		const bool bHurt = Health->CurrentHealth < LastHealth;
		LastHealth = Health->CurrentHealth;
		if (Health->bIsDead || (bHurt && Session.bCloseWhenHurt))
		{
			CloseTextPanel();
			return;
		}
	}

	HoldStill();
}

void UTextPanelSubsystem::OnViewerHurt(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage > 0.0f)
	{
		CloseTextPanel();
	}
}
