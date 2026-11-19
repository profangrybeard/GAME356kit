// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableBase.h"
#include "InteractableReadable.generated.h"

/**
 * An interactable readable object (note, book, sign, plaque, etc.)
 * for environmental storytelling.
 *
 * Students: Place in world, type Title and BodyText in Details panel.
 * Implement OnReadableOpened in a Blueprint child to display text in UI.
 * A ready-made widget Blueprint is provided in _Kit/Blueprints/UI/.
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
	UTexture2D* Illustration;

	// ============================================
	// BEHAVIOR
	// ============================================

	/** Is this readable currently being displayed? */
	UPROPERTY(BlueprintReadOnly, Category = "Readable|State")
	bool bIsBeingRead = false;

	/** Should player movement be disabled while reading? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Readable|Config")
	bool bDisableMovementWhileReading = false;

	/** Interaction prompt when not yet reading */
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
	 * Called when the readable is opened. Implement in Blueprint to show UI with the text.
	 * A ready-made widget is provided in _Kit/Blueprints/UI/.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Readable|Events")
	void OnReadableOpened(const FText& InTitle, const FText& InBodyText, UTexture2D* InIllustration);

	/** Called when the readable is closed. Implement in Blueprint to hide the UI. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Readable|Events")
	void OnReadableClosed();

protected:
	virtual void OnInteract_Implementation(AActor* InteractingActor) override;

private:
	UPROPERTY()
	TWeakObjectPtr<AActor> CurrentReader;
};
