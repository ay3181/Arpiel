#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Arpiel/UI/Story/APStoryDialogueData.h"
#include "APStoryDialogueController.generated.h"

class UAPStoryDialogueWidget;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPStorySceneEvent, FName, SceneId);

/**
 * Reusable story-sequence player. Place a Blueprint derived from this actor in a
 * level (or have an NPC/trigger own one), choose the tables, then call StartStory.
 */
UCLASS(Blueprintable)
class ARPIEL_API AAPStoryDialogueController : public AActor
{
	GENERATED_BODY()

public:
	AAPStoryDialogueController();

	/** Starts every row whose SceneId matches InSceneId, ordered by Order. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	bool StartStory(FName InSceneId);

	/** Shows the next row. Normally called by WBP_StoryDialogue's Next button. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	bool AdvanceStory();

	/** Ends the active sequence and closes its dialogue widget. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void CancelStory();

	UFUNCTION(BlueprintPure, Category = "Story Dialogue")
	bool IsStoryPlaying() const { return bIsStoryPlaying; }

	/** The full-screen dialogue widget (normally WBP_StoryDialogue). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	TSubclassOf<UAPStoryDialogueWidget> DialogueWidgetClass;

	/** Data table containing FAPStoryDialogueRow rows, such as DT_StoryLines_Miyu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	TObjectPtr<UDataTable> StoryDialogueTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	TObjectPtr<UDataTable> CharacterTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	FName PlayerCharacterId = TEXT("Player");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	int32 StoryZOrder = 10;

	UPROPERTY(BlueprintAssignable, Category = "Story Dialogue|Events")
	FAPStorySceneEvent OnStoryStarted;

	UPROPERTY(BlueprintAssignable, Category = "Story Dialogue|Events")
	FAPStorySceneEvent OnStoryFinished;

	UPROPERTY(BlueprintAssignable, Category = "Story Dialogue|Events")
	FAPStorySceneEvent OnStoryCancelled;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleAdvanceRequested();

	UFUNCTION()
	void HandleChoiceSelected(int32 ChoiceIndex);

	UFUNCTION()
	void HandleDialogueClosed();

	int32 FindActiveRowIndex(FName RowName) const;
	void AddChoiceIfValid(const FText& ChoiceText, FName TargetRowName, TArray<FText>& OutChoiceTexts, TArray<FName>& OutChoiceTargets) const;

	void ClearActiveStory();
	void FinishStory();

	TArray<const FAPStoryDialogueRow*> ActiveRows;
	TObjectPtr<UAPStoryDialogueWidget> ActiveWidget;
	FAPStoryDialogueRuntimeState RuntimeState;
	FName ActiveSceneId;
	TArray<FName> ActiveChoiceTargets;
	int32 NextRowIndex = 0;
	bool bIsStoryPlaying = false;
};
