// Trade window base. Render both offers in OnTradeRefreshed; drag inventory items in with AddItem.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Economy/APTradeComponent.h"
#include "Types/SlateEnums.h"
#include "APTradeWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UComboBoxString;
class USpinBox;
class UPanelWidget;
class UAPItemIconWidget;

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
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> LockButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ConfirmButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CancelButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> GoldInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SetGoldButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PartnerNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PartnerGoldText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MyStatusText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PartnerStatusText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ErrorText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UComboBoxString> InventoryComboBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USpinBox> QuantityInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AddItemButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UComboBoxString> MyOfferComboBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RemoveItemButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> MyItemPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> PartnerItemPanel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade") TSubclassOf<UAPItemIconWidget> ItemWidgetClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade", meta = (ClampMin = "1")) int32 ItemColumns = 4;

private:
	UFUNCTION() void HandleSetGold();
	UFUNCTION() void HandleGoldCommitted(const FText& Text, ETextCommit::Type Method);
	UFUNCTION() void HandleAddItem();
	UFUNCTION() void HandleRemoveItem();
	void FillOffer(UPanelWidget* Panel, const FAPTradeOffer& Offer);
	TArray<TPair<EAPItemCategory, int32>> InventorySlots;
	float RefreshElapsed = 0.0f;
	UAPTradeComponent* GetTradeComponent() const;
	UFUNCTION() void HandleLockClicked() { ToggleLock(); }
	UFUNCTION() void HandleConfirmClicked() { Confirm(); }
	UFUNCTION() void HandleCancelClicked() { Cancel(); }
	FAPTradeView CurrentView;
};
