#include "Arpiel/Item/APItemDataAsset.h"

int32 UAPItemDataAsset::GetMaxStackSize() const
{
	switch (Category)
	{
	case EAPItemCategory::Consumable: return 50;
	case EAPItemCategory::Material:
	case EAPItemCategory::Growth:
	case EAPItemCategory::Miscellaneous: return 99;
	default: return 1; // Equipment and quest items never stack.
	}
}

const FAPEquipmentItemRow* UAPItemDataAsset::FindEquipmentRow() const
{
	if (!IsEquipment() || EquipmentRow.IsNull()) return nullptr;
	return EquipmentRow.GetRow<FAPEquipmentItemRow>(TEXT("UAPItemDataAsset::FindEquipmentRow"));
}

bool UAPItemDataAsset::GetEquipmentRowData(FAPEquipmentItemRow& OutRow) const
{
	const FAPEquipmentItemRow* Row = FindEquipmentRow();
	if (!Row) return false;
	OutRow = *Row;
	return true;
}

const FAPConsumableItemRow* UAPItemDataAsset::FindConsumableRow() const
{
	if (Category != EAPItemCategory::Consumable || ConsumableRow.IsNull()) return nullptr;
	return ConsumableRow.GetRow<FAPConsumableItemRow>(TEXT("UAPItemDataAsset::FindConsumableRow"));
}

bool UAPItemDataAsset::GetConsumableRowData(FAPConsumableItemRow& OutRow) const
{
	const FAPConsumableItemRow* Row = FindConsumableRow();
	if (!Row) return false;
	OutRow = *Row;
	return true;
}

float UAPItemDataAsset::GetHealthRestoreAmount() const
{
	const FAPConsumableItemRow* Row = FindConsumableRow();
	return Row ? Row->GetHealthRestoreAmount() : HealthRestoreAmount;
}

float UAPItemDataAsset::GetManaRestoreAmount() const
{
	const FAPConsumableItemRow* Row = FindConsumableRow();
	return Row ? Row->GetManaRestoreAmount() : ManaRestoreAmount;
}

FName UAPItemDataAsset::GetConsumableCooldownGroup() const
{
	if (!ConsumableCooldownGroup.IsNone()) return ConsumableCooldownGroup;
	const FAPConsumableItemRow* Row = FindConsumableRow();
	return Row ? Row->GetDefaultCooldownGroup() : NAME_None;
}

int32 UAPItemDataAsset::GetItemSellPrice() const
{
	if (SellPrice > 0) return SellPrice;
	if (const FAPConsumableItemRow* Row = FindConsumableRow()) return Row->SellPrice;
	if (const FAPEquipmentItemRow* Row = FindEquipmentRow()) return Row->SellPrice;
	return 0;
}

FText UAPItemDataAsset::GetItemDisplayName() const
{
	if (!DisplayName.IsEmpty()) return DisplayName;
	if (const FAPConsumableItemRow* Row = FindConsumableRow()) return Row->DisplayName;
	const FAPEquipmentItemRow* Row = FindEquipmentRow();
	return Row ? Row->DisplayName : FText::FromName(GetFName());
}

FText UAPItemDataAsset::GetItemDescription() const
{
	if (!Description.IsEmpty()) return Description;
	if (const FAPConsumableItemRow* Row = FindConsumableRow()) return Row->Description;
	const FAPEquipmentItemRow* Row = FindEquipmentRow();
	return Row ? Row->Description : FText::GetEmpty();
}

UTexture2D* UAPItemDataAsset::GetItemIcon() const
{
	if (Icon) return Icon;
	if (const FAPConsumableItemRow* Row = FindConsumableRow()) return !Row->Icon.IsNull() ? Row->Icon.LoadSynchronous() : nullptr;
	const FAPEquipmentItemRow* Row = FindEquipmentRow();
	return Row && !Row->Icon.IsNull() ? Row->Icon.LoadSynchronous() : nullptr;
}

int32 UAPItemDataAsset::GetEquipmentRegionIndex() const
{
	const FAPEquipmentItemRow* Row = FindEquipmentRow();
	return Row ? Row->RegionIndex : RegionIndex;
}

EAPWeaponType UAPItemDataAsset::GetWeaponType() const
{
	const FAPEquipmentItemRow* Row = FindEquipmentRow();
	return Row ? Row->WeaponType : EAPWeaponType::None;
}

EAPEquipmentAttackType UAPItemDataAsset::GetAttackType() const
{
	const FAPEquipmentItemRow* Row = FindEquipmentRow();
	return Row ? Row->AttackType : EAPEquipmentAttackType::Both;
}

EAPEquipmentSlot UAPItemDataAsset::GetEquipmentSlot() const
{
	const FAPEquipmentItemRow* Row = FindEquipmentRow();
	return Row ? Row->EquipmentSlot : EquipmentSlot;
}

bool UAPItemDataAsset::CanBeEquippedBy(EAPCharacterClass CharacterClass) const
{
	return IsEquipment() && UAPProgressionLibrary::CanClassUseWeapon(CharacterClass, GetWeaponType());
}
