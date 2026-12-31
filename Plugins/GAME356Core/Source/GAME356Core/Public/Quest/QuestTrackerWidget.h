// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuestTrackerWidget.generated.h"

class UTextBlock;

/** Shows a quest's objective in the corner of the screen, and each new journal entry for a while. Made by the quest itself. */
UCLASS(NotBlueprintable, HideDropdown)
class GAME356CORE_API UQuestTrackerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Call this before adding it to the screen the first time: it also builds the widget */
	void Show(const FText& QuestName, const FText& Objective, const FText& JournalEntry, bool bComplete);

	/** Everything the player can see right now, for tests */
	FString GetAllText() const;

	/** Seconds a journal entry stays: long enough to read it */
	static float ReadingTime(const FText& Text);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY()
	TObjectPtr<UTextBlock> ObjectiveText;

	UPROPERTY()
	TObjectPtr<UTextBlock> JournalText;

	float JournalTimeLeft = 0.0f;

	void Build();
};
