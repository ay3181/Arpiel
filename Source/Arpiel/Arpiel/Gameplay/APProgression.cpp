#include "Arpiel/Gameplay/APProgression.h"

namespace APProgressionPrivate
{
	static float SafeDiv(float A, float B) { return FMath::IsNearlyZero(B) ? 0.0f : A / B; }

	static float GetSlotWeight(const UAPProgressionSettings* S, EAPEquipmentSlot Slot)
	{
		const int32 Index = static_cast<int32>(Slot);
		return S->EquipmentSlotWeights.IsValidIndex(Index) ? S->EquipmentSlotWeights[Index] : 0.0f;
	}

	static float CritFactor(float CritChance, float CritDamage)
	{
		return 1.0f + FMath::Clamp(CritChance, 0.0f, 100.0f) / 100.0f * FMath::Max(0.0f, CritDamage - 100.0f) / 100.0f;
	}

	/** Cumulative EXP at a fractional level (e.g. 5.5 = Lv5 plus half of Lv5->6). */
	static double CumulativeExperience(float FractionalLevel)
	{
		const int32 Whole = FMath::Max(1, FMath::FloorToInt(FractionalLevel));
		const float Fraction = FMath::Max(0.0f, FractionalLevel - Whole);
		return static_cast<double>(UAPProgressionLibrary::GetTotalExperienceToLevel(Whole))
			+ Fraction * UAPProgressionLibrary::GetRequiredExperience(Whole);
	}
}

UAPProgressionSettings::UAPProgressionSettings()
{
	// Player: same Lv1/Lv60 values as the ZZZ-average agent, but smooth (no promotion steps).
	PlayerMaxHealthCurve = FAPLevelStatCurve(640.0f, 123.0f);  // Lv60 7897
	PlayerAttackCurve    = FAPLevelStatCurve(120.0f, 11.51f);  // Lv60 799
	PlayerDefenseCurve   = FAPLevelStatCurve(49.0f, 9.32f);    // Lv60 598
	PlayerMaxManaCurve   = FAPLevelStatCurve(100.0f, 15.254f); // Lv60 1000

	// Regions: 10 of every 12 levels from main quests, the rest from monsters.
	auto AddRegion = [this](const TCHAR* Name, int32 Start, int32 End, float QuestLevels, float GearPower)
	{
		FAPRegionData& R = Regions.AddDefaulted_GetRef();
		R.DisplayName = FText::FromString(Name);
		R.StartLevel = Start;
		R.EndLevel = End;
		R.QuestLevels = QuestLevels;
		R.GearPower = GearPower;
	};
	AddRegion(TEXT("Region 1"), 1, 13, 10.0f, 5500.0f);
	AddRegion(TEXT("Region 2"), 13, 25, 10.0f, 13500.0f);
	AddRegion(TEXT("Region 3"), 25, 36, 9.0f, 21500.0f);
	AddRegion(TEXT("Region 4"), 36, 48, 10.0f, 29500.0f);
	AddRegion(TEXT("Region 5"), 48, 60, 10.0f, 41000.0f);
	AddRegion(TEXT("Endgame"), 60, 60, 0.0f, 58000.0f);

	// Weapon > Head = Top = Bottom = Shoes > Accessory
	EquipmentSlotWeights = { 0.30f, 0.15f, 0.15f, 0.15f, 0.15f, 0.10f };
	// Spread kept under the region-to-region gap so region N+1 Basic > region N Master.
	EquipmentTierMultipliers = { 0.88f, 0.96f, 1.04f, 1.12f };

	// Hit counts are for the player's BASIC attack at equal level; skills are expected to do most of the work.
	NormalEnemy.BasicHitsToKill = 20.0f;
	NormalEnemy.HitPercentOfPlayerHealth = 4.0f;
	NormalEnemy.DefenseRatio = 0.4f;
	NormalEnemy.SkillDamageMultiplier = 2.0f;
	NormalEnemy.ExperienceRewardRatio = 0.005f;

	EliteEnemy.BasicHitsToKill = 100.0f;
	EliteEnemy.HitPercentOfPlayerHealth = 7.0f;
	EliteEnemy.DefenseRatio = 0.6f;
	EliteEnemy.SkillDamageMultiplier = 2.5f;
	EliteEnemy.ExperienceRewardRatio = 0.03f;

	BossEnemy.BasicHitsToKill = 300.0f;
	BossEnemy.HitPercentOfPlayerHealth = 10.0f;
	BossEnemy.DefenseRatio = 0.8f;
	BossEnemy.SkillDamageMultiplier = 3.0f;
	BossEnemy.ExperienceRewardRatio = 0.15f;
}

float UAPProgressionSettings::GetToughnessHealthMultiplier(EAPEnemyToughness Toughness) const
{
	switch (Toughness)
	{
	case EAPEnemyToughness::Frail:  return FrailHealthMultiplier;
	case EAPEnemyToughness::Sturdy: return SturdyHealthMultiplier;
	default:                        return 1.0f;
	}
}

const FAPEnemyRankStats& UAPProgressionSettings::GetEnemyRankStats(EAPEnemyRank Rank) const
{
	switch (Rank)
	{
	case EAPEnemyRank::Elite: return EliteEnemy;
	case EAPEnemyRank::Boss:  return BossEnemy;
	default:                  return NormalEnemy;
	}
}

// ---------------- Experience ----------------

int32 UAPProgressionLibrary::GetRequiredExperience(int32 InLevel)
{
	const UAPProgressionSettings* Settings = GetDefault<UAPProgressionSettings>();
	const float L = static_cast<float>(FMath::Max(1, InLevel));
	const float Raw = Settings->ExperienceBase + Settings->ExperienceCoefficient * FMath::Pow(L, Settings->ExperienceExponent);
	const int32 Step = FMath::Max(1, Settings->ExperienceRounding);
	return FMath::Max(1, FMath::RoundToInt(Raw / Step) * Step);
}

int64 UAPProgressionLibrary::GetTotalExperienceToLevel(int32 TargetLevel)
{
	int64 Total = 0;
	for (int32 L = 1; L < TargetLevel; ++L)
	{
		Total += GetRequiredExperience(L);
	}
	return Total;
}

bool UAPProgressionLibrary::GetRegionData(int32 RegionIndex, FAPRegionData& OutRegion)
{
	const UAPProgressionSettings* Settings = GetDefault<UAPProgressionSettings>();
	if (!Settings->Regions.IsValidIndex(RegionIndex)) return false;
	OutRegion = Settings->Regions[RegionIndex];
	return true;
}

int32 UAPProgressionLibrary::GetQuestExperienceReward(int32 RegionIndex, int32 QuestIndex, int32 QuestCount)
{
	FAPRegionData Region;
	if (!GetRegionData(RegionIndex, Region) || QuestCount <= 0 || QuestIndex < 0 || QuestIndex >= QuestCount)
	{
		return 0;
	}

	const float MaxLevel = static_cast<float>(GetDefault<UAPProgressionSettings>()->PlayerMaxLevel);
	const float LevelsPerQuest = Region.QuestLevels / QuestCount;
	const float From = FMath::Min(MaxLevel, Region.StartLevel + LevelsPerQuest * QuestIndex);
	const float To = FMath::Min(MaxLevel, Region.StartLevel + LevelsPerQuest * (QuestIndex + 1));
	const double Exp = APProgressionPrivate::CumulativeExperience(To) - APProgressionPrivate::CumulativeExperience(From);
	return FMath::Max(0, FMath::RoundToInt(static_cast<float>(Exp / 10.0)) * 10);
}

// ---------------- Player stats / combat power ----------------

void UAPProgressionLibrary::GetPlayerBaseStats(int32 InLevel, float& OutAttack, float& OutMaxHealth, float& OutDefense, float& OutMaxMana)
{
	const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();
	const int32 L = FMath::Clamp(InLevel, 1, S->PlayerMaxLevel);
	OutAttack = S->PlayerAttackCurve.Evaluate(L);
	OutMaxHealth = S->PlayerMaxHealthCurve.Evaluate(L);
	OutDefense = S->PlayerDefenseCurve.Evaluate(L);
	OutMaxMana = S->PlayerMaxManaCurve.Evaluate(L);
}

float UAPProgressionLibrary::CalculateCombatPower(float Attack, float MaxHealth, float Defense, float CritChance, float CritDamage)
{
	const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();
	const float Power = Attack * S->AttackWeight * APProgressionPrivate::CritFactor(CritChance, CritDamage)
		+ MaxHealth * S->HealthWeight
		+ Defense * S->DefenseWeight;
	return FMath::RoundToFloat(FMath::Max(0.0f, Power));
}

void UAPProgressionLibrary::GetExpectedPlayerStats(int32 InLevel, float& OutAttack, float& OutMaxHealth, float& OutDefense)
{
	using namespace APProgressionPrivate;
	const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();

	float Mana = 0.0f;
	GetPlayerBaseStats(InLevel, OutAttack, OutMaxHealth, OutDefense, Mana);

	// Gear covers whatever is missing to reach Level * ExpectedCombatPowerPerLevel (levels above the cap keep rising: hard content).
	const float GearPower = FMath::Max(0.0f, FMath::Max(1, InLevel) * S->ExpectedCombatPowerPerLevel - CalculateCombatPower(OutAttack, OutMaxHealth, OutDefense));

	const float Weapon = GetSlotWeight(S, EAPEquipmentSlot::Weapon);
	const float Accessory = GetSlotWeight(S, EAPEquipmentSlot::Accessory);
	const float Armor = GetSlotWeight(S, EAPEquipmentSlot::Head) + GetSlotWeight(S, EAPEquipmentSlot::UpperBody)
		+ GetSlotWeight(S, EAPEquipmentSlot::LowerBody) + GetSlotWeight(S, EAPEquipmentSlot::Shoes);

	OutAttack += SafeDiv(GearPower * (Weapon + Accessory * S->AccessoryAttackShare), S->AttackWeight);
	OutMaxHealth += SafeDiv(GearPower * (Armor * S->ArmorHealthShare + Accessory * (1.0f - S->AccessoryAttackShare)), S->HealthWeight);
	OutDefense += SafeDiv(GearPower * Armor * (1.0f - S->ArmorHealthShare), S->DefenseWeight);
}

// ---------------- Equipment ----------------

FAPEquipmentStats UAPProgressionLibrary::GetEquipmentStats(int32 RegionIndex, EAPEquipmentTier Tier, EAPEquipmentSlot Slot)
{
	using namespace APProgressionPrivate;
	const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();
	FAPEquipmentStats Stats;

	FAPRegionData Region;
	const int32 TierIndex = static_cast<int32>(Tier);
	if (!GetRegionData(RegionIndex, Region) || !S->EquipmentTierMultipliers.IsValidIndex(TierIndex))
	{
		return Stats;
	}

	const float SlotPower = Region.GearPower * S->EquipmentTierMultipliers[TierIndex] * GetSlotWeight(S, Slot);
	switch (Slot)
	{
	case EAPEquipmentSlot::Weapon:
		Stats.Attack = FMath::FloorToFloat(SafeDiv(SlotPower, S->AttackWeight));
		break;
	case EAPEquipmentSlot::Accessory:
		Stats.Attack = FMath::FloorToFloat(SafeDiv(SlotPower * S->AccessoryAttackShare, S->AttackWeight));
		Stats.MaxHealth = FMath::FloorToFloat(SafeDiv(SlotPower * (1.0f - S->AccessoryAttackShare), S->HealthWeight));
		break;
	default: // Head / UpperBody / LowerBody / Shoes
		Stats.MaxHealth = FMath::FloorToFloat(SafeDiv(SlotPower * S->ArmorHealthShare, S->HealthWeight));
		Stats.Defense = FMath::FloorToFloat(SafeDiv(SlotPower * (1.0f - S->ArmorHealthShare), S->DefenseWeight));
		break;
	}
	// Crit-neutral contribution, so pieces compare cleanly in tooltips.
	Stats.CombatPower = FMath::RoundToFloat(Stats.Attack * S->AttackWeight + Stats.MaxHealth * S->HealthWeight + Stats.Defense * S->DefenseWeight);
	return Stats;
}

// ---------------- Combat ----------------

float UAPProgressionLibrary::GetDefenseLevelFactor(int32 InLevel)
{
	const float L = static_cast<float>(FMath::Max(1, InLevel));
	return 0.1551f * L * L + 3.141f * L + 47.2f;
}

float UAPProgressionLibrary::ApplyDefense(float RawDamage, float Defense, int32 DefenderLevel)
{
	const float K = GetDefenseLevelFactor(DefenderLevel);
	return RawDamage * (K / (K + FMath::Max(0.0f, Defense)));
}

float UAPProgressionLibrary::GetLevelGapDamageMultiplier(int32 AttackerLevel, int32 DefenderLevel)
{
	const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();
	const int32 Gap = DefenderLevel - AttackerLevel;
	if (Gap <= 0 || AttackerLevel <= 0) return 1.0f;
	return FMath::Max(S->LevelGapMinDamageMultiplier, 1.0f - S->LevelGapDamagePenaltyPerLevel * Gap);
}

float UAPProgressionLibrary::RollHitDamage(float Attack, float MultiplierPercent, float CritChance, float CritDamage, bool& bOutCritical)
{
	bOutCritical = FMath::FRand() * 100.0f < FMath::Clamp(CritChance, 0.0f, 100.0f);
	const float Base = FMath::Max(0.0f, Attack) * FMath::Max(0.0f, MultiplierPercent) / 100.0f;
	return bOutCritical ? Base * FMath::Max(100.0f, CritDamage) / 100.0f : Base;
}

float UAPProgressionLibrary::GetRecommendedManaCostPercent(float TotalMultiplierPercent)
{
	return 2.0f + 2.0f * FMath::Max(0.0f, TotalMultiplierPercent) / 100.0f;
}
