#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Input/Reply.h"
#include "APSkillQuickslotSlotWidget.generated.h"

class UAPSkillQuickslotComponent;
class UImage;
class UProgressBar;
class UTextBlock;

/** One normal or ultimate skill quickslot. The ultimate gauge is displayed by the parent quickslot widget. */
UCLASS(Abstract)
class ARPIEL_API UAPSkillQuickslotSlotWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") void SetSkillQuickslots(UAPSkillQuickslotComponent* InQuickslots, int32 InSlotIndex, bool bInUltimateSlot = false);
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") void Refresh();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Quickslot") FText KeyLabel;
protected:
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> SkillIcon;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> KeyText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CooldownText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> CooldownProgressBar;
	/** Legacy G-slot gauge; hidden because the parent widget now displays the gauge. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> UltimateGaugeProgressBar;
private:
	TWeakObjectPtr<UAPSkillQuickslotComponent> Quickslots;
	int32 SlotIndex = INDEX_NONE;
	bool bUltimateSlot = false;
};
