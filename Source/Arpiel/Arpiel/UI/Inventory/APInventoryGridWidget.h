#pragma once
#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APInventoryGridWidget.generated.h"
class UAPInventoryComponent; class UAPInventorySlotWidget; class UButton; class UTextBlock; class UUniformGridPanel;
DECLARE_MULTICAST_DELEGATE_TwoParams(FAPOnInventoryGridSlotSelected,EAPItemCategory,int32);
UCLASS(Abstract)
class ARPIEL_API UAPInventoryGridWidget : public UAPUserWidget
{ GENERATED_BODY()
public:
	void SetInventoryComponent(UAPInventoryComponent* InInventory);
	UFUNCTION(BlueprintCallable,Category="Inventory") void SetActiveCategory(EAPItemCategory NewCategory);
	UFUNCTION(BlueprintCallable,Category="Inventory") void RefreshSlots();
	UFUNCTION(BlueprintCallable,Category="Inventory") void PreviousPage();
	UFUNCTION(BlueprintCallable,Category="Inventory") void NextPage();
	FAPOnInventoryGridSlotSelected OnSlotSelected;
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Inventory",meta=(ClampMin="1",ClampMax="12")) int32 SlotColumns=7;
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Inventory",meta=(ClampMin="1")) int32 SlotsPerPage=56;
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Inventory") TSubclassOf<UAPInventorySlotWidget> SlotWidgetClass;
protected: virtual void NativeConstruct() override; virtual void NativeDestruct() override; UPROPERTY(meta=(BindWidget)) TObjectPtr<UUniformGridPanel> SlotGrid; UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UButton> PreviousPageButton; UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UButton> NextPageButton; UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> PageText;
private: void HandleInventoryChanged(); void HandleSlotSelected(EAPItemCategory Category,int32 SlotIndex); void UpdatePagination(); int32 GetPageCount() const; int32 CurrentPage=0; TWeakObjectPtr<UAPInventoryComponent> Inventory; /** Created once, then only their data is updated. */ UPROPERTY(Transient) TArray<TObjectPtr<UAPInventorySlotWidget>> SlotWidgets; void EnsureSlotWidgets(); EAPItemCategory ActiveCategory=EAPItemCategory::Equipment; };
