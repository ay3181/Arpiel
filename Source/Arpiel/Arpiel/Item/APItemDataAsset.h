#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "Arpiel/Item/APEquipmentItemRow.h"
#include "Arpiel/Item/APItemTableRows.h"
#include "Engine/DataTable.h"
#include "APItemDataAsset.generated.h"

/** Static item definition. Create one data asset per item type. */
UCLASS(BlueprintType)
class ARPIEL_API UAPItemDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item") FText DisplayName;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item") EAPItemCategory Category = EAPItemCategory::Miscellaneous;
	/** Only used when Category is Equipment. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (EditCondition = "Category == EAPItemCategory::Equipment")) EAPEquipmentSlot EquipmentSlot = EAPEquipmentSlot::Weapon;
	/**
	 * Row in the equipment DataTable (FAPEquipmentItemRow, e.g. DT_Equipment). When set, the row is the source of truth for
	 * stats, region, weapon type and accessory attack type; DisplayName / Description / Icon fall back to the row when left empty here.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment", meta = (EditCondition = "Category == EAPItemCategory::Equipment", RowType = "/Script/Arpiel.APEquipmentItemRow"))
	FDataTableRowHandle EquipmentRow;
	/** Zero-based region index. Only used when EquipmentRow is empty (formula stats). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment", meta = (EditCondition = "Category == EAPItemCategory::Equipment", ClampMin = "0")) int32 RegionIndex = 0;
	/** Used only by Growth items that are equipment-enhancement gems. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enhancement", meta = (EditCondition = "Category == EAPItemCategory::Growth")) bool bIsEnhancementGem = false;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enhancement", meta = (EditCondition = "Category == EAPItemCategory::Growth")) EAPEnhancementGemGrade EnhancementGemGrade = EAPEnhancementGemGrade::Lower;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (MultiLine = true)) FText Description;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item") TObjectPtr<UTexture2D> Icon = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0")) int32 SellPrice = 0;
	/**
	 * Row in the consumable DataTable (FAPConsumableItemRow, e.g. DT_Consumable). When set, the row is the source of truth for
	 * the restore amount; DisplayName / Description / Icon / SellPrice fall back to the row when left empty (0) here.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable", meta = (EditCondition = "Category == EAPItemCategory::Consumable", RowType = "/Script/Arpiel.APConsumableItemRow"))
	FDataTableRowHandle ConsumableRow;
	/** Consumables with the same non-None group share their cooldown. When None, a linked row uses Health / Mana by its effect type. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable", meta = (EditCondition = "Category == EAPItemCategory::Consumable")) FName ConsumableCooldownGroup = NAME_None;
	/** Health restored when ConsumableRow is empty. Leave both restore values at zero for effect-only items handled in Blueprint. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable", meta = (EditCondition = "Category == EAPItemCategory::Consumable", ClampMin = "0.0")) float HealthRestoreAmount = 0.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable", meta = (EditCondition = "Category == EAPItemCategory::Consumable", ClampMin = "0.0")) float ManaRestoreAmount = 0.0f;
	UFUNCTION(BlueprintPure, Category = "Item") int32 GetMaxStackSize() const;
	UFUNCTION(BlueprintPure, Category = "Item") bool IsEquipment() const { return Category == EAPItemCategory::Equipment; }

	/** The linked equipment row, or nullptr. */
	const FAPEquipmentItemRow* FindEquipmentRow() const;
	/** Copies the linked equipment row. False when the item has no (valid) row. */
	UFUNCTION(BlueprintPure, Category = "Equipment") bool GetEquipmentRowData(FAPEquipmentItemRow& OutRow) const;
	/** The linked consumable row, or nullptr. */
	const FAPConsumableItemRow* FindConsumableRow() const;
	/** Copies the linked consumable row. False when the item has no (valid) row. */
	UFUNCTION(BlueprintPure, Category = "Consumable") bool GetConsumableRowData(FAPConsumableItemRow& OutRow) const;
	/** Health restored on use: the row's amount when linked, else HealthRestoreAmount. */
	UFUNCTION(BlueprintPure, Category = "Consumable") float GetHealthRestoreAmount() const;
	/** Mana restored on use: the row's amount when linked, else ManaRestoreAmount. */
	UFUNCTION(BlueprintPure, Category = "Consumable") float GetManaRestoreAmount() const;
	/** ConsumableCooldownGroup, else Health / Mana from the row, else None (the quickslot then uses the asset name). */
	UFUNCTION(BlueprintPure, Category = "Consumable") FName GetConsumableCooldownGroup() const;
	/** SellPrice, or the linked row's SellPrice when 0. */
	UFUNCTION(BlueprintPure, Category = "Item") int32 GetItemSellPrice() const;
	/** DisplayName, or the row's DisplayName when empty. */
	UFUNCTION(BlueprintPure, Category = "Item") FText GetItemDisplayName() const;
	/** Description, or the row's Description when empty. */
	UFUNCTION(BlueprintPure, Category = "Item") FText GetItemDescription() const;
	/** Icon, or the row's Icon when empty (loads synchronously). */
	UFUNCTION(BlueprintPure, Category = "Item") UTexture2D* GetItemIcon() const;
	/** Region from the row, else RegionIndex. */
	UFUNCTION(BlueprintPure, Category = "Equipment") int32 GetEquipmentRegionIndex() const;
	/** Weapon type from the row; None when there is no row (usable by every class). */
	UFUNCTION(BlueprintPure, Category = "Equipment") EAPWeaponType GetWeaponType() const;
	/** Attack type from the row; Both when there is no row (legacy behaviour). */
	UFUNCTION(BlueprintPure, Category = "Equipment") EAPEquipmentAttackType GetAttackType() const;
	/** Equipment slot from the row, else EquipmentSlot. */
	UFUNCTION(BlueprintPure, Category = "Equipment") EAPEquipmentSlot GetEquipmentSlot() const;
	/** False only for a weapon belonging to another class. */
	UFUNCTION(BlueprintPure, Category = "Equipment") bool CanBeEquippedBy(EAPCharacterClass CharacterClass) const;
};
