// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "TextPanelWidget.generated.h"

class UTexture2D;

/** What a text panel shows. */
struct FTextPanelContent
{
	FText Title;
	FText Body;
	UTexture2D* Picture = nullptr;

	/** Dialogue only: one button per entry. With none, a single Continue button shows. */
	TArray<FText> Choices;

	/** True for dialogue: the panel takes the mouse and keyboard. False for notes: the player keeps control. */
	bool bTakesInput = false;
};

/** A choice button that knows which choice it is. */
UCLASS(NotBlueprintable, HideDropdown)
class GAME356CORE_API UTextPanelButton : public UButton
{
	GENERATED_BODY()

public:
	/** Index into the choices, or INDEX_NONE for Continue */
	int32 ChoiceIndex = INDEX_NONE;

	TFunction<void(int32)> OnPicked;

	UFUNCTION()
	void HandleClicked();
};

/**
 * The kit's built-in panel for notes and dialogue. It is laid out in code, so there is nothing to
 * set up in a level. TextPanelSubsystem opens and closes it.
 *
 * To make your own UI instead, untick Show Built In Panel on the note or dialogue.
 */
UCLASS(NotBlueprintable, HideDropdown)
class GAME356CORE_API UTextPanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Lay out the panel. Call once, before adding it to the screen. */
	void Build(const FTextPanelContent& Content);

	/** The player picked a choice (INDEX_NONE for Continue) */
	TFunction<void(int32)> OnPicked;

	/** The player asked to leave */
	TFunction<void()> OnLeave;

	/** The choice buttons, in order */
	const TArray<TObjectPtr<UTextPanelButton>>& GetButtons() const { return Buttons; }

	/** Every piece of text on the panel, for tests */
	FString GetAllText() const;

protected:
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UTextPanelButton>> Buttons;

	bool bTakesInput = false;

	/** Real choices, or just Continue? */
	bool bHasChoices = false;

	/** The key pressed while the panel was up. The key that opened the panel doesn't count. */
	FKey HeldKey;

	void Pick(int32 ChoiceIndex);
	static bool IsLeaveKey(const FKey& Key);
	static int32 NumberKeyIndex(const FKey& Key);
};
