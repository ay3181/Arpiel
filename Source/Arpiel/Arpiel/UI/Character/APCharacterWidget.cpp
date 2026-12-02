#include "Arpiel/UI/Character/APCharacterWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/UI/Equipment/APEquipmentWidget.h"
#include "Arpiel/UI/Character/APCharacterProfileWidget.h"
#include "Arpiel/UI/Character/APCharacterStatsWidget.h"
#include "Blueprint/WidgetTree.h"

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
	if (!EquipmentWidget) return;
	if (AAPPlayerState* Viewed = ViewedPlayer.Get())
	{
		EquipmentWidget->SetExternalEquipment(Viewed->GetEquipment());
	}
	else
	{
		EquipmentWidget->SetExternalEquipment(nullptr);
		if (AAPPlayerState* PlayerState = GetOwningPlayerState<AAPPlayerState>()) EquipmentWidget->SetEquipmentComponent(PlayerState->GetEquipment());
	}
}

AAPPlayerState* UAPCharacterWidget::GetViewedPlayer() const
{
	return ViewedPlayer.IsValid() ? ViewedPlayer.Get() : GetOwningPlayerState<AAPPlayerState>();
}

void UAPCharacterWidget::SetViewedPlayer(AAPPlayerState* InPlayer)
{
	ViewedPlayer = InPlayer && InPlayer != GetOwningPlayerState<AAPPlayerState>() ? InPlayer : nullptr;
	if (WidgetTree)
	{
		AAPPlayerState* Target = ViewedPlayer.Get();
		WidgetTree->ForEachWidget([Target](UWidget* Widget)
		{
			if (UAPCharacterProfileWidget* Profile = Cast<UAPCharacterProfileWidget>(Widget)) Profile->SetViewedPlayer(Target);
			else if (UAPCharacterStatsWidget* Stats = Cast<UAPCharacterStatsWidget>(Widget)) Stats->SetViewedPlayer(Target);
		});
	}
	RefreshCharacter();
	OnViewedPlayerChanged(GetViewedPlayer(), IsViewingOtherPlayer());
}
