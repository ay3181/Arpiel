// One item icon (drop list grid, dungeon result rewards ...). Tooltip = item name.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APItemIconWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPItemIconWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Count <= 1 hides CountText. */
	UFUNCTION(BlueprintCallable, Category = "Item Icon") void SetItemRow(const FDataTableRowHandle& InItemRow, int32 InCount = 1);
	UFUNCTION(BlueprintCallable, Category = "Item Icon") void SetItemSlot(const FAPItemSlot& InSlot);
	UFUNCTION(BlueprintCallable, Category = "Item Icon") void ClearItem();

	UFUNCTION(BlueprintPure, Category = "Item Icon") FText GetItemName() const { return ItemName; }
	UFUNCTION(BlueprintPure, Category = "Item Icon") UTexture2D* GetItemIcon() const { return ItemIcon; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Item Icon") void OnItemChanged(UTexture2D* Icon, const FText& Name, int32 Count);

protected:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> IconImage;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;

	/** Show the item name as the hover tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Icon") bool bNameTooltip = true;

private:
	void Apply(int32 Count);
	UPROPERTY(Transient) TObjectPtr<UTexture2D> ItemIcon;
	FText ItemName;
};
