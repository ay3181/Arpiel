// Shop window base. List Shop->Entries in OnShopOpened (GetEntryItem / GetEntryPrice), call Buy/Sell.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Types/SlateEnums.h"
#include "APShopWidget.generated.h"

class AAPShopNPC;
class UButton;
class UComboBoxString;
class USpinBox;
class UTextBlock;
class UImage;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPShopWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void SetShop(AAPShopNPC* InShop);
	UFUNCTION(BlueprintPure, Category = "Shop") AAPShopNPC* GetShop() const { return Shop.Get(); }
	UFUNCTION(BlueprintCallable, Category = "Shop") void Buy(int32 EntryIndex, int32 Count = 1);
	UFUNCTION(BlueprintCallable, Category = "Shop") void Sell(EAPItemCategory Category, int32 SlotIndex, int32 Count = 1);
	UFUNCTION(BlueprintCallable, Category = "Shop") void CloseShop();

	UFUNCTION(BlueprintImplementableEvent, Category = "Shop") void OnShopOpened(AAPShopNPC* InShop);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UComboBoxString> ItemComboBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UComboBoxString> SellItemComboBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USpinBox> QuantityInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> BuyButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SellButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ItemNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DescriptionText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PriceText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GoldText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> ItemImage;

private:
	void RebuildItems();
	void RefreshSelectedItem();
	UFUNCTION() void HandleItemSelected(FString Item, ESelectInfo::Type SelectionType);
	UFUNCTION() void HandleBuy();
	UFUNCTION() void HandleSell();
	TArray<TPair<EAPItemCategory, int32>> SellSlots;
	int32 SelectedEntry = INDEX_NONE;
	float RefreshElapsed = 0.0f;
	UFUNCTION() void HandleCloseClicked() { CloseShop(); }
	TWeakObjectPtr<AAPShopNPC> Shop;
};
