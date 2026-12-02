#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APQuickslotWidget.generated.h"
class UAPQuickslotComponent;
class UAPQuickslotSlotWidget;

/** Four-slot HUD container. Add four UAPQuickslotSlotWidget children named Slot1 through Slot4. */
UCLASS(Abstract)
class ARPIEL_API UAPQuickslotWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Quickslot") void SetQuickslotComponent(UAPQuickslotComponent* InQuickslots);
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPQuickslotSlotWidget> Slot1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPQuickslotSlotWidget> Slot2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPQuickslotSlotWidget> Slot3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPQuickslotSlotWidget> Slot4;
private:
	TWeakObjectPtr<UAPQuickslotComponent> Quickslots;
	void RefreshSlots();
};
