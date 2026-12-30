// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "InteractableReadable.generated.h"

/**
 * An interactable readable object (note, book, sign, plaque, etc.)
 * for environmental storytelling.
 *
 * Students: place BP_Note, then type Title and Body Text in the Details panel.
 * The text shows on screen by itself. Interact closes it, and so does walking away.
 * Keep it to about a page: very long text shrinks to fit the screen.
 *
 * Environmental storytelling is the highest-weighted rubric item —
 * this class makes it easy to place narrative objects throughout the level.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356))
class GAME356CORE_API AInteractableReadable : public AInteractableBase
{
	GENERATED_BODY()

public:
	AInteractableReadable();

	// ============================================
	// CONTENT
	// ============================================

	/** Title of the readable (shown at top of display) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|Content", meta = (MultiLine = true))
	FText Title;

	/** Body text of the readable */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|Content", meta = (MultiLine = true))
	FText BodyText;

	/** Optional image/illustration to show alongside text */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|Content")
	UTexture2D* Illustration = nullptr;

	// ============================================
	// BEHAVIOR
	// ============================================

	/** Is this readable currently being displayed? */
	UPROPERTY(BlueprintReadOnly, Category = "Readable|State")
	bool bIsBeingRead = false;

	/** Show the text on screen. Untick only if you are making your own UI. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|Config")
	bool bShowBuiltInPanel = true;

	/** The text closes when the player gets this much farther away than where they opened it (0 = never) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|Config", meta = (ClampMin = "0"))
	float WalkAwayDistance = 150.0f;

	/** Should player movement be disabled while reading? If so, taking damage closes the text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|Config")
	bool bDisableMovementWhileReading = false;

	/** Interaction prompt when not yet reading (setting Interaction Prompt does the same) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|UI")
	FText ReadPrompt = FText::FromString("Read");

	/** Interaction prompt while currently reading (to dismiss) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|UI")
	FText ClosePrompt = FText::FromString("Close");

	// ============================================
	// FUNCTIONS
	// ============================================

	/** Open the readable display */
	UFUNCTION(BlueprintCallable, Category = "Readable")
	void OpenReadable(AActor* Reader);

	/** Close the readable display */
	UFUNCTION(BlueprintCallable, Category = "Readable")
	void CloseReadable();

	// ============================================
	// EVENTS
	// ============================================

	/**
	 * Called when the readable is opened. The built-in panel already shows the text; use this for
	 * extras, or for your own UI.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Readable|Events")
	void OnReadableOpened(const FText& InTitle, const FText& InBodyText, UTexture2D* InIllustration);

	/** Called when the readable is closed. Implement in Blueprint to hide the UI. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Readable|Events")
	void OnReadableClosed();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;
};
