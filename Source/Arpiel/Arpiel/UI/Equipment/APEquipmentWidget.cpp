#include "Arpiel/UI/Equipment/APEquipmentWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Item/APEquipmentComponent.h"
#include "Arpiel/UI/Equipment/APEquipmentSlotWidget.h"
#include "GameFramework/PlayerController.h"

void UAPEquipmentWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindOwningPlayerEquipment();
}

void UAPEquipmentWidget::NativeDestruct()
{
	if (Equipment.IsValid()) Equipment->OnEquipmentChanged.RemoveAll(this);
	Equipment.Reset();
	Super::NativeDestruct();
}

void UAPEquipmentWidget::OnPushed_Implementation()
{
	BindOwningPlayerEquipment();
	RefreshEquipment();
}

void UAPEquipmentWidget::SetEquipmentComponent(UAPEquipmentComponent* InEquipment)
{
	if (Equipment.Get() == InEquipment) return;
	if (Equipment.IsValid()) Equipment->OnEquipmentChanged.RemoveAll(this);
	Equipment = InEquipment;
	if (Equipment.IsValid()) Equipment->OnEquipmentChanged.AddUObject(this, &ThisClass::HandleEquipmentChanged);
	RefreshEquipment();
}

void UAPEquipmentWidget::RefreshEquipment()
{
	ConfigureFixedSlots();
	ConfigureAccessorySlots();
}

bool UAPEquipmentWidget::EquipFromInventory(int32 InventorySlotIndex, int32 AccessoryIndex)
{
	return Equipment.IsValid() && Equipment->EquipFromInventory(InventorySlotIndex, AccessoryIndex);
}

bool UAPEquipmentWidget::Unequip(EAPEquipmentSlot InEquipmentSlot, int32 AccessoryIndex)
{
	return Equipment.IsValid() && Equipment->Unequip(InEquipmentSlot, AccessoryIndex);
}

bool UAPEquipmentWidget::EnhanceEquipped(EAPEquipmentSlot InEquipmentSlot, int32 AccessoryIndex)
{
	return Equipment.IsValid() && Equipment->EnhanceEquipped(InEquipmentSlot, AccessoryIndex);
}

bool UAPEquipmentWidget::SetAccessorySlotCount(int32 NewSlotCount)
{
	if (!Equipment.IsValid() || !Equipment->SetAccessorySlotCount(NewSlotCount)) return false;
	RefreshEquipment();
	return true;
}

void UAPEquipmentWidget::SetExternalEquipment(UAPEquipmentComponent* InEquipment)
{
	bShowsExternalEquipment = InEquipment != nullptr;
	if (bShowsExternalEquipment) SetEquipmentComponent(InEquipment);
	else BindOwningPlayerEquipment();
}

void UAPEquipmentWidget::BindOwningPlayerEquipment()
{
	if (bShowsExternalEquipment) return;
	if (AAPPlayerState* PlayerState = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<AAPPlayerState>() : nullptr)
	{
		SetEquipmentComponent(PlayerState->GetEquipment());
	}
}

void UAPEquipmentWidget::ConfigureFixedSlots()
{
	auto Configure = [this](UAPEquipmentSlotWidget* SlotWidget, EAPEquipmentSlot InEquipmentSlot)
	{
		if (!SlotWidget) return;
		SlotWidget->SetEquipmentComponent(Equipment.Get());
		SlotWidget->SetSlot(InEquipmentSlot);
	};
	Configure(WeaponSlot, EAPEquipmentSlot::Weapon);
	Configure(HeadSlot, EAPEquipmentSlot::Head);
	Configure(UpperBodySlot, EAPEquipmentSlot::UpperBody);
	Configure(LowerBodySlot, EAPEquipmentSlot::LowerBody);
	Configure(ShoesSlot, EAPEquipmentSlot::Shoes);
}

void UAPEquipmentWidget::ConfigureAccessorySlots()
{
	const TArray<UAPEquipmentSlotWidget*> ManualSlots =
	{
		AccessorySlot0.Get(), AccessorySlot1.Get(), AccessorySlot2.Get(), AccessorySlot3.Get(),
		AccessorySlot4.Get(), AccessorySlot5.Get(), AccessorySlot6.Get(), AccessorySlot7.Get()
	};
	const int32 ActiveSlotCount = Equipment.IsValid() ? Equipment->GetAccessorySlotCount() : 0;
	for (int32 Index = 0; Index < ManualSlots.Num(); ++Index)
	{
		UAPEquipmentSlotWidget* SlotWidget = ManualSlots[Index];
		if (!SlotWidget) continue;
		SlotWidget->SetEquipmentComponent(Equipment.Get());
		SlotWidget->SetSlot(EAPEquipmentSlot::Accessory, Index);
		SlotWidget->SetVisibility(Index < ActiveSlotCount ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UAPEquipmentWidget::UpdateAccessorySlotVisibility()
{
	const TArray<UAPEquipmentSlotWidget*> ManualSlots =
	{
		AccessorySlot0.Get(), AccessorySlot1.Get(), AccessorySlot2.Get(), AccessorySlot3.Get(),
		AccessorySlot4.Get(), AccessorySlot5.Get(), AccessorySlot6.Get(), AccessorySlot7.Get()
	};
	const int32 ActiveSlotCount = Equipment.IsValid() ? Equipment->GetAccessorySlotCount() : 0;
	for (int32 Index = 0; Index < ManualSlots.Num(); ++Index)
		if (UAPEquipmentSlotWidget* SlotWidget = ManualSlots[Index])
			SlotWidget->SetVisibility(Index < ActiveSlotCount ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UAPEquipmentWidget::HandleEquipmentChanged()
{
	// Each slot widget already listens to OnEquipmentChanged and refreshes itself; only the slot count can change here.
	UpdateAccessorySlotVisibility();
}
