// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "UI/TextPanelWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"

#define LOCTEXT_NAMESPACE "GAME356TextPanel"

namespace
{
	const FLinearColor PanelColor(0.012f, 0.010f, 0.009f, 0.94f);
	const FLinearColor EdgeColor(0.45f, 0.30f, 0.12f, 1.0f);
	const FLinearColor TitleColor(0.90f, 0.62f, 0.25f, 1.0f);
	const FLinearColor BodyColor(0.88f, 0.86f, 0.82f, 1.0f);
	const FLinearColor HintColor(0.50f, 0.48f, 0.45f, 1.0f);

	constexpr float TextWidth = 820.0f;
	constexpr float PictureSize = 260.0f;

	UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, float Size, const FLinearColor& Color, bool bBold = false)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = Size;
		Font.TypefaceFontName = bBold ? TEXT("Bold") : TEXT("Regular");
		Block->SetFont(Font);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetText(Text);
		// A fixed wrap width: automatic wrapping needs to know its width first, and gets it a frame late
		Block->SetWrapTextAt(TextWidth);
		return Block;
	}

	FButtonStyle MakeButtonStyle()
	{
		const FSlateRoundedBoxBrush Normal(FLinearColor(0.045f, 0.038f, 0.032f, 1.0f), 6.0f);
		const FSlateRoundedBoxBrush Hovered(FLinearColor(0.16f, 0.10f, 0.04f, 1.0f), 6.0f, EdgeColor, 1.5f);
		const FSlateRoundedBoxBrush Pressed(FLinearColor(0.28f, 0.17f, 0.06f, 1.0f), 6.0f, EdgeColor, 1.5f);
		return FButtonStyle().SetNormal(Normal).SetHovered(Hovered).SetPressed(Pressed)
			.SetNormalPadding(FMargin(0.0f)).SetPressedPadding(FMargin(0.0f));
	}
}

void UTextPanelButton::HandleClicked()
{
	if (OnPicked)
	{
		OnPicked(ChoiceIndex);
	}
}

void UTextPanelWidget::Build(const FTextPanelContent& Content)
{
	bTakesInput = Content.bTakesInput;
	bHasChoices = Content.Choices.Num() > 0;
	SetIsFocusable(bTakesInput);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	auto AddRow = [Column](UWidget* Row, float Below)
	{
		UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, Below));
	};

	if (!Content.Title.IsEmpty())
	{
		AddRow(MakeText(WidgetTree, Content.Title, 26.0f, TitleColor, true), 14.0f);
	}
	if (!Content.Body.IsEmpty())
	{
		AddRow(MakeText(WidgetTree, Content.Body, 20.0f, BodyColor), 22.0f);
	}

	if (bTakesInput)
	{
		const FButtonStyle Style = MakeButtonStyle();
		for (int32 i = 0; i < FMath::Max(1, Content.Choices.Num()); ++i)
		{
			const FText Label = !bHasChoices ? LOCTEXT("Continue", "Continue")
				: i < 9 ? FText::Format(LOCTEXT("NumberedChoice", "{0}.  {1}"), FText::AsNumber(i + 1), Content.Choices[i])
				: Content.Choices[i];

			UTextPanelButton* Button = WidgetTree->ConstructWidget<UTextPanelButton>();
			Button->SetStyle(Style);
			Button->ChoiceIndex = bHasChoices ? i : INDEX_NONE;
			Button->OnPicked = [this](int32 Index) { Pick(Index); };
			Button->OnClicked.AddDynamic(Button, &UTextPanelButton::HandleClicked);
			UButtonSlot* LabelSlot = Cast<UButtonSlot>(Button->AddChild(MakeText(WidgetTree, Label, 19.0f, BodyColor)));
			LabelSlot->SetPadding(FMargin(18.0f, 10.0f));
			LabelSlot->SetHorizontalAlignment(HAlign_Left);
			Buttons.Add(Button);
			AddRow(Button, 8.0f);
		}
	}

	AddRow(MakeText(WidgetTree,
		!bTakesInput ? LOCTEXT("CloseHint", "Press E to close")
		: !bHasChoices ? LOCTEXT("ContinueHint", "Press E to continue")
		: LOCTEXT("ChoiceHint", "Click a choice or press its number. Press E to leave."),
		14.0f, HintColor), 0.0f);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (Content.Picture)
	{
		UImage* Picture = WidgetTree->ConstructWidget<UImage>();
		Picture->SetBrushFromTexture(Content.Picture);
		UScaleBox* Fit = WidgetTree->ConstructWidget<UScaleBox>();
		Fit->SetStretch(EStretch::ScaleToFit); // keep the picture's shape
		Fit->AddChild(Picture);
		USizeBox* Frame = WidgetTree->ConstructWidget<USizeBox>();
		Frame->SetWidthOverride(PictureSize);
		Frame->SetHeightOverride(PictureSize);
		Frame->AddChild(Fit);
		UHorizontalBoxSlot* PictureSlot = Row->AddChildToHorizontalBox(Frame);
		PictureSlot->SetPadding(FMargin(0.0f, 0.0f, 28.0f, 0.0f));
		PictureSlot->SetVerticalAlignment(VAlign_Top);
	}
	Row->AddChildToHorizontalBox(Column);

	USizeBox* MinWidth = WidgetTree->ConstructWidget<USizeBox>();
	MinWidth->SetMinDesiredWidth(520.0f);
	MinWidth->AddChild(Row);

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrush(FSlateRoundedBoxBrush(PanelColor, 10.0f, EdgeColor, 2.0f));
	Panel->SetPadding(FMargin(36.0f, 28.0f));
	Panel->AddChild(MinWidth);

	// Very long text shrinks to stay on the screen instead of running off it
	UScaleBox* FitScreen = WidgetTree->ConstructWidget<UScaleBox>();
	FitScreen->SetStretch(EStretch::ScaleToFit);
	FitScreen->SetStretchDirection(EStretchDirection::DownOnly);
	FitScreen->AddChild(Panel);

	UBorder* Screen = WidgetTree->ConstructWidget<UBorder>();
	Screen->SetBrushColor(FLinearColor::Transparent);
	Screen->SetPadding(FMargin(60.0f));
	Screen->SetHorizontalAlignment(HAlign_Center);
	Screen->SetVerticalAlignment(bTakesInput ? VAlign_Bottom : VAlign_Center);
	Screen->AddChild(FitScreen);

	WidgetTree->RootWidget = Screen;
	SetVisibility(bTakesInput ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
}

FString UTextPanelWidget::GetAllText() const
{
	FString All;
	WidgetTree->ForEachWidget([&All](UWidget* Widget)
	{
		if (const UTextBlock* Block = Cast<UTextBlock>(Widget))
		{
			All += Block->GetText().ToString() + TEXT("\n");
		}
	});
	return All;
}

void UTextPanelWidget::Pick(int32 ChoiceIndex)
{
	if (OnPicked)
	{
		OnPicked(ChoiceIndex);
	}
}

bool UTextPanelWidget::IsLeaveKey(const FKey& Key)
{
	// The kit's two Interact bindings, plus the usual keys for backing out
	return Key == EKeys::E || Key == EKeys::Gamepad_FaceButton_Left
		|| Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right;
}

int32 UTextPanelWidget::NumberKeyIndex(const FKey& Key)
{
	static const FKey Row[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	static const FKey Pad[] = { EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Row); ++i)
	{
		if (Key == Row[i] || Key == Pad[i])
		{
			return i;
		}
	}
	return INDEX_NONE;
}

FReply UTextPanelWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!bTakesInput)
	{
		return Super::NativeOnKeyDown(Geometry, Event);
	}

	const FKey Key = Event.GetKey();
	if (IsLeaveKey(Key) || NumberKeyIndex(Key) != INDEX_NONE)
	{
		// Act when the key comes up, not now: the game counts a held key's repeats as new presses, so
		// closing on the way down would start the conversation again. Repeats here are the press that
		// opened the panel, still held.
		if (!Event.IsRepeat())
		{
			HeldKey = Key;
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

FReply UTextPanelWidget::NativeOnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (!bTakesInput || Key != HeldKey)
	{
		return Super::NativeOnKeyUp(Geometry, Event);
	}
	HeldKey = FKey();

	const int32 Number = NumberKeyIndex(Key);
	if (IsLeaveKey(Key))
	{
		if (!bHasChoices)
		{
			Pick(INDEX_NONE);
		}
		else if (OnLeave)
		{
			OnLeave();
		}
	}
	else if (Buttons.IsValidIndex(Number))
	{
		Pick(Buttons[Number]->ChoiceIndex);
	}
	return FReply::Handled();
}

FReply UTextPanelWidget::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!bTakesInput)
	{
		return Super::NativeOnMouseButtonDown(Geometry, Event);
	}
	// A click beside the buttons must not take the keyboard away from the panel
	return FReply::Handled().SetUserFocus(TakeWidget(), EFocusCause::Mouse);
}

#undef LOCTEXT_NAMESPACE
