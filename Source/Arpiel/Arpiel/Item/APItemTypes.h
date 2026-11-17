#pragma once

#include "CoreMinimal.h"
#include "APItemTypes.generated.h"

class UAPItemDataAsset;

UENUM(BlueprintType)
enum class EAPItemCategory : uint8 { Equipment, Consumable, Material, Growth, Quest, Miscellaneous };

UENUM(BlueprintType)
enum class EAPEquipmentSlot : uint8 { Weapon, Head, UpperBody, LowerBody, Shoes, Accessory };

/** Player class. None = class not chosen yet (can equip every weapon; useful for tests). */
UENUM(BlueprintType)
enum class EAPCharacterClass : uint8
{
	None     UMETA(DisplayName = "None"),
	Mage     UMETA(DisplayName = "Mage"),
	Ninja    UMETA(DisplayName = "Ninja"),
	Healer   UMETA(DisplayName = "Healer"),
	Summoner UMETA(DisplayName = "Summoner")
};

/** Class-exclusive weapon. None = not a weapon / usable by every class. */
UENUM(BlueprintType)
enum class EAPWeaponType : uint8
{
	None     UMETA(DisplayName = "None"),
	Ruler    UMETA(DisplayName = "Ruler (Mage)"),
	Shuriken UMETA(DisplayName = "Shuriken (Ninja)"),
	Syringe  UMETA(DisplayName = "Syringe (Healer)"),
	Lantern  UMETA(DisplayName = "Lantern (Summoner)")
};

/** Which attack attribute an equipment's attack value goes to. Weapons use Both, accessories one side. */
UENUM(BlueprintType)
enum class EAPEquipmentAttackType : uint8
{
	None     UMETA(DisplayName = "None"),
	Both     UMETA(DisplayName = "Both (Physical + Magic)"),
	Physical UMETA(DisplayName = "Physical"),
	Magic    UMETA(DisplayName = "Magic")
};

/** One occupied inventory or equipment slot. An empty slot has a null Item. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPItemSlot
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item") TObjectPtr<UAPItemDataAsset> Item = nullptr;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0")) int32 Quantity = 0;
	/** Per-item progression. Used only by equipment; all non-equipment slots remain at 0. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (ClampMin = "0", ClampMax = "12")) int32 EnhancementLevel = 0;
	bool IsEmpty() const { return Item == nullptr || Quantity <= 0; }
	void Clear() { Item = nullptr; Quantity = 0; EnhancementLevel = 0; }
};
