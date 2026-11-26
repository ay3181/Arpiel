// Dungeon UI bases (WBP children design the look):
//   UAPDungeonEntryWidget      - entry window from an NPC / portal: difficulty, requirements, party check, enter
//   UAPDungeonReadyCheckWidget - party members' "accept / decline" popup when the leader enters
//   UAPInstanceHUDWidget       - in-dungeon HUD: name, difficulty, objective, timer, leave
// The result screen reuses UAPDungeonResultWidget (BP_PlayerController > Dungeon Result Widget Class).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/APDungeonTypes.h"
#include "APDungeonWidgets.generated.h"

class AAPInstanceDirector;
class UButton;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPDungeonEntryWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void SetDungeon(FName InDungeonId, AActor* InSource);

	UFUNCTION(BlueprintPure, Category = "Dungeon") FName GetDungeonId() const { return DungeonId; }
	UFUNCTION(BlueprintPure, Category = "Dungeon") AActor* GetSource() const { return Source.Get(); }
	UFUNCTION(BlueprintPure, Category = "Dungeon") bool GetDungeonRow(FAPDungeonRow& OutRow) const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetDifficultyCount() const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") FAPDungeonDifficulty GetDifficulty(int32 Index) const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetSelectedDifficulty() const { return SelectedDifficulty; }
	/** Your entries left today (-1 = unlimited). */
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetRemainingEntries() const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetDailyLimit() const;
	/** You + party members for the selected difficulty (level, alive, not in another dungeon...). */
	UFUNCTION(BlueprintPure, Category = "Dungeon") TArray<FAPDungeonEntrantStatus> GetEntrantStatuses() const;
	/** False with a reason when the enter button should be disabled (the server checks again). */
	UFUNCTION(BlueprintPure, Category = "Dungeon") bool CanEnter(FString& OutReason) const;

	UFUNCTION(BlueprintCallable, Category = "Dungeon") void SelectDifficulty(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void NextDifficulty() { SelectDifficulty(SelectedDifficulty + 1); }
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void PreviousDifficulty() { SelectDifficulty(SelectedDifficulty - 1); }
	/** Solo: enters. Party leader: starts the party ready check. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void Enter();
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void Close();

	/** Opened, difficulty changed, or party / entries changed. Rebuild lists here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon") void OnDungeonEntryRefreshed();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DungeonNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DescriptionText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DifficultyText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RequirementText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RemainingText;
	/** Multi-line party check ("치유 Lv.12 ✔", "아영 Lv.8 - Lv.10 필요"). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PartyStatusText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> EnterButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> PrevDifficultyButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> NextDifficultyButton;

private:
	void Refresh();
	UFUNCTION() void HandleEnterClicked() { Enter(); }
	UFUNCTION() void HandleCloseClicked() { Close(); }
	UFUNCTION() void HandlePrevClicked() { PreviousDifficulty(); }
	UFUNCTION() void HandleNextClicked() { NextDifficulty(); }

	FName DungeonId;
	TWeakObjectPtr<AActor> Source;
	int32 SelectedDifficulty = 0;
	float RefreshElapsed = 0.0f;
	FDelegateHandle ProfileHandle;
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPDungeonReadyCheckWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void ShowCheck(int32 InCheckId, FName InDungeonId, int32 InDifficulty, const FString& InLeaderName, float Seconds);
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void Respond(bool bAccept);
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetCheckId() const { return CheckId; }
	UFUNCTION(BlueprintPure, Category = "Dungeon") FText GetDungeonName() const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") FText GetDifficultyName() const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") FString GetLeaderName() const { return LeaderName; }
	UFUNCTION(BlueprintPure, Category = "Dungeon") float GetRemainingSeconds() const { return RemainingSeconds; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon") void OnReadyCheckShown(const FText& InDungeonName, const FText& InDifficultyName, const FString& InLeaderName);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MessageText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TimerText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AcceptButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> DeclineButton;

private:
	UFUNCTION() void HandleAccept() { Respond(true); }
	UFUNCTION() void HandleDecline() { Respond(false); }
	int32 CheckId = 0;
	FName DungeonId;
	int32 Difficulty = 0;
	FString LeaderName;
	float RemainingSeconds = 0.0f;
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPInstanceHUDWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Dungeon") AAPInstanceDirector* GetDirector() const;
	/** Leave now (also during the result screen). Leaving mid-run forfeits the result. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void LeaveInstance();

	/** Announcements ("START!", "CLEAR!") - fired when the state changes. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon") void OnInstanceHUDStateChanged(EAPInstanceState NewState);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DungeonNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DifficultyText;
	/** Director's objective line. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ObjectiveText;
	/** Countdown / time limit (hidden when there is none). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TimerText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> LeaveButton;

private:
	UFUNCTION() void HandleLeaveClicked() { LeaveInstance(); }
	bool bHasState = false;
	EAPInstanceState LastState = EAPInstanceState::Waiting;
};
