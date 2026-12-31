// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Quest/QuestTrackerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#define LOCTEXT_NAMESPACE "GAME356QuestTracker"

namespace
{
	constexpr float FadeTime = 1.0f;
}

void UQuestTrackerWidget::Build()
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	auto AddText = [this, Column](float Size, const FLinearColor& Color, const TCHAR* Typeface, float Above)
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = Size;
		Font.TypefaceFontName = Typeface;
		Block->SetFont(Font);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetWrapTextAt(420.0f);
		Column->AddChildToVerticalBox(Block)->SetPadding(FMargin(0.0f, Above, 0.0f, 0.0f));
		return Block;
	};
	NameText = AddText(15.0f, FLinearColor(0.90f, 0.62f, 0.25f), TEXT("Bold"), 0.0f);
	ObjectiveText = AddText(19.0f, FLinearColor(0.95f, 0.93f, 0.90f), TEXT("Regular"), 4.0f);
	JournalText = AddText(15.0f, FLinearColor(0.72f, 0.70f, 0.66f), TEXT("Italic"), 10.0f);

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.012f, 0.010f, 0.009f, 0.72f), 8.0f));
	Panel->SetPadding(FMargin(20.0f, 14.0f));
	Panel->AddChild(Column);

	UBorder* Screen = WidgetTree->ConstructWidget<UBorder>();
	Screen->SetBrushColor(FLinearColor::Transparent);
	Screen->SetPadding(FMargin(36.0f));
	Screen->SetHorizontalAlignment(HAlign_Right); // Unreal prints its own messages on the left
	Screen->SetVerticalAlignment(VAlign_Top);
	Screen->AddChild(Panel);

	WidgetTree->RootWidget = Screen;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UQuestTrackerWidget::Show(const FText& QuestName, const FText& Objective, const FText& JournalEntry, bool bComplete)
{
	if (!NameText)
	{
		Build();
	}
	NameText->SetText(QuestName);
	ObjectiveText->SetText(bComplete ? LOCTEXT("Complete", "Quest complete") : Objective);
	ObjectiveText->SetVisibility(bComplete || !Objective.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	JournalText->SetText(JournalEntry);
	JournalText->SetRenderOpacity(1.0f);
	JournalText->SetVisibility(JournalEntry.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	JournalTimeLeft = JournalEntry.IsEmpty() ? 0.0f : ReadingTime(JournalEntry);
}

float UQuestTrackerWidget::ReadingTime(const FText& Text)
{
	return FMath::Clamp(3.0f + Text.ToString().Len() / 14.0f, 5.0f, 20.0f);
}

void UQuestTrackerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (JournalTimeLeft > 0.0f)
	{
		JournalTimeLeft -= InDeltaTime;
		JournalText->SetRenderOpacity(FMath::Clamp(JournalTimeLeft / FadeTime, 0.0f, 1.0f));
		if (JournalTimeLeft <= 0.0f)
		{
			JournalText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

FString UQuestTrackerWidget::GetAllText() const
{
	FString All;
	for (const UTextBlock* Block : { NameText.Get(), ObjectiveText.Get(), JournalText.Get() })
	{
		if (Block && Block->GetVisibility() != ESlateVisibility::Collapsed)
		{
			All += Block->GetText().ToString() + TEXT("\n");
		}
	}
	return All;
}

#undef LOCTEXT_NAMESPACE
