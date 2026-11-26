// Shop window base. List Shop->Entries in OnShopOpened (GetEntryItem / GetEntryPrice), call Buy/Sell.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APShopWidget.generated.h"

class AAPShopNPC;
class UButton;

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

private:
	UFUNCTION() void HandleCloseClicked() { CloseShop(); }
	TWeakObjectPtr<AAPShopNPC> Shop;
};
