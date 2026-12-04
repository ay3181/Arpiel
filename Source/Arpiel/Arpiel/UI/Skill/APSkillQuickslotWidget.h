#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APSkillQuickslotWidget.generated.h"
class UAPSkillQuickslotComponent;
class UAPSkillQuickslotSlotWidget;
class UProgressBar;

/** HUD container. Add children named SlotA, SlotS, SlotD, SlotF, SlotQ, SlotW, SlotE, SlotR and UltimateSlot (or SlotG). */
UCLASS(Abstract)
class ARPIEL_API UAPSkillQuickslotWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") void SetSkillQuickslotComponent(UAPSkillQuickslotComponent* InQuickslots);
protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotA;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotS;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotD;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotF;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotQ;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotW;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotE;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotR;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> UltimateSlot;
	/** Same as UltimateSlot (WBP_SkillQuickslot names it SlotG). Either name works. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotG;
	/** Ultimate gauge bar beside the G slot in WBP_SkillQuickslot. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> UltimateProgressBar;
private:
	TWeakObjectPtr<UAPSkillQuickslotComponent> Quickslots;
	FDataTableRowHandle UltimateGaugeCharacterRow;
	bool bHasUltimateGaugeCharacterRow = false;
	void RefreshSlots();
	void RefreshUltimateProgress();
	void RefreshUltimateGaugeImage();
};
