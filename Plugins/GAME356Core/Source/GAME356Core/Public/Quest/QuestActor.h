// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuestActor.generated.h"

class AInteractableBase;
class UDialogueComponent;
class UQuestTrackerWidget;

/** One thing that finishes a quest stage. */
USTRUCT(BlueprintType)
struct FQuestFinish
{
	GENERATED_BODY()

	/**
	 * What the player does. The stage finishes when this turns on: a lever is pulled, a key collected, a
	 * note opened, a trigger volume entered, a gate solved. A fight counts when it's won, and a character
	 * when the conversation is finished, not walked out of.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finish")
	AInteractableBase* Interactable = nullptr;

	/** Or: the player gets this flag. Match it to a dialogue choice's Flag To Set, or a key's Key Tag. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finish")
	FName Flag;

	/** Where the quest goes next. Leave empty for the next stage number. Set it where the quest branches, e.g. 30B. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finish")
	FName GoToStage;
};

/** One stage of a quest: what the player is asked to do, and what finishes it. */
USTRUCT(BlueprintType)
struct FQuestStage
{
	GENERATED_BODY()

	/** The stage number: 10, 20, 30. Add a letter where the quest branches: 30A and 30B. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	FName Stage;

	/** What the player has to do. Shown on screen during this stage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage", meta = (MultiLine = true))
	FText Objective;

	/** One or two sentences for the quest journal. Shown for a while when the stage starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage", meta = (MultiLine = true))
	FText JournalEntry;

	/** What finishes this stage. Any one of these is enough. For "all of these", use a Sequence Gate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage")
	TArray<FQuestFinish> FinishedBy;

	/** Turned on when this stage starts: doors open, torches light, fights start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage|When It Starts")
	TArray<AInteractableBase*> TurnOn;

	/** Turned off when this stage starts: doors close, torches go out */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage|When It Starts")
	TArray<AInteractableBase*> TurnOff;

	/** Appear when this stage starts, and are hidden until then */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage|When It Starts")
	TArray<AActor*> Show;

	/** Disappear when this stage starts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage|When It Starts")
	TArray<AActor*> Hide;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnQuestStageStarted, AQuestActor*, Quest, FName, Stage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestCompleted, AQuestActor*, Quest);

/**
 * A quest for one level. Place it anywhere, list its stages in the Details panel, and pick what in the
 * level finishes each one. The current objective shows on screen by itself.
 *
 * To test, open the console during Play and type kit. to see the commands: kit.Stage 30A jumps to a stage.
 */
UCLASS(Blueprintable, ClassGroup=(GAME356), meta=(DisplayName="Quest"))
class GAME356CORE_API AQuestActor : public AActor
{
	GENERATED_BODY()

public:
	AQuestActor();

	// ============================================
	// SETUP
	// ============================================

	/** Shown above the objective */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FText QuestName = FText::FromString("New Quest");

	/** The quest's stages. It starts at the lowest number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest", meta = (TitleProperty = "{Stage}  {Objective}"))
	TArray<FQuestStage> Stages;

	/** Start as soon as the level does. If off, call Start Quest from a Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	bool bStartOnPlay = true;

	/** Show the objective and journal on screen. Turn it off to make your own UI. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	bool bShowTracker = true;

	// ============================================
	// RUNTIME STATE (Read-Only)
	// ============================================

	UPROPERTY(BlueprintReadOnly, Category = "Quest|State")
	FName CurrentStage;

	/** Finished stages, in the order the player did them */
	UPROPERTY(BlueprintReadOnly, Category = "Quest|State")
	TArray<FName> DoneStages;

	/** Every journal entry so far, oldest first */
	UPROPERTY(BlueprintReadOnly, Category = "Quest|State")
	TArray<FText> Journal;

	UPROPERTY(BlueprintReadOnly, Category = "Quest|State")
	bool bIsRunning = false;

	UPROPERTY(BlueprintReadOnly, Category = "Quest|State")
	bool bIsComplete = false;

	// ============================================
	// FUNCTIONS
	// ============================================

	UFUNCTION(BlueprintCallable, Category = "Quest")
	void StartQuest();

	/** Go straight to a stage. Returns false if the quest has no stage with that number. */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool SetStage(FName Stage);

	/** Finish the current stage. Leave Go To Stage empty for the next number. After the last stage, the quest is complete. */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void FinishStage(FName GoToStage);

	/** Start over. What finishes the stages is switched back off; collected keys and won fights stay as they are. */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void ResetQuest();

	UFUNCTION(BlueprintPure, Category = "Quest")
	bool IsStageDone(FName Stage) const { return DoneStages.Contains(Stage); }

	/** The current objective. Empty when the quest isn't running. */
	UFUNCTION(BlueprintPure, Category = "Quest")
	FText GetObjective() const;

	/** Mistakes in the setup, such as a branch to a stage that doesn't exist. Empty when all is well. */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	TArray<FString> FindProblems() const;

	/** A few lines about the quest for testers: its stages, where it is, and any problems */
	FString Describe() const;

	const FQuestStage* FindStage(FName Stage) const;

	UQuestTrackerWidget* GetTracker() const { return Tracker; }

	// ============================================
	// EVENTS
	// ============================================

	UFUNCTION(BlueprintImplementableEvent, Category = "Quest|Events")
	void OnStageStarted(FName Stage);

	UFUNCTION(BlueprintImplementableEvent, Category = "Quest|Events")
	void OnQuestCompleted();

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnQuestStageStarted OnQuestStageStarted;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnQuestCompleted OnQuestFinished;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	TObjectPtr<UQuestTrackerWidget> Tracker;

	FTimerHandle CheckTimer;

	/** Prevents a stage from being finished while another change is still being applied */
	bool bIsChanging = false;

	/** The conversation that was just finished, while its end is being handled */
	TWeakObjectPtr<UDialogueComponent> JustFinishedTalk;

	/**
	 * Whether each Finished By entry was last seen done. A collected key destroys itself and leaves an
	 * empty slot, which would otherwise never count.
	 */
	TArray<TArray<bool>> LastSeenDone;

	void Prepare();
	void CheckStage();
	void Complete();
	void StartStage(const FQuestStage& Stage);
	bool IsDone(const FQuestFinish& Finish) const;
	bool PlayerHasFlag(FName Flag) const;
	void RememberInputs();
	void UpdateTracker(const FText& NewEntry);

	/** The stage that follows by number. OutAmbiguous: there was more than one to choose from. */
	FName NextStage(FName After, bool* OutAmbiguous = nullptr) const;
	FName FirstStage() const;

	static bool ParseStage(FName Stage, int32& OutNumber, FString& OutLetter);
	static void SetShown(AActor* Actor, bool bShown);

	UFUNCTION()
	void OnInputChanged(bool bNewActive) { CheckStage(); }

	UFUNCTION()
	void OnTalkEnded(UDialogueComponent* DialogueComp);
};
