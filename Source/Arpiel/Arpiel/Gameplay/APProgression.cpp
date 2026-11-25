#include "Arpiel/Gameplay/APProgression.h"
#include "Arpiel/Item/APEquipmentEnhancementRow.h"
#include "Arpiel/Item/APEquipmentItemRow.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Engine/DataTable.h"

namespace APProgressionPrivate
{
	static float SafeDiv(float A, float B) { return FMath::IsNearlyZero(B) ? 0.0f : A / B; }

	static float GetSlotWeight(const UAPProgressionSettings* S, EAPEquipmentSlot Slot)
	{
		const int32 Index = static_cast<int32>(Slot);
		return S->EquipmentSlotWeights.IsValidIndex(Index) ? S->EquipmentSlotWeights[Index] : 0.0f;
	}

	static float GetSlotManaWeight(const UAPProgressionSettings* S, EAPEquipmentSlot Slot)
	{
		const int32 Index = static_cast<int32>(Slot);
		return S->EquipmentSlotManaWeights.IsValidIndex(Index) ? S->EquipmentSlotManaWeights[Index] : 0.0f;
	}

	/** Row of the enhancement table whose EnhancementLevel matches, or nullptr (no table / no row). */
	static const FAPEquipmentEnhancementRow* FindEnhancementRow(int32 EnhancementLevel)
	{
		const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();
		if (S->EquipmentEnhancementTable.IsNull()) return nullptr;
		const UDataTable* Table = S->EquipmentEnhancementTable.LoadSynchronous();
		if (!Table || Table->GetRowStruct() != FAPEquipmentEnhancementRow::StaticStruct()) return nullptr;
		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const FAPEquipmentEnhancementRow* Row = reinterpret_cast<const FAPEquipmentEnhancementRow*>(Pair.Value);
			if (Row && Row->EnhancementLevel == EnhancementLevel) return Row;
		}
		return nullptr;
	}

	static float RoundToTenth(float Value) { return FMath::RoundToFloat(Value * 10.0f) / 10.0f; }

	static void FinalizeCombatPower(const UAPProgressionSettings* S, FAPEquipmentStats& Stats)
	{
		// Crit-neutral contribution, so pieces compare cleanly in tooltips. MaxMana is not part of combat power.
		Stats.CombatPower = FMath::RoundToFloat(Stats.GetAttack() * S->AttackWeight + Stats.MaxHealth * S->HealthWeight + Stats.Defense * S->DefenseWeight);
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
	PlayerMaxManaCurve   = FAPLevelStatCurve(300.0f, 45.763f); // Lv60 3000 (2026-11-23: 500->5000 -> 300->3000)

	// Regions: 10 of every 12 levels from main quests, the rest from monsters.
	auto AddRegion = [this](const TCHAR* Name, int32 Start, int32 End, float QuestLevels, float GearPower, float GearMaxMana, float AccessoryCrit, float WeaponCritDamage)
	{
		FAPRegionData& R = Regions.AddDefaulted_GetRef();
		R.DisplayName = FText::FromString(Name);
		R.StartLevel = Start;
		R.EndLevel = End;
		R.QuestLevels = QuestLevels;
		R.GearPower = GearPower;
		R.GearMaxMana = GearMaxMana;
		R.AccessoryCriticalChance = AccessoryCrit;
		R.WeaponCriticalDamage = WeaponCritDamage;
	};
	// Every region is 25% stronger at +0. With the enhancement curve below,
	// previous-region +10 == next-region +0 and +12 ~= next-region +2~3.
	// Same numbers as Reference/ItemDataTables/DT_Equipment.csv.
	AddRegion(TEXT("Region 1"), 1, 13, 10.0f, 5500.0f, 86.0f, 2.0f, 6.0f);
	AddRegion(TEXT("Region 2"), 13, 25, 10.0f, 6875.0f, 169.0f, 3.0f, 9.0f);
	AddRegion(TEXT("Region 3"), 25, 36, 9.0f, 8594.0f, 244.0f, 4.0f, 12.0f);
	AddRegion(TEXT("Region 4"), 36, 48, 10.0f, 10742.0f, 326.0f, 5.0f, 15.0f);
	AddRegion(TEXT("Region 5"), 48, 60, 10.0f, 13428.0f, 409.0f, 6.0f, 18.0f);
	AddRegion(TEXT("Endgame"), 60, 60, 0.0f, 16785.0f, 450.0f, 8.0f, 24.0f);

	// Weapon > Head = Top = Bottom = Shoes > Accessory
	EquipmentSlotWeights = { 0.30f, 0.15f, 0.15f, 0.15f, 0.15f, 0.10f };
	// MaxMana: Head 35%, Top 20%, Bottom 15%, Accessory 30% (weapons and shoes give none).
	EquipmentSlotManaWeights = { 0.0f, 0.35f, 0.20f, 0.15f, 0.0f, 0.30f };
	// Same as DT_EquipmentEnhancement.csv. Bigger steps at +3 / +6 / +9 (tier up).
	EquipmentEnhancementMultipliers = { 1.000f, 1.015f, 1.030f, 1.055f, 1.075f, 1.095f, 1.125f, 1.150f, 1.175f, 1.215f, 1.250f, 1.280f, 1.310f };

	// Hit counts are for the player's BASIC attack at equal level; skills are expected to do most of the work.
	// 2026-11-24 lowered (was 20/100/300 hits, 4/7/10% HP per hit): packs of 5+ normals killed geared players in ~6s.
	NormalEnemy.BasicHitsToKill = 8.0f;
	NormalEnemy.HitPercentOfPlayerHealth = 2.0f;
	NormalEnemy.DefenseRatio = 0.4f;
	NormalEnemy.SkillDamageMultiplier = 2.0f;
	NormalEnemy.ExperienceRewardRatio = 0.005f;

	EliteEnemy.BasicHitsToKill = 50.0f;
	EliteEnemy.HitPercentOfPlayerHealth = 4.5f;
	EliteEnemy.DefenseRatio = 0.6f;
	EliteEnemy.SkillDamageMultiplier = 2.5f;
	EliteEnemy.ExperienceRewardRatio = 0.03f;

	BossEnemy.BasicHitsToKill = 180.0f;
	BossEnemy.HitPercentOfPlayerHealth = 7.0f;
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
	const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();

	float Mana = 0.0f;
	GetPlayerBaseStats(InLevel, OutAttack, OutMaxHealth, OutDefense, Mana);

	// A player who follows the main path starts a region at +0 and reaches +12 at its end.
	int32 RegionIndex = 0;
	for (int32 Index = 0; Index < S->Regions.Num(); ++Index)
	{
		if (InLevel >= S->Regions[Index].StartLevel) RegionIndex = Index;
	}
	FAPRegionData Region;
	if (!GetRegionData(RegionIndex, Region)) return;
	const int32 RegionSpan = FMath::Max(1, Region.EndLevel - Region.StartLevel);
	const int32 EnhancementLevel = FMath::Clamp(FMath::FloorToInt(12.0f * (InLevel - Region.StartLevel) / RegionSpan), 0, 12);
	for (int32 SlotIndex = 0; SlotIndex <= static_cast<int32>(EAPEquipmentSlot::Accessory); ++SlotIndex)
	{
		// The on-pace player wears the accessory that matches their class, so only the larger attack counts.
		const FAPEquipmentStats Stats = GetEquipmentStats(RegionIndex, EnhancementLevel, static_cast<EAPEquipmentSlot>(SlotIndex));
		OutAttack += Stats.GetAttack();
		OutMaxHealth += Stats.MaxHealth;
		OutDefense += Stats.Defense;
	}
}

// ---------------- Equipment ----------------

FAPEquipmentStats UAPProgressionLibrary::GetEquipmentStats(int32 RegionIndex, int32 EnhancementLevel, EAPEquipmentSlot Slot, EAPEquipmentAttackType AccessoryAttackType)
{
	using namespace APProgressionPrivate;
	const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();
	FAPEquipmentStats Stats;

	FAPRegionData Region;
	if (!GetRegionData(RegionIndex, Region))
	{
		return Stats;
	}

	// Build the +0 piece, then scale it exactly like a DataTable item.
	const float SlotPower = Region.GearPower * GetSlotWeight(S, Slot);
	Stats.MaxMana = FMath::FloorToFloat(Region.GearMaxMana * GetSlotManaWeight(S, Slot));
	switch (Slot)
	{
	case EAPEquipmentSlot::Weapon:
	{
		const float Attack = FMath::FloorToFloat(SafeDiv(SlotPower, S->AttackWeight));
		Stats.PhysicalAttack = Attack;
		Stats.MagicAttack = Attack;
		Stats.CriticalDamage = Region.WeaponCriticalDamage;
		break;
	}
	case EAPEquipmentSlot::Accessory:
	{
		const float Attack = FMath::FloorToFloat(SafeDiv(SlotPower * S->AccessoryAttackShare, S->AttackWeight));
		if (AccessoryAttackType == EAPEquipmentAttackType::Magic || AccessoryAttackType == EAPEquipmentAttackType::Both) Stats.MagicAttack = Attack;
		if (AccessoryAttackType != EAPEquipmentAttackType::Magic) Stats.PhysicalAttack = Attack;
		Stats.MaxHealth = FMath::FloorToFloat(SafeDiv(SlotPower * (1.0f - S->AccessoryAttackShare), S->HealthWeight));
		Stats.CriticalChance = Region.AccessoryCriticalChance;
		break;
	}
	default: // Head / UpperBody / LowerBody / Shoes
		Stats.MaxHealth = FMath::FloorToFloat(SafeDiv(SlotPower * S->ArmorHealthShare, S->HealthWeight));
		Stats.Defense = FMath::FloorToFloat(SafeDiv(SlotPower * (1.0f - S->ArmorHealthShare), S->DefenseWeight));
		break;
	}
	return ScaleEquipmentStats(Stats, EnhancementLevel);
}

FAPEquipmentStats UAPProgressionLibrary::GetItemEquipmentStats(const UAPItemDataAsset* Item, int32 EnhancementLevel)
{
	if (!Item || !Item->IsEquipment()) return FAPEquipmentStats();

	FAPEquipmentItemRow Row;
	if (Item->GetEquipmentRowData(Row))
	{
		return ScaleEquipmentStats(Row.GetBaseStats(), EnhancementLevel);
	}
	// No row assigned: old formula path. Accessories without a row keep the legacy behaviour (attack on both sides).
	return GetEquipmentStats(Item->RegionIndex, EnhancementLevel, Item->EquipmentSlot, EAPEquipmentAttackType::Both);
}

FAPEquipmentStats UAPProgressionLibrary::ScaleEquipmentStats(const FAPEquipmentStats& BaseStats, int32 EnhancementLevel)
{
	using namespace APProgressionPrivate;
	const float M = GetEquipmentEnhancementMultiplier(EnhancementLevel);
	FAPEquipmentStats Stats;
	Stats.PhysicalAttack = FMath::FloorToFloat(BaseStats.PhysicalAttack * M);
	Stats.MagicAttack = FMath::FloorToFloat(BaseStats.MagicAttack * M);
	Stats.MaxHealth = FMath::FloorToFloat(BaseStats.MaxHealth * M);
	Stats.MaxMana = FMath::FloorToFloat(BaseStats.MaxMana * M);
	Stats.Defense = FMath::FloorToFloat(BaseStats.Defense * M);
	Stats.CriticalChance = RoundToTenth(BaseStats.CriticalChance * M);
	Stats.CriticalDamage = RoundToTenth(BaseStats.CriticalDamage * M);
	FinalizeCombatPower(GetDefault<UAPProgressionSettings>(), Stats);
	return Stats;
}

float UAPProgressionLibrary::GetEquipmentEnhancementMultiplier(int32 EnhancementLevel)
{
	const int32 Level = FMath::Clamp(EnhancementLevel, 0, 12);
	if (const FAPEquipmentEnhancementRow* Row = APProgressionPrivate::FindEnhancementRow(Level))
	{
		return FMath::Max(0.0f, Row->StatMultiplier);
	}
	const TArray<float>& Multipliers = GetDefault<UAPProgressionSettings>()->EquipmentEnhancementMultipliers;
	return Multipliers.IsValidIndex(Level) ? Multipliers[Level] : 1.0f;
}

int32 UAPProgressionLibrary::GetRequiredGemCount(int32 EnhancementLevel)
{
	if (!CanEnhanceEquipment(EnhancementLevel)) return 0;
	const FAPEquipmentEnhancementRow* Row = APProgressionPrivate::FindEnhancementRow(EnhancementLevel + 1);
	return Row ? FMath::Max(0, Row->GemCount) : 1;
}

EAPEquipmentTier UAPProgressionLibrary::GetEquipmentTierForEnhancementLevel(int32 EnhancementLevel)
{
	const int32 Level = FMath::Clamp(EnhancementLevel, 0, 12);
	if (Level <= 2) return EAPEquipmentTier::Basic;
	if (Level <= 5) return EAPEquipmentTier::Intermediate;
	if (Level <= 8) return EAPEquipmentTier::Advanced;
	return EAPEquipmentTier::Master;
}

EAPEnhancementGemGrade UAPProgressionLibrary::GetRequiredGemGrade(int32 EnhancementLevel)
{
	// The material belongs to the level being reached: +2 -> +3 consumes a 중급 gem.
	const int32 Level = FMath::Clamp(EnhancementLevel + 1, 0, 12);
	if (const FAPEquipmentEnhancementRow* Row = APProgressionPrivate::FindEnhancementRow(Level))
	{
		return Row->RequiredGemGrade;
	}
	if (Level <= 2) return EAPEnhancementGemGrade::Lower;
	if (Level <= 5) return EAPEnhancementGemGrade::Middle;
	if (Level <= 8) return EAPEnhancementGemGrade::Upper;
	return EAPEnhancementGemGrade::Supreme;
}

bool UAPProgressionLibrary::CanEnhanceEquipment(int32 EnhancementLevel)
{
	return EnhancementLevel >= 0 && EnhancementLevel < 12;
}

FText UAPProgressionLibrary::GetEnhancedEquipmentDisplayName(const FText& BaseItemName, int32 RegionIndex, int32 EnhancementLevel)
{
	FAPRegionData Region;
	const FText RegionName = GetRegionData(RegionIndex, Region) ? Region.DisplayName : FText::GetEmpty();
	const EAPEquipmentTier Tier = GetEquipmentTierForEnhancementLevel(EnhancementLevel);
	const FText TierName = StaticEnum<EAPEquipmentTier>()->GetDisplayNameTextByValue(static_cast<int64>(Tier));
	return FText::Format(NSLOCTEXT("APProgression", "EnhancedEquipmentName", "{0} {1}의 {2}"), TierName, RegionName, BaseItemName);
}

// ---------------- Classes ----------------

EAPWeaponType UAPProgressionLibrary::GetWeaponTypeForClass(EAPCharacterClass CharacterClass)
{
	switch (CharacterClass)
	{
	case EAPCharacterClass::Mage:     return EAPWeaponType::Ruler;
	case EAPCharacterClass::Ninja:    return EAPWeaponType::Shuriken;
	case EAPCharacterClass::Healer:   return EAPWeaponType::Syringe;
	case EAPCharacterClass::Summoner: return EAPWeaponType::Lantern;
	default:                          return EAPWeaponType::None;
	}
}

EAPEquipmentAttackType UAPProgressionLibrary::GetPrimaryAttackTypeForClass(EAPCharacterClass CharacterClass)
{
	switch (CharacterClass)
	{
	case EAPCharacterClass::Ninja:
	case EAPCharacterClass::Healer:   return EAPEquipmentAttackType::Physical; // "hit the enemy before allies get hurt"
	case EAPCharacterClass::Mage:
	case EAPCharacterClass::Summoner: return EAPEquipmentAttackType::Magic;
	default:                          return EAPEquipmentAttackType::Both;
	}
}

bool UAPProgressionLibrary::CanClassUseWeapon(EAPCharacterClass CharacterClass, EAPWeaponType WeaponType)
{
	return WeaponType == EAPWeaponType::None || CharacterClass == EAPCharacterClass::None || GetWeaponTypeForClass(CharacterClass) == WeaponType;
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
	const UAPProgressionSettings* S = GetDefault<UAPProgressionSettings>();
	bOutCritical = FMath::FRand() * 100.0f < FMath::Clamp(CritChance, 0.0f, 100.0f);
	const float Base = FMath::Max(0.0f, Attack) * FMath::Max(0.0f, MultiplierPercent) / 100.0f;
	const float CriticalMultiplier = bOutCritical ? FMath::Max(100.0f, CritDamage) / 100.0f : 1.0f;
	const float ScaledDamage = Base * CriticalMultiplier * S->PlayerDamageNumberMultiplier;
	return FMath::Max(0.0f, ScaledDamage + FMath::RandRange(-S->PlayerDamageFlatVariance, S->PlayerDamageFlatVariance));
}

float UAPProgressionLibrary::GetPlayerDamageNumberMultiplier()
{
	return GetDefault<UAPProgressionSettings>()->PlayerDamageNumberMultiplier;
}

float UAPProgressionLibrary::GetRecommendedManaCostPercent(float TotalMultiplierPercent)
{
	return 2.0f + 2.0f * FMath::Max(0.0f, TotalMultiplierPercent) / 100.0f;
}
