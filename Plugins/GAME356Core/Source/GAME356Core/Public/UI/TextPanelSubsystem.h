// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UI/TextPanelWidget.h"
#include "TextPanelSubsystem.generated.h"

class ACharacter;
class APlayerController;

/** One open note or conversation. */
struct FTextPanelSession
{
	/** The note or dialogue component that opened it */
	TWeakObjectPtr<UObject> Source;

	/** Where it is in the level */
	TWeakObjectPtr<AActor> SourceActor;

	/** The player reading it */
	TWeakObjectPtr<AActor> Viewer;

	/** Hold the player still while it's open */
	bool bHoldStill = false;

	/** Close when the player gets this much farther away than they started (0 = never) */
	float WalkAwayDistance = 0.0f;

	/** Close when the player takes damage */
	bool bCloseWhenHurt = false;

	/** Show the kit's panel, or leave the screen to a student's own UI */
	bool bShowPanel = true;

	/** Asks the source to close itself. It answers by calling Finish. */
	TFunction<void()> RequestClose;

	/** The player picked a choice (INDEX_NONE for Continue) */
	TFunction<void(int32)> Pick;
};

/**
 * Keeps track of the one note or conversation that is open: shows the panel, holds the player still,
 * and closes it when the player walks away, gets hurt, dies or is gone.
 */
UCLASS()
class GAME356CORE_API UTextPanelSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Find it for any object in a level. Null outside play. */
	static UTextPanelSubsystem* Get(const UObject* WorldContext);

	/** Who should read this: the given actor, or the player when none is given. Null for an enemy. */
	static AActor* FindReader(const UObject* WorldContext, AActor* Asked);

	/** Open a session. Whatever was open closes first. */
	void Open(const FTextPanelSession& NewSession, const FTextPanelContent& Content);

	/** The source has closed: take the panel down and give control back. Ignored for any other source. */
	void Finish(const UObject* Source);

	/** Is a note or conversation open? */
	UFUNCTION(BlueprintPure, Category = "Text Panel")
	bool IsTextPanelOpen() const { return bOpen; }

	/** Close the open note or conversation, without making a choice */
	UFUNCTION(BlueprintCallable, Category = "Text Panel")
	void CloseTextPanel();

	/** The kit's panel, when it's on screen */
	UTextPanelWidget* GetPanel() const { return Panel; }

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool bOpen = false;
	FTextPanelSession Session;
	double StartDistance = 0.0;
	float LastHealth = 0.0f;

	/** How the player was moving before being held still (MOVE_None = not held) */
	TEnumAsByte<EMovementMode> HeldMovementMode = MOVE_None;

	UPROPERTY()
	TObjectPtr<UTextPanelWidget> Panel;

	/** Set while the panel has this player's mouse and keyboard */
	TWeakObjectPtr<APlayerController> InputOwner;
	bool bCursorWasShown = false;

	void HoldStill();
	void ShowPanel(const FTextPanelContent& Content);
	void TearDown();

	UFUNCTION()
	void OnViewerHurt(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);
};
