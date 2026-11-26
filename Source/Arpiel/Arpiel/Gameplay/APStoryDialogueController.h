#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Arpiel/UI/Story/APStoryDialogueData.h"
#include "Arpiel/UI/Story/APMiniDialogueData.h"
#include "Arpiel/UI/Story/APQuestDialogueData.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APStoryDialogueController.generated.h"

class UAPStoryDialogueWidget;
class UDataTable;
class APlayerController;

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

	/** Use this from player-specific triggers so the correct player's class selects the script. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	bool StartStoryForPlayer(FName InSceneId, APlayerController* InPlayerController);

	/** Plays story-table rows in the compact quest or mini widget, sorted by Order. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	bool StartQuestScene(FName InSceneId);

	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	bool StartMiniScene(FName InSceneId);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	TSubclassOf<UAPQuestDialogueWidget> QuestDialogueWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	TSubclassOf<UAPMiniDialogueWidget> MiniDialogueWidgetClass;

	UPROPERTY(BlueprintAssignable, Category = "Story Dialogue|Events")
	FAPStorySceneEvent OnCompactSceneFinished;

	UPROPERTY(BlueprintAssignable, Category = "Story Dialogue|Events")
	FAPStorySceneEvent OnCompactSceneCancelled;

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

	/** Legacy story table. Used for Mage until a class entry is configured. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	TObjectPtr<UDataTable> StoryDialogueTable;

	/** Story rows for each playable class. Configure this on the shared dialogue Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	TMap<EAPCharacterClass, TObjectPtr<UDataTable>> StoryTablesByClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story Dialogue|Setup")
	TObjectPtr<UDataTable> CharacterTable;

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
	bool StartCompactScene(FName InSceneId, bool bQuest);
	void AdvanceCompactScene();
	void ClearCompactScene();
	void CloseCompactScene(bool bFinished);

	UFUNCTION()
	void HandleCompactAdvance();
	UFUNCTION()
	void HandleCompactClosed();

	UPROPERTY(Transient)
	TObjectPtr<UAPQuestDialogueWidget> QuestWidget;
	UPROPERTY(Transient)
	TObjectPtr<UAPMiniDialogueWidget> MiniWidget;
	TArray<const FAPStoryDialogueRow*> CompactRows;
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> ActiveCompactTable;
	FAPQuestDialogueRuntimeState QuestState;
	FAPMiniDialogueRuntimeState MiniState;
	FName CompactSceneId;
	FTimerHandle MiniAdvanceTimer;
	int32 CompactIndex = 0;
	bool bCompactPlaying = false;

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
	bool ResolvePlayerStory(const APlayerController* InPlayerController, UDataTable*& OutTable, FName& OutPlayerCharacterId) const;

	TArray<const FAPStoryDialogueRow*> ActiveRows;
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> ActiveStoryTable;
	TObjectPtr<UAPStoryDialogueWidget> ActiveWidget;
	FAPStoryDialogueRuntimeState RuntimeState;
	FName ActiveSceneId;
	TArray<FName> ActiveChoiceTargets;
	int32 NextRowIndex = 0;
	bool bIsStoryPlaying = false;
};
