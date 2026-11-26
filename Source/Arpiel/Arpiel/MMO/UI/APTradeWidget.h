// Trade window base. Render both offers in OnTradeRefreshed; drag inventory items in with AddItem.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/APTradeComponent.h"
#include "APTradeWidget.generated.h"

class UButton;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPTradeWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Called by the controller whenever the replicated trade view changes. */
	void RefreshTrade(const FAPTradeView& View);

	UFUNCTION(BlueprintCallable, Category = "Trade") void AddItem(EAPItemCategory Category, int32 SlotIndex, int32 Quantity = 1);
	UFUNCTION(BlueprintCallable, Category = "Trade") void RemoveItem(int32 EntryIndex);
	UFUNCTION(BlueprintCallable, Category = "Trade") void SetGold(int32 Gold);
	UFUNCTION(BlueprintCallable, Category = "Trade") void ToggleLock();
	UFUNCTION(BlueprintCallable, Category = "Trade") void Confirm();
	UFUNCTION(BlueprintCallable, Category = "Trade") void Cancel();
	UFUNCTION(BlueprintPure, Category = "Trade") FAPTradeView GetView() const { return CurrentView; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Trade") void OnTradeRefreshed(const FAPTradeView& View);

protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> LockButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ConfirmButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CancelButton;

private:
	UAPTradeComponent* GetTradeComponent() const;
	UFUNCTION() void HandleLockClicked() { ToggleLock(); }
	UFUNCTION() void HandleConfirmClicked() { Confirm(); }
	UFUNCTION() void HandleCancelClicked() { Cancel(); }
	FAPTradeView CurrentView;
};
