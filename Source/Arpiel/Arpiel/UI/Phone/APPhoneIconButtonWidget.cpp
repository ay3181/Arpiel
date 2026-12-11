#include "Arpiel/UI/Phone/APPhoneIconButtonWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UAPPhoneIconButtonWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (AppButton) AppButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
}

void UAPPhoneIconButtonWidget::Setup(const int32 InIndex, UTexture2D* Icon, const FText& Label)
{
	AppIndex = InIndex;
	if (AppIcon && Icon) AppIcon->SetBrushFromTexture(Icon, true);
	if (AppLabel) AppLabel->SetText(Label);
}

void UAPPhoneIconButtonWidget::HandleClicked()
{
	if (AppIndex != INDEX_NONE) OnPhoneIconClicked.Broadcast(AppIndex);
}
