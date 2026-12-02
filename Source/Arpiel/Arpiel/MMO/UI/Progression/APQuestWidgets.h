// Quest UI bases: the quest log (J/L key) and the NPC quest dialog (accept / turn in).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Progression/APQuestTypes.h"
#include "Types/SlateEnums.h"
#include "APQuestWidgets.generated.h"

class UAPQuestComponent;
class APNPCBase;
class UButton;
class UPanelWidget;
class UTextBlock;
class UWidget;
class UAPQuestDetailWidget;
class UAPQuestListEntryWidget;
class UComboBoxString;

/** Quest log tabs: 전체 / 진행 가능 / 진행 중 / 진행 완료. */
UENUM(BlueprintType)
enum class EAPQuestLogTab : uint8
{
	All        UMETA(DisplayName = "전체"),
	Available  UMETA(DisplayName = "진행 가능"),
	InProgress UMETA(DisplayName = "진행 중"),
	Completed  UMETA(DisplayName = "진행 완료")
};

UENUM(BlueprintType)
enum class EAPQuestState : uint8
{
	Available  UMETA(DisplayName = "진행 가능"),
	InProgress UMETA(DisplayName = "진행 중"),
	ReadyToTurnIn UMETA(DisplayName = "완료 가능"),
	Completed  UMETA(DisplayName = "진행 완료"),
	Unavailable UMETA(DisplayName = "조건 미달")
};

/**
 * Quest log window (J/L key). Tab buttons on top, a ScrollBox (QuestListPanel) of quest-name rows below.
 * Left click on a row shows the detail panel on the right (QuestDetail, collapsed until a quest is selected).
 */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestLogWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Quest") UAPQuestComponent* GetQuestComponent() const;
	UFUNCTION(BlueprintCallable, Category = "Quest") void AbandonQuest(FName QuestId);
	/** "처치: 슬라임 (3/10)" lines for one quest. */
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FText> GetObjectiveLines(FName QuestId) const;

	UFUNCTION(BlueprintCallable, Category = "Quest") void SetTab(EAPQuestLogTab NewTab);
	UFUNCTION(BlueprintPure, Category = "Quest") EAPQuestLogTab GetTab() const { return Tab; }
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetQuestsForTab(EAPQuestLogTab InTab) const;
	UFUNCTION(BlueprintPure, Category = "Quest") EAPQuestState GetQuestState(FName QuestId) const;
	/** Shows the detail panel for QuestId (None hides it). */
	UFUNCTION(BlueprintCallable, Category = "Quest") void SelectQuest(FName QuestId);
	UFUNCTION(BlueprintPure, Category = "Quest") FName GetSelectedQuest() const { return SelectedQuest; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnQuestLogRefreshed(const TArray<FAPQuestProgress>& ActiveQuests);
	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnQuestListBuilt(EAPQuestLogTab InTab, const TArray<FName>& QuestIds);
	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnQuestSelected(FName QuestId);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AllTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AvailableTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> InProgressTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CompletedTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> QuestListPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> EmptyText;
	/** Right-side detail panel (WBP_QuestDetail placed in the window). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPQuestDetailWidget> QuestDetail;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest") TSubclassOf<UAPQuestListEntryWidget> QuestEntryClass;
	/** Untick to drop the "진행 완료" tab (its button is collapsed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest") bool bShowCompletedTab = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest") EAPQuestLogTab DefaultTab = EAPQuestLogTab::InProgress;

private:
	UFUNCTION() void HandleQuestLogChanged();
	void RebuildList();
	UFUNCTION() void HandleAllTab() { SetTab(EAPQuestLogTab::All); }
	UFUNCTION() void HandleAvailableTab() { SetTab(EAPQuestLogTab::Available); }
	UFUNCTION() void HandleInProgressTab() { SetTab(EAPQuestLogTab::InProgress); }
	UFUNCTION() void HandleCompletedTab() { SetTab(EAPQuestLogTab::Completed); }
	UFUNCTION() void HandleClose() { CloseWindow(); }
	EAPQuestLogTab Tab = EAPQuestLogTab::InProgress;
	FName SelectedQuest;
};

/** One quest-name row of the quest log. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestListEntryWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void SetQuest(FName InQuestId, EAPQuestState InState, UAPQuestLogWidget* InOwnerLog);
	UFUNCTION(BlueprintPure, Category = "Quest") FName GetQuestId() const { return QuestId; }
	UFUNCTION(BlueprintCallable, Category = "Quest") void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnQuestEntrySet(FName InQuestId, const FText& Title, EAPQuestState InState);
	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnSelectionChanged(bool bInSelected);

protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> TitleButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TitleText;
	/** "진행 중" / "완료 가능" ... */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> StateText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> SelectedHighlight;

private:
	UFUNCTION() void HandleClicked();
	FName QuestId;
	TWeakObjectPtr<UAPQuestLogWidget> OwnerLog;
};

/** Quest detail: 퀘스트명 / 스토리 설명 / 완료 조건 / 포기 (or 수락 for quests without an NPC giver). */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestDetailWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quest") void SetQuest(FName InQuestId);
	UFUNCTION(BlueprintPure, Category = "Quest") FName GetQuestId() const { return QuestId; }
	UFUNCTION(BlueprintCallable, Category = "Quest") void AbandonQuest();
	UFUNCTION(BlueprintCallable, Category = "Quest") void AcceptQuest();
	/** Re-reads progress (called by the log when it changes). */
	UFUNCTION(BlueprintCallable, Category = "Quest") void RefreshDetail();

	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnQuestDetailRefreshed(FName InQuestId, const FAPQuestRow& Quest, EAPQuestState State);

protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TitleText;
	/** Story / description. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> StoryText;
	/** Completion conditions with progress ("처치: 당근 (3/10)"). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ObjectiveText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RewardText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> StateText;
	/** "퀘스트 포기" - visible for active quests. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AbandonButton;
	/** "수락" - visible for available quests that need no NPC. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AcceptButton;

private:
	UAPQuestComponent* GetQuestComponent() const;
	UFUNCTION() void HandleAbandon() { AbandonQuest(); }
	UFUNCTION() void HandleAccept() { AcceptQuest(); }
	FName QuestId;
};

/** Opened from an NPC's dialogue Blueprint: shows what this NPC offers / accepts. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestDialogWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quest") void SetNpc(APNPCBase* InNpc);
	UFUNCTION(BlueprintPure, Category = "Quest") APNPCBase* GetNpc() const { return Npc.Get(); }
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetAvailableQuests() const;
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetTurnInQuests() const;
	UFUNCTION(BlueprintCallable, Category = "Quest") void AcceptQuest(FName QuestId);
	UFUNCTION(BlueprintCallable, Category = "Quest") void TurnInQuest(FName QuestId);

	/** Rebuild the lists here (also fires when the quest log changes while open). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnQuestDialogRefreshed(const TArray<FName>& AvailableQuests, const TArray<FName>& TurnInQuests);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	/** NPC quests, with turn-in quests first. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UComboBoxString> QuestComboBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> StoryText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> EmptyText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AcceptButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> TurnInButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;

private:
	UFUNCTION() void HandleSelection(FString Item, ESelectInfo::Type SelectionType);
	UFUNCTION() void HandleAccept() { AcceptQuest(SelectedQuest); }
	UFUNCTION() void HandleTurnIn() { TurnInQuest(SelectedQuest); }
	UFUNCTION() void HandleClose() { CloseWindow(); }
	void RefreshSelection();
	TArray<FName> ListedQuests;
	FName SelectedQuest;
	bool bRefreshing = false;
	UAPQuestComponent* GetQuestComponent() const;
	UFUNCTION() void Refresh();
	TWeakObjectPtr<APNPCBase> Npc;
};
