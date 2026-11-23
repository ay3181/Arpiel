#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "APSkillQuickslotWidget.generated.h"
class UAPSkillQuickslotComponent;
class UAPSkillQuickslotSlotWidget;

/** HUD container. Add children named SlotA, SlotS, SlotD, SlotF, SlotQ, SlotW, SlotE, SlotR and UltimateSlot. */
UCLASS(Abstract)
class ARPIEL_API UAPSkillQuickslotWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") void SetSkillQuickslotComponent(UAPSkillQuickslotComponent* InQuickslots);
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotA;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotS;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotD;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotF;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotQ;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotW;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotE;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> SlotR;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPSkillQuickslotSlotWidget> UltimateSlot;
private:
	TWeakObjectPtr<UAPSkillQuickslotComponent> Quickslots;
	void RefreshSlots();
};
