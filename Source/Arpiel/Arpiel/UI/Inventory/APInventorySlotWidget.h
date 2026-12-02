#pragma once
#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APInventorySlotWidget.generated.h"
class UButton; class UImage; class UTextBlock; class UTexture2D;
DECLARE_MULTICAST_DELEGATE_TwoParams(FAPOnInventorySlotSelected,EAPItemCategory,int32);
UCLASS(Abstract)
class ARPIEL_API UAPInventorySlotWidget : public UAPUserWidget
{ GENERATED_BODY()
public:
	void SetSlotData(EAPItemCategory InCategory,int32 InSlotIndex,const FAPItemSlot& InItemSlot,bool bInAvailable);
	FAPOnInventorySlotSelected OnSlotSelected;
	/** Change these directly in WBP_InventorySlot's Details panel. */
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Style|Slot") FLinearColor AvailableSlotColor=FLinearColor(0.55f,0.62f,0.72f,1.0f);
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Style|Slot") FLinearColor LockedSlotColor=FLinearColor(0.27f,0.29f,0.38f,1.0f);
	/** Assign the locked-slot X texture in the slot WBP's Class Defaults. */
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Style|Slot") TObjectPtr<UTexture2D> LockedSlotTexture;
protected: virtual void NativeConstruct() override; virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override; UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> SlotButton; UPROPERTY(meta=(BindWidget)) TObjectPtr<UImage> ItemIcon; UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> QuantityText; UPROPERTY(meta=(BindWidgetOptional)) TObjectPtr<UImage> LockedSlotImage;
private: UFUNCTION() void HandleClicked(); EAPItemCategory Category=EAPItemCategory::Equipment; int32 SlotIndex=INDEX_NONE; FAPItemSlot ItemSlot; UPROPERTY(BlueprintReadOnly,meta=(AllowPrivateAccess="true")) bool bIsAvailable=false; };
