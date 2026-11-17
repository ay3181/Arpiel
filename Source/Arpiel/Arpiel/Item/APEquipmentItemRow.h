#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APEquipmentItemRow.generated.h"

/**
 * One equippable item at +0. Import Reference/ItemDataTables/DT_Equipment.csv with this row structure.
 * Enhanced values = these values x the enhancement multiplier (see FAPEquipmentEnhancementRow).
 * Link an item to its row with UAPItemDataAsset::EquipmentRow.
 */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPEquipmentItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	EAPEquipmentSlot EquipmentSlot = EAPEquipmentSlot::Weapon;

	/** Zero-based region index. 0 = Region 1, 5 = endgame. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (ClampMin = "0"))
	int32 RegionIndex = 0;

	/** Class-exclusive weapon type. None for armor / accessories. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	EAPWeaponType WeaponType = EAPWeaponType::None;

	/** Weapons = Both, accessories = Physical or Magic, armor = None. Informational; the stat columns below are what is applied. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	EAPEquipmentAttackType AttackType = EAPEquipmentAttackType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float PhysicalAttack = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MagicAttack = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MaxHealth = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MaxMana = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float Defense = 0.0f;

	/** Percent points (2.0 = +2%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float CriticalChance = 0.0f;

	/** Percent points (6.0 = crit x1.50 -> x1.56). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float CriticalDamage = 0.0f;

	/** +0 combat power, for reference only. The game recalculates it from the stats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float CombatPower = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int32 SellPrice = 0;

	/** Leave empty until the final icon asset is ready. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<UTexture2D> Icon;

	/** +0 stats as an FAPEquipmentStats. */
	FAPEquipmentStats GetBaseStats() const
	{
		FAPEquipmentStats Stats;
		Stats.PhysicalAttack = PhysicalAttack;
		Stats.MagicAttack = MagicAttack;
		Stats.MaxHealth = MaxHealth;
		Stats.MaxMana = MaxMana;
		Stats.Defense = Defense;
		Stats.CriticalChance = CriticalChance;
		Stats.CriticalDamage = CriticalDamage;
		Stats.CombatPower = CombatPower;
		return Stats;
	}
};
