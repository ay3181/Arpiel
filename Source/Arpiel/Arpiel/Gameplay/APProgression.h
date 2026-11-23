// Shared level / stat / combat-power / equipment progression data for players and enemies.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/Item/APItemTypes.h" // EAPEquipmentSlot, EAPCharacterClass, EAPWeaponType, EAPEquipmentAttackType
#include "APProgression.generated.h"

class UAPItemDataAsset;

/** Linear level curve (no promotion steps): Value(Level) = BaseValue + GrowthPerLevel * (Level - 1). */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPLevelStatCurve
{
	GENERATED_BODY()

	FAPLevelStatCurve() = default;
	FAPLevelStatCurve(float InBase, float InGrowth) : BaseValue(InBase), GrowthPerLevel(InGrowth) {}

	/** Value at Lv1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat Curve")
	float BaseValue = 0.0f;

	/** Added every level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat Curve")
	float GrowthPerLevel = 0.0f;

	float Evaluate(int32 Level) const
	{
		return FMath::FloorToFloat(BaseValue + GrowthPerLevel * FMath::Max(0, Level - 1));
	}
};

/** Enemy grade. */
UENUM(BlueprintType)
enum class EAPEnemyRank : uint8
{
	Normal UMETA(DisplayName = "일반 (Normal)"),
	Elite  UMETA(DisplayName = "중간 보스 (Elite)"),
	Boss   UMETA(DisplayName = "보스 (Boss)")
};

/** How tough an enemy looks within its rank. Scales MaxHealth only (Frail ~15 hits / Standard ~20 / Sturdy ~25 for Normal). */
UENUM(BlueprintType)
enum class EAPEnemyToughness : uint8
{
	Frail    UMETA(DisplayName = "비실비실 (Frail)"),
	Standard UMETA(DisplayName = "보통 (Standard)"),
	Sturdy   UMETA(DisplayName = "튼튼함 (Sturdy)")
};

UENUM(BlueprintType)
enum class EAPEquipmentTier : uint8
{
	Basic        UMETA(DisplayName = "하급"),
	Intermediate UMETA(DisplayName = "중급"),
	Advanced     UMETA(DisplayName = "상급"),
	Master       UMETA(DisplayName = "최상급")
};

/** Enhancement material grade. A gem can only advance the matching enhancement range. */
UENUM(BlueprintType)
enum class EAPEnhancementGemGrade : uint8
{
	Lower    UMETA(DisplayName = "하급 보석"),
	Middle   UMETA(DisplayName = "중급 보석"),
	Upper    UMETA(DisplayName = "상급 보석"),
	Supreme  UMETA(DisplayName = "최상급 보석")
};

/**
 * Enemy grade tuning, expressed against the EXPECTED player of the same level
 * (base stats + region-appropriate gear, i.e. combat power ~= Level * 1000).
 */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPEnemyRankStats
{
	GENERATED_BODY()

	/** Basic attacks the expected same-level player needs to kill a Standard enemy of this rank. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Rank", meta = (ClampMin = "1.0"))
	float BasicHitsToKill = 20.0f;

	/** One basic attack of this enemy removes this % of the expected player's MaxHealth (after defense). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Rank", meta = (ClampMin = "0.0"))
	float HitPercentOfPlayerHealth = 4.0f;

	/** Enemy DEF = DefenseLevelFactor(EnemyLevel) * DefenseRatio. 0.4 -> takes ~71% damage, 0.8 -> ~56%. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Rank", meta = (ClampMin = "0.0"))
	float DefenseRatio = 0.4f;

	/** Skill damage = Attack * SkillDamageMultiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Rank", meta = (ClampMin = "0.0"))
	float SkillDamageMultiplier = 2.0f;

	/** EXP reward = RequiredExperience(EnemyLevel) * ExperienceRewardRatio. 0.005 = 0.5% of a level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Rank", meta = (ClampMin = "0.0"))
	float ExperienceRewardRatio = 0.005f;
};

/** One story region. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPRegionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region")
	FText DisplayName;

	/** Expected player level when entering the region. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region", meta = (ClampMin = "1"))
	int32 StartLevel = 1;

	/** Expected player level after every dungeon once + all main quests. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region", meta = (ClampMin = "1"))
	int32 EndLevel = 13;

	/** Levels granted by main quests (the rest comes from monsters). Default = 10 of every 12 levels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region", meta = (ClampMin = "0.0"))
	float QuestLevels = 10.0f;

	/**
	 * Combat power of a full 6-piece +0 set. Equipment belongs to a region; its grade is derived
	 * solely from its 0~12 enhancement level.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region", meta = (ClampMin = "0.0"))
	float GearPower = 5500.0f;

	/** MaxMana of a full 6-piece +0 set (= 15% of base MaxMana at the region's middle level). Not part of combat power. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region", meta = (ClampMin = "0.0"))
	float GearMaxMana = 287.0f;

	/** CriticalChance (%) of this region's +0 accessory. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region", meta = (ClampMin = "0.0"))
	float AccessoryCriticalChance = 2.0f;

	/** CriticalDamage (%) of this region's +0 weapon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region", meta = (ClampMin = "0.0"))
	float WeaponCriticalDamage = 6.0f;
};

/** Stats of one equipment piece. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPEquipmentStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float PhysicalAttack = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float MagicAttack = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float MaxHealth = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float MaxMana = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float Defense = 0.0f;
	/** Added CriticalChance in percent points (2.0 = +2%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float CriticalChance = 0.0f;
	/** Added CriticalDamage in percent points (6.0 = 150% -> 156%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float CriticalDamage = 0.0f;
	/** Combat power this piece adds, crit-neutral (for tooltips / comparison). Uses the larger attack value. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float CombatPower = 0.0f;

	float GetAttack() const { return FMath::Max(PhysicalAttack, MagicAttack); }
};

/**
 * Project-wide progression tuning. Edit in Project Settings > Game > Arpiel Progression
 * (saved to Config/DefaultGame.ini).
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Arpiel Progression"))
class ARPIEL_API UAPProgressionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UAPProgressionSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// ---------------- Player base stats (linear, Lv1 -> Lv60) ----------------
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Player") FAPLevelStatCurve PlayerMaxHealthCurve;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Player") FAPLevelStatCurve PlayerAttackCurve;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Player") FAPLevelStatCurve PlayerDefenseCurve;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Player") FAPLevelStatCurve PlayerMaxManaCurve;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Player", meta = (ClampMin = "1"))
	int32 PlayerMaxLevel = 60;

	/** Base CriticalChance (%) before equipment. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Player", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float PlayerBaseCriticalChance = 5.0f;

	/** Base CriticalDamage (%) before equipment. 150 = crits deal x1.5. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Player", meta = (ClampMin = "100.0"))
	float PlayerBaseCriticalDamage = 150.0f;

	// ---------------- Experience ----------------
	/** EXP needed for Lv -> Lv+1 = Round(ExperienceBase + ExperienceCoefficient * Lv ^ ExperienceExponent). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Experience", meta = (ClampMin = "0.0"))
	float ExperienceBase = 300.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Experience", meta = (ClampMin = "0.0"))
	float ExperienceCoefficient = 60.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Experience", meta = (ClampMin = "1.0", ClampMax = "4.0"))
	float ExperienceExponent = 1.8f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Experience", meta = (ClampMin = "1"))
	int32 ExperienceRounding = 10;

	// ---------------- Regions ----------------
	/** Index 0 = region 1. The last entry is the endgame (hard) area. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Regions")
	TArray<FAPRegionData> Regions;

	// ---------------- Combat power ----------------
	/** CombatPower = ATK * AttackWeight * CritFactor + HP * HealthWeight + DEF * DefenseWeight. CritFactor = 1 + Crit% * (CritDmg% - 100) / 10000. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat Power", meta = (ClampMin = "0.0"))
	float AttackWeight = 15.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat Power", meta = (ClampMin = "0.0"))
	float HealthWeight = 1.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat Power", meta = (ClampMin = "0.0"))
	float DefenseWeight = 8.0f;

	/** Legacy combat-power reference for UI comparisons. Enemy stats use region-appropriate equipment instead. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat Power", meta = (ClampMin = "0.0"))
	float ExpectedCombatPowerPerLevel = 1000.0f;

	/**
	 * Extra multiplier on player damage numbers. Enemy HP uses the same multiplier, so hit counts never change.
	 * 2026-11-23: 10 -> 1 (damage numbers were too large). Keep at 1 unless the display scale is redesigned.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "1.0"))
	float PlayerDamageNumberMultiplier = 1.0f;

	/** Random integer added after every player damage calculation. Default 5 produces a final -5~+5 spread. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0"))
	int32 PlayerDamageFlatVariance = 5;

	// ---------------- Equipment ----------------
	/** Share of a full set's combat power per slot, in EAPEquipmentSlot order: Weapon, Head, UpperBody, LowerBody, Shoes, Accessory (should sum to 1). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Equipment", EditFixedSize)
	TArray<float> EquipmentSlotWeights;

	/** Share of a full set's MaxMana per slot, same order as EquipmentSlotWeights (should sum to 1). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Equipment", EditFixedSize)
	TArray<float> EquipmentSlotManaWeights;

	/**
	 * Optional DataTable using FAPEquipmentEnhancementRow (Reference/ItemDataTables/DT_EquipmentEnhancement.csv).
	 * When assigned it is the source of truth for stat multiplier / gem grade / gem count per enhancement level.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (RequiredAssetDataTags = "RowStructure=/Script/Arpiel.APEquipmentEnhancementRow"))
	TSoftObjectPtr<UDataTable> EquipmentEnhancementTable;

	/**
	 * Fallback stat multiplier for +0..+12 when no EquipmentEnhancementTable is assigned (index = enhancement level).
	 * Jumps at +3/+6/+9 (tier up). +10 = 1.25 so region N +10 equals region N+1 +0 (GearPower rises 25% per region).
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Equipment", EditFixedSize)
	TArray<float> EquipmentEnhancementMultipliers;

	/** Armor slots (Head/UpperBody/LowerBody/Shoes): share of their combat power given as HP (rest is DEF). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ArmorHealthShare = 0.6f;

	/** Accessory: share of its combat power given as ATK (rest is HP). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AccessoryAttackShare = 0.5f;

	// ---------------- Enemies ----------------
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Enemy") FAPEnemyRankStats NormalEnemy;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Enemy") FAPEnemyRankStats EliteEnemy;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Enemy") FAPEnemyRankStats BossEnemy;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
	int32 EnemyMaxLevel = 70;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Enemy|Toughness", meta = (ClampMin = "0.0"))
	float FrailHealthMultiplier = 0.75f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Enemy|Toughness", meta = (ClampMin = "0.0"))
	float SturdyHealthMultiplier = 1.25f;

	// ---------------- Level gap (hard content foundation) ----------------
	/** Per level the defender is ABOVE the attacker, the attacker's damage is reduced by this fraction. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Level Gap", meta = (ClampMin = "0.0"))
	float LevelGapDamagePenaltyPerLevel = 0.03f;

	/** Lowest damage multiplier the level gap can cause (0.7 = at most -30%). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Level Gap", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LevelGapMinDamageMultiplier = 0.7f;

	const FAPEnemyRankStats& GetEnemyRankStats(EAPEnemyRank Rank) const;
	float GetToughnessHealthMultiplier(EAPEnemyToughness Toughness) const;
};

UCLASS()
class ARPIEL_API UAPProgressionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// ---------------- Experience ----------------
	/** EXP needed to go from InLevel to InLevel + 1. */
	UFUNCTION(BlueprintPure, Category = "RPG|Progression")
	static int32 GetRequiredExperience(int32 InLevel);

	/** Sum of EXP needed to reach TargetLevel from Lv1. */
	UFUNCTION(BlueprintPure, Category = "RPG|Progression")
	static int64 GetTotalExperienceToLevel(int32 TargetLevel);

	/**
	 * EXP for the QuestIndex-th (0-based) of QuestCount main quests in a region.
	 * All quests together give exactly Region.QuestLevels levels starting at Region.StartLevel,
	 * each quest an equal share of LEVELS (so later quests give more EXP).
	 */
	UFUNCTION(BlueprintPure, Category = "RPG|Progression")
	static int32 GetQuestExperienceReward(int32 RegionIndex, int32 QuestIndex, int32 QuestCount);

	UFUNCTION(BlueprintPure, Category = "RPG|Progression")
	static bool GetRegionData(int32 RegionIndex, FAPRegionData& OutRegion);

	// ---------------- Player stats / combat power ----------------
	/** Base (no equipment) player stats at a level. */
	UFUNCTION(BlueprintPure, Category = "RPG|Stats")
	static void GetPlayerBaseStats(int32 InLevel, float& OutAttack, float& OutMaxHealth, float& OutDefense, float& OutMaxMana);

	/** Stats of an on-pace player: base stats plus the region-appropriate enhanced equipment set. */
	UFUNCTION(BlueprintPure, Category = "RPG|Stats")
	static void GetExpectedPlayerStats(int32 InLevel, float& OutAttack, float& OutMaxHealth, float& OutDefense);

	UFUNCTION(BlueprintPure, Category = "RPG|Stats")
	static float CalculateCombatPower(float Attack, float MaxHealth, float Defense, float CritChance = 5.0f, float CritDamage = 150.0f);

	// ---------------- Equipment ----------------
	/**
	 * Formula stats of one piece for a region (0-based index) / enhancement level (0~12) / slot.
	 * AccessoryAttackType decides whether an accessory's attack goes to Physical or Magic (weapons always give both).
	 * Used for the expected player (enemy tuning) and for items without an equipment DataTable row.
	 */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static FAPEquipmentStats GetEquipmentStats(int32 RegionIndex, int32 EnhancementLevel, EAPEquipmentSlot Slot, EAPEquipmentAttackType AccessoryAttackType = EAPEquipmentAttackType::Physical);

	/** Actual stats of an item: its FAPEquipmentItemRow (+0 values) x enhancement multiplier. Falls back to GetEquipmentStats when the item has no row. */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static FAPEquipmentStats GetItemEquipmentStats(const UAPItemDataAsset* Item, int32 EnhancementLevel);

	/** Scales +0 stats to an enhancement level (ints floored, crit rounded to 0.1). */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static FAPEquipmentStats ScaleEquipmentStats(const FAPEquipmentStats& BaseStats, int32 EnhancementLevel);

	/** Stat multiplier at an enhancement level (1.0 at +0). Reads EquipmentEnhancementTable if assigned. */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static float GetEquipmentEnhancementMultiplier(int32 EnhancementLevel);

	/** Number of gems consumed to go from EnhancementLevel to EnhancementLevel + 1. */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static int32 GetRequiredGemCount(int32 EnhancementLevel);

	// ---------------- Classes ----------------
	/** Mage = Ruler, Ninja = Shuriken, Healer = Syringe, Summoner = Lantern. */
	UFUNCTION(BlueprintPure, Category = "RPG|Class")
	static EAPWeaponType GetWeaponTypeForClass(EAPCharacterClass CharacterClass);

	/** Ninja / Healer = Physical, Mage / Summoner = Magic, None = Both. Basic attacks use this attribute. */
	UFUNCTION(BlueprintPure, Category = "RPG|Class")
	static EAPEquipmentAttackType GetPrimaryAttackTypeForClass(EAPCharacterClass CharacterClass);

	/** True when the class may equip the weapon type. WeaponType None or class None is always allowed. */
	UFUNCTION(BlueprintPure, Category = "RPG|Class")
	static bool CanClassUseWeapon(EAPCharacterClass CharacterClass, EAPWeaponType WeaponType);

	/** The displayed equipment grade: 하급 +0~2, 중급 +3~5, 상급 +6~8, 최상급 +9~12. */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static EAPEquipmentTier GetEquipmentTierForEnhancementLevel(int32 EnhancementLevel);

	/** The only gem grade permitted to advance from the supplied level. The gem grade matches the resulting enhancement range. */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static EAPEnhancementGemGrade GetRequiredGemGrade(int32 EnhancementLevel);

	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static bool CanEnhanceEquipment(int32 EnhancementLevel);

	/** Produces names such as "최상급 숲의 스태프" from an item's base display name and current enhancement level. */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static FText GetEnhancedEquipmentDisplayName(const FText& BaseItemName, int32 RegionIndex, int32 EnhancementLevel);

	// ---------------- Combat ----------------
	/** ZZZ-style defense constant K: damage taken = Raw * K / (K + DEF). (Lv1 ~50, Lv10 ~94, Lv30 ~281, Lv60 ~794) */
	UFUNCTION(BlueprintPure, Category = "RPG|Combat")
	static float GetDefenseLevelFactor(int32 InLevel);

	/** Raw * K / (K + DEF) using the defender's level. */
	UFUNCTION(BlueprintPure, Category = "RPG|Combat")
	static float ApplyDefense(float RawDamage, float Defense, int32 DefenderLevel);

	/** Damage multiplier when the defender is higher level than the attacker (1.0 when equal or lower). */
	UFUNCTION(BlueprintPure, Category = "RPG|Combat")
	static float GetLevelGapDamageMultiplier(int32 AttackerLevel, int32 DefenderLevel);

	/** One hit before defense: Attack * MultiplierPercent / 100, then crit roll (CritDamage 150 = x1.5). */
	UFUNCTION(BlueprintCallable, Category = "RPG|Combat")
	static float RollHitDamage(float Attack, float MultiplierPercent, float CritChance, float CritDamage, bool& bOutCritical);

	/** Converts player attack into combat-text damage. Enemy health uses PlayerDamageNumberMultiplier too, preserving intended time-to-kill. */
	UFUNCTION(BlueprintPure, Category = "RPG|Combat")
	static float GetPlayerDamageNumberMultiplier();

	/** Recommended mana cost (% of base MaxMana) for a skill's TOTAL multiplier: 2 + 2 * Multiplier/100. */
	UFUNCTION(BlueprintPure, Category = "RPG|Combat")
	static float GetRecommendedManaCostPercent(float TotalMultiplierPercent);
};
