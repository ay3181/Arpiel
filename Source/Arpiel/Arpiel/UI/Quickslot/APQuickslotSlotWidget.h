#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Input/Reply.h"
#include "APQuickslotSlotWidget.generated.h"

class UAPQuickslotComponent;
class UImage;
class UProgressBar;
class UTextBlock;

/** One HUD quickslot. Bind ItemIcon, QuantityText, KeyText and CooldownText in WBP_QuickslotSlot. Right-click clears the registration. */
UCLASS(Abstract)
class ARPIEL_API UAPQuickslotSlotWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Quickslot") void SetQuickslot(UAPQuickslotComponent* InQuickslots, int32 InQuickslotIndex);
	UFUNCTION(BlueprintCallable, Category = "Quickslot") void Refresh();
	/** Icon opacity while the registered item has none left in the inventory. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style") float EmptyItemIconOpacity = 0.35f;
protected:
	/** Captures right-click before an inner button consumes it. */
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> ItemIcon;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> QuantityText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> KeyText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CooldownText;
	/** A navy, semi-transparent overlay. Its percent is RemainingCooldown / TotalCooldown. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> CooldownProgressBar;
private:
	TWeakObjectPtr<UAPQuickslotComponent> Quickslots;
	int32 QuickslotIndex = INDEX_NONE;
};
