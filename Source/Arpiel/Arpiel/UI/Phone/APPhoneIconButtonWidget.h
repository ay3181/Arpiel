#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APPhoneIconButtonWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_OneParam(FAPPhoneIconClicked, int32);

/** Reusable app icon used by the in-game phone. */
UCLASS()
class ARPIEL_API UAPPhoneIconButtonWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void Setup(int32 InIndex, UTexture2D* Icon, const FText& Label);
	FAPPhoneIconClicked OnPhoneIconClicked;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AppButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> AppIcon;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> AppLabel;

private:
	UFUNCTION() void HandleClicked();
	int32 AppIndex = INDEX_NONE;
};
