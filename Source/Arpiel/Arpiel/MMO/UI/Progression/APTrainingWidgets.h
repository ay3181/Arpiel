// Training-ground UI. The generic dungeon bases do the work (see APDungeonWidgets.h);
// these subclasses only add training-specific fields so WBPs can target "training" directly.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/MMO/UI/Dungeon/APDungeonWidgets.h"
#include "APTrainingWidgets.generated.h"

class AAPTrainingDirector;
class UTextBlock;

/** Entry window for the training NPC (difficulty / remaining daily entries / party check / enter). */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPTrainingEntryWidget : public UAPDungeonEntryWidget
{
	GENERATED_BODY()
};

/** Training HUD: adds the round counter and the remaining enemies. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPTrainingHUDWidget : public UAPInstanceHUDWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Training") AAPTrainingDirector* GetTrainingDirector() const;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	/** "ROUND 1 / 3" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RoundText;
	/** Enemies left in this round. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RemainingText;
};
