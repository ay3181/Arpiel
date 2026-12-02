#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APSkillBookLevelRowWidget.generated.h"

class UAPSkillBookSlotWidget;
class UHorizontalBox;
class UTextBlock;

/** One scrollable skill-book row: required level at left, then Active and Passive skill areas. */
UCLASS(Abstract)
class ARPIEL_API UAPSkillBookLevelRowWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Skill Book") void InitializeLevelRow(int32 InRequiredLevel, TSubclassOf<UAPSkillBookSlotWidget> InSkillSlotWidgetClass);
	UFUNCTION(BlueprintCallable, Category = "Skill Book") UAPSkillBookSlotWidget* AddSkill(FName SkillId, bool bPassive);
protected:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RequiredLevelText;
	/** Horizontal Box for all active skills unlocked at this level. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UHorizontalBox> ActiveSkillBox;
	/** Horizontal Box for all passive skills unlocked at this level. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UHorizontalBox> PassiveSkillBox;
private:
	UPROPERTY(Transient) TSubclassOf<UAPSkillBookSlotWidget> SkillSlotWidgetClass;
};
