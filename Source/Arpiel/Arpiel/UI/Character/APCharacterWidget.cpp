#include "Arpiel/UI/Character/APCharacterWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/UI/Equipment/APEquipmentWidget.h"

void UAPCharacterWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshCharacter();
}

void UAPCharacterWidget::NativeDestruct()
{
	Super::NativeDestruct();
}

void UAPCharacterWidget::OnPushed_Implementation()
{
	RefreshCharacter();
}

void UAPCharacterWidget::RefreshCharacter()
{
	RefreshEquipment();
}

void UAPCharacterWidget::RefreshEquipment()
{
	if (EquipmentWidget)
	{
		if (AAPPlayerState* PlayerState = GetOwningPlayerState<AAPPlayerState>()) EquipmentWidget->SetEquipmentComponent(PlayerState->GetEquipment());
	}
}
