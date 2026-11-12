// Shared level / stat / combat-power / equipment progression data for players and enemies.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/Item/APItemTypes.h" // EAPEquipmentSlot
#include "APProgression.generated.h"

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
	Basic        UMETA(DisplayName = "초급"),
	Intermediate UMETA(DisplayName = "중급"),
	Advanced     UMETA(DisplayName = "상급"),
	Master       UMETA(DisplayName = "최상급")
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
	 * Combat power of a full 6-piece set at the 1.0 reference tier. Each tier multiplies this
	 * (see EquipmentTierMultipliers). Region N+1's lowest tier must stay above region N's highest.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Region", meta = (ClampMin = "0.0"))
	float GearPower = 5500.0f;
};

/** Stats of one equipment piece. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPEquipmentStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float Attack = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float MaxHealth = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float Defense = 0.0f;
	/** Combat power this piece adds (for tooltips / comparison). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment") float CombatPower = 0.0f;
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

	/** Expected (average) combat power per level. Enemy stats are balanced against this player. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat Power", meta = (ClampMin = "0.0"))
	float ExpectedCombatPowerPerLevel = 1000.0f;

	// ---------------- Equipment ----------------
	/** Share of a full set's combat power per slot, in EAPEquipmentSlot order: Weapon, Head, UpperBody, LowerBody, Shoes, Accessory (should sum to 1). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Equipment", EditFixedSize)
	TArray<float> EquipmentSlotWeights;

	/** Multiplier on Region.GearPower per tier: Basic, Intermediate, Advanced, Master. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Equipment", EditFixedSize)
	TArray<float> EquipmentTierMultipliers;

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

	/** Stats of the "average" player at a level: base + gear so that combat power ~= Level * ExpectedCombatPowerPerLevel. */
	UFUNCTION(BlueprintPure, Category = "RPG|Stats")
	static void GetExpectedPlayerStats(int32 InLevel, float& OutAttack, float& OutMaxHealth, float& OutDefense);

	UFUNCTION(BlueprintPure, Category = "RPG|Stats")
	static float CalculateCombatPower(float Attack, float MaxHealth, float Defense, float CritChance = 5.0f, float CritDamage = 150.0f);

	// ---------------- Equipment ----------------
	/** Stats of one piece for a region (0-based index) / tier / slot. */
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment")
	static FAPEquipmentStats GetEquipmentStats(int32 RegionIndex, EAPEquipmentTier Tier, EAPEquipmentSlot Slot);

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

	/** Recommended mana cost (% of base MaxMana) for a skill's TOTAL multiplier: 2 + 2 * Multiplier/100. */
	UFUNCTION(BlueprintPure, Category = "RPG|Combat")
	static float GetRecommendedManaCostPercent(float TotalMultiplierPercent);
};
