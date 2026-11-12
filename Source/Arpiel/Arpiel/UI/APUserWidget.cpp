#include "Arpiel/UI/APUserWidget.h"

#include "Engine/GameInstance.h"
#include "Arpiel/UI/APUIManagerSubsystem.h"

void UAPUserWidget::OnPushed_Implementation()
{
}

void UAPUserWidget::OnPopRequested_Implementation()
{
	CompletePop();
}

void UAPUserWidget::OnPopped_Implementation()
{
}

bool UAPUserWidget::CompletePop()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!IsValid(GameInstance))
	{
		return false;
	}

	UAPUIManagerSubsystem* UIManagerSubsystem = GameInstance->GetSubsystem<UAPUIManagerSubsystem>();
	return IsValid(UIManagerSubsystem) && UIManagerSubsystem->CompletePopWidget(this);
}
