#pragma once
#include "CoreMinimal.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APInventoryWidget.generated.h"
class UAPInventoryGridWidget; class UAPInventoryTabWidget;
UCLASS(Abstract)
class ARPIEL_API UAPInventoryWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="Inventory") void SetActiveCategory(EAPItemCategory NewCategory);
protected:
	virtual void NativeConstruct() override;
	virtual void OnPushed_Implementation() override;
	UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UAPInventoryGridWidget> InventoryGrid;
	UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UAPInventoryTabWidget> EquipmentTab;
	UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UAPInventoryTabWidget> ConsumableTab;
	UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UAPInventoryTabWidget> MaterialTab;
	UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UAPInventoryTabWidget> GrowthTab;
	UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UAPInventoryTabWidget> QuestTab;
	UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UAPInventoryTabWidget> MiscellaneousTab;
private:
	void BindInventory(); void UpdateTabs(); void HandleTabSelected(EAPItemCategory Category);
	EAPItemCategory ActiveCategory = EAPItemCategory::Equipment;
};
