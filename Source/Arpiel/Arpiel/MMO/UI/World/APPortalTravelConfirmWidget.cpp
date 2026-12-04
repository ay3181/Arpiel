#include "Arpiel/MMO/UI/World/APPortalTravelConfirmWidget.h"

#include "Arpiel/Controller/APPlayerController.h"
#include "Components/Button.h"

void UAPPortalTravelConfirmWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (YesButton) YesButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleYesClicked);
	if (NoButton) NoButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleNoClicked);
}

void UAPPortalTravelConfirmWidget::HandleYesClicked()
{
	if (AAPPlayerController* PlayerController = Cast<AAPPlayerController>(GetOwningPlayer()))
	{
		PlayerController->ConfirmPortalTravel();
		PlayerController->ClosePortalPopup();
	}
}

void UAPPortalTravelConfirmWidget::HandleNoClicked()
{
	if (AAPPlayerController* PlayerController = Cast<AAPPlayerController>(GetOwningPlayer()))
	{
		PlayerController->ClosePortalPopup();
	}
}
