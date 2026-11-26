#pragma once
#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APSkillBookWidget.generated.h"
class UAPSkillBookSlotWidget; class UAPSkillBookLevelRowWidget; class UTextBlock; class UScrollBox; class UImage;
/** The skill window. Its ScrollBox receives rows in the form: Required Level | Active | Passive. */
UCLASS(Abstract)
class ARPIEL_API UAPSkillBookWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Skill Book") void RefreshSkills();
protected:
	virtual void NativeConstruct() override;
	virtual void OnPushed_Implementation() override;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill Book") TSubclassOf<UAPSkillBookSlotWidget> SkillSlotWidgetClass;
	/** WBP child with RequiredLevelText, ActiveSkillBox and PassiveSkillBox bindings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill Book") TSubclassOf<UAPSkillBookLevelRowWidget> LevelRowWidgetClass;
	/** Each dynamically-created level row is added directly here. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UScrollBox> SkillScrollBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SkillPointText;
	/** Bind these to the two text blocks in the skill book's upper detail area. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SelectedSkillNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SelectedSkillDescriptionText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> SelectSkillImage;
private:
	void ShowSkillDetails(FName SkillId);
};
