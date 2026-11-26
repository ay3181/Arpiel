#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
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

/**
 * Network/save-safe reference to an item definition.
 * Authored UAPItemDataAsset assets are referenced by path; runtime definitions created from a
 * DataTable row (UAPGameInstance::ResolveItemDataTableRow) are referenced by their row handle.
 * A raw UAPItemDataAsset* to a runtime (transient) definition can neither replicate nor be saved,
 * so every replicated/saved item slot carries one of these next to its resolved pointer.
 */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPItemRef
{
	GENERATED_BODY()

	/** Authored item data asset. Null for DataTable-row items. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Item")
	TSoftObjectPtr<UAPItemDataAsset> Asset;

	/** Consumable/equipment DataTable row for runtime item definitions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Item")
	FDataTableRowHandle Row;

	bool IsSet() const { return !Asset.IsNull() || (Row.DataTable != nullptr && !Row.RowName.IsNone()); }
	void Reset() { Asset.Reset(); Row = FDataTableRowHandle(); }
	bool operator==(const FAPItemRef& Other) const { return Asset == Other.Asset && Row.DataTable == Other.Row.DataTable && Row.RowName == Other.Row.RowName; }
	bool operator!=(const FAPItemRef& Other) const { return !(*this == Other); }

	/** Builds a reference for any item definition (authored asset or runtime row item). */
	static FAPItemRef FromItem(const UAPItemDataAsset* Item);
	/** Finds/loads the definition. Row items resolve through the GameInstance cache so equal rows share one object. */
	UAPItemDataAsset* Resolve(const UObject* WorldContextObject) const;
};

/** One occupied inventory or equipment slot. An empty slot has a null Item. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPItemSlot
{
	GENERATED_BODY()
	/** Resolved definition. Not replicated directly: clients rebuild it from ItemRef (see FAPItemRef). */
	UPROPERTY(NotReplicated, VisibleAnywhere, BlueprintReadOnly, Category = "Item") TObjectPtr<UAPItemDataAsset> Item = nullptr;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Item", meta = (ClampMin = "0")) int32 Quantity = 0;
	/** Per-item progression. Used only by equipment; all non-equipment slots remain at 0. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Equipment", meta = (ClampMin = "0", ClampMax = "12")) int32 EnhancementLevel = 0;
	/** Replicated/saved identity of Item. Kept in sync by the owning component on the server. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Item") FAPItemRef ItemRef;
	bool IsEmpty() const { return Item == nullptr || Quantity <= 0; }
	void Clear() { Item = nullptr; Quantity = 0; EnhancementLevel = 0; ItemRef.Reset(); }
	/** Server: writes ItemRef from Item. */
	void SyncRef();
	/** Client/load: rebuilds Item from ItemRef. Returns false when the reference could not be resolved. */
	bool ResolveRef(const UObject* WorldContextObject);
};

/** One possible drop (enemy loot tables, dungeon clear rewards). Each entry is rolled on its own. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPLootEntry
{
	GENERATED_BODY()

	/** Consumable / equipment DataTable row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	FDataTableRowHandle ItemRow;

	/** 0..1 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DropChance = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "1"))
	int32 MinCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "1"))
	int32 MaxCount = 1;
};

/** Helpers shared by every component that replicates FAPItemSlot arrays. */
namespace APItemSlots
{
	/** Server side: refresh every ItemRef from Item (empty slots are fully cleared). */
	ARPIEL_API void SyncRefs(TArray<FAPItemSlot>& Slots);
	/** Client/load side: rebuild Item from ItemRef. Unresolvable entries are cleared. */
	ARPIEL_API void ResolveRefs(TArray<FAPItemSlot>& Slots, const UObject* WorldContextObject);
	/** Accepts slots that may carry either a live Item (runtime snapshot) or only an ItemRef (save file). */
	ARPIEL_API void Normalize(TArray<FAPItemSlot>& Slots, const UObject* WorldContextObject);
	ARPIEL_API void Normalize(FAPItemSlot& Slot, const UObject* WorldContextObject);
}
