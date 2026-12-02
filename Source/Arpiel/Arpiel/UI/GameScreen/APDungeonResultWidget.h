#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APDungeonResultWidget.generated.h"

class UTextBlock;
class UButton;
class UPanelWidget;
class UAPItemIconWidget;

/** C++ base for the right-side dungeon result WBP. Layout and art belong to the WBP. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPDungeonResultWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Result")
	void SetResult(const FAPDungeonResult& InResult);

	UFUNCTION(BlueprintPure, Category = "Dungeon|Result")
	FAPDungeonResult GetResult() const { return Result; }

	/**
	 * Also callable from a custom WBP button. In an instanced dungeon it leaves the dungeon (back to where you entered);
	 * on old map-based dungeons it travels to TownLevelName (set in the WBP class defaults).
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Result")
	bool ReturnToTown();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon|Result")
	FName TownLevelName = NAME_None;

	/** Called after the optional text fields have been filled; use for animations or custom visuals. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon|Result")
	void OnResultDisplayed(const FAPDungeonResult& InResult);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	/** Optional WBP variables. Use these names to get automatic text population. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ClearTimeText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MonsterCountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DestroyedObjectCountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> HitCountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> IncapacitationCountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GoldEarnedText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ExperienceEarnedText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GradeText;
	/** Instanced dungeons: name / difficulty / "CLEAR" or "FAILED" / clear reward line. Reward items: Result.RewardItems. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DungeonNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DifficultyText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> OutcomeText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ClearRewardText;
	/** Optional button named TownButton. Its click calls ReturnToTown automatically. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> TownButton;
	/** Panel (UniformGridPanel / WrapBox ...) for the reward item icons (Result.RewardItems). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> RewardItemPanel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Result") TSubclassOf<UAPItemIconWidget> RewardItemWidgetClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Result", meta = (ClampMin = "1")) int32 RewardItemColumns = 6;

private:
	UFUNCTION() void HandleTownButtonClicked();
	void RefreshResult();
	UPROPERTY(Transient) FAPDungeonResult Result;
	bool bReturningToTown = false;
};
