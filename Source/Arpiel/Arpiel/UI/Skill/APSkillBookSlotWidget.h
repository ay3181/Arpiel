#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Input/Reply.h"
#include "APSkillBookSlotWidget.generated.h"
class UImage; class UTextBlock; class UBorder;

DECLARE_MULTICAST_DELEGATE_OneParam(FAPSkillBookSlotSelected, FName);

/** One skill icon in the skill book. Right-click registers an unlocked skill into the first compatible empty HUD slot. */
UCLASS(Abstract)
class ARPIEL_API UAPSkillBookSlotWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	FAPSkillBookSlotSelected OnSkillSelected;
	UFUNCTION(BlueprintCallable, Category = "Skill Book") void SetSkillId(FName InSkillId);
	UFUNCTION(BlueprintCallable, Category = "Skill Book") void Refresh();
	/** Tooltip WBP can call these after the mouse enters this slot. The slot deliberately creates no tooltip UI itself. */
	UFUNCTION(BlueprintPure, Category = "Skill Book") FName GetSkillId() const { return SkillId; }
	UFUNCTION(BlueprintPure, Category = "Skill Book") bool GetCurrentSkillData(FAPSkillDataRow& OutSkill) const;
	UFUNCTION(BlueprintPure, Category = "Skill Book") bool IsCurrentSkillUnlocked() const;
protected:
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> SkillIcon;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SkillNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RequiredLevelText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> LockOverlay;
private:
	FName SkillId;
};
