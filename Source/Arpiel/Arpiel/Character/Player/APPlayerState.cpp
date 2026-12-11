#include "Arpiel/Character/Player/APPlayerState.h"

#include "AbilitySystemComponent.h"
#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"
#include "Arpiel/Item/APEquipmentComponent.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APQuickslotComponent.h"
#include "Arpiel/Gameplay/APSkillQuickslotComponent.h"
#include "Arpiel/MMO/Dungeon/APInstanceSubsystem.h"
#include "Arpiel/MMO/Progression/APQuestComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Texture2D.h"
#include "Arpiel/Item/APItemTableRows.h"
#include "Arpiel/UI/GameScreen/Damage/APDamageNumberComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

AAPPlayerState::AAPPlayerState()
{
	PrimaryActorTick.bCanEverTick = true;
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	Attributes = CreateDefaultSubobject<UAPAttributeSet>(TEXT("Attributes"));
	Inventory = CreateDefaultSubobject<UAPInventoryComponent>(TEXT("Inventory"));
	Equipment = CreateDefaultSubobject<UAPEquipmentComponent>(TEXT("Equipment"));
	Quickslots = CreateDefaultSubobject<UAPQuickslotComponent>(TEXT("Quickslots"));
	SkillQuickslots = CreateDefaultSubobject<UAPSkillQuickslotComponent>(TEXT("SkillQuickslots"));
	Quests = CreateDefaultSubobject<UAPQuestComponent>(TEXT("Quests"));
	// Health bars / party frames of other players read replicated attributes; update a little more often than the default.
	SetNetUpdateFrequency(30.0f);
}
void AAPPlayerState::BeginPlay()
{
	Super::BeginPlay();
	if (Equipment) Equipment->OnEquipmentChanged.AddUObject(this, &AAPPlayerState::HandleEquipmentChanged);
	InitializeAbilitySystem(GetPawn());
}
void AAPPlayerState::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	// All stat changes are server authoritative; clients receive them through attribute replication.
	if (!HasAuthority()) return;
	UpdateCombatState(); UpdateTownRegeneration(DeltaTime); UpdateManaRegeneration(DeltaTime);
	DailyRefreshElapsed += DeltaTime;
	if (DailyRefreshElapsed >= 30.0f) { DailyRefreshElapsed = 0.0f; RefreshDailyCounters(); }
}
UAbilitySystemComponent* AAPPlayerState::GetAbilitySystemComponent() const { return AbilitySystemComponent; }
UAPItemDataAsset* AAPPlayerState::ResolveItemDataTableRow(const FDataTableRowHandle& ItemRow)
{
	// The GameInstance owns the shared definitions so they survive map transitions.
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) return GameInstance->ResolveItemDataTableRow(ItemRow);

	// Fallback (no APGameInstance configured): per-PlayerState cache.
	const UDataTable* Table = ItemRow.DataTable;
	if (!Table || ItemRow.RowName.IsNone()) return nullptr;

	const FString CacheKey = FString::Printf(TEXT("%s|%s"), *Table->GetPathName(), *ItemRow.RowName.ToString());
	if (const TObjectPtr<UAPItemDataAsset>* Existing = RuntimeTableItems.Find(CacheKey)) return Existing->Get();

	UAPItemDataAsset* RuntimeItem = NewObject<UAPItemDataAsset>(this, NAME_None, RF_Transient);
	if (Table->GetRowStruct() == FAPConsumableItemRow::StaticStruct())
	{
		if (!Table->FindRow<FAPConsumableItemRow>(ItemRow.RowName, TEXT("AAPPlayerState::ResolveItemDataTableRow"), false)) return nullptr;
		RuntimeItem->Category = EAPItemCategory::Consumable;
		RuntimeItem->ConsumableRow = ItemRow;
	}
	else if (Table->GetRowStruct() == FAPEquipmentItemRow::StaticStruct())
	{
		if (!Table->FindRow<FAPEquipmentItemRow>(ItemRow.RowName, TEXT("AAPPlayerState::ResolveItemDataTableRow"), false)) return nullptr;
		RuntimeItem->Category = EAPItemCategory::Equipment;
		RuntimeItem->EquipmentRow = ItemRow;
	}
	else
	{
		return nullptr;
	}

	RuntimeTableItems.Add(CacheKey, RuntimeItem);
	return RuntimeItem;
}
void AAPPlayerState::InitializeAbilitySystem(AActor* AvatarActor)
{
	if (!AbilitySystemComponent) return;
	AbilitySystemComponent->InitAbilityActorInfo(this, AvatarActor ? AvatarActor : this);
	BindAttributeDelegates(); GrantDefaultAbilities();
	if (HasAuthority() && !bHasRestoredRuntimeState) { ApplyLevelStats(!bLevelStatsInitialized); bLevelStatsInitialized = true; }
	// Offline/standalone play keeps the original GameInstance snapshot across OpenLevel.
	// Networked games restore from the server-side save instead (AAPGameMode::PostLogin -> ImportSaveData).
	if (HasAuthority() && GetNetMode() == NM_Standalone)
	{
		if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>(); GameInstance && GameInstance->HasPendingPlayerState())
		{
			GameInstance->RestorePlayerStateIfPending(this);
			bHasRestoredRuntimeState = true;
		}
	}
	if (HasAuthority() && SkillQuickslots) SkillQuickslots->AutoAssignUnlockedSkills();
	OnHealthChanged(GetHealth(), GetMaxHealth()); OnManaChanged(GetMana(), GetMaxMana());
	OnExperienceChanged(FMath::RoundToInt(Attributes->GetExperience()), FMath::RoundToInt(Attributes->GetExperienceToNextLevel()));
}
void AAPPlayerState::EnterCombat(AActor* Source) { if (Source) CombatSources.Add(Source); UpdateCombatState(); }
void AAPPlayerState::ExitCombat(AActor* Source) { if (Source) CombatSources.Remove(Source); UpdateCombatState(); }
float AAPPlayerState::ReceiveDamage(float RawDamage, int32 AttackerLevel)
{
	if (!HasAuthority()) return 0.0f;
	// Higher-level attackers (hard content) hit harder: same multiplier as the player's penalty, inverted.
	const float GapMultiplier = AttackerLevel > 0 ? 1.0f / UAPProgressionLibrary::GetLevelGapDamageMultiplier(GetCharacterLevel(), AttackerLevel) : 1.0f;
	return ApplyDamageWithDefense(RawDamage * GapMultiplier);
}
void AAPPlayerState::SetPersistentProgress(int32 InGold, int32 InUnspentStatPoints, int32 InSkillPoints)
{
	if (!HasAuthority()) return;
	Gold = FMath::Max(0, InGold);
	UnspentStatPoints = FMath::Max(0, InUnspentStatPoints);
	SkillPoints = FMath::Max(0, InSkillPoints);
	OnGoldChanged.Broadcast(Gold);
}
void AAPPlayerState::AddGold(int32 Amount)
{
	if (!HasAuthority()) return;
	const int32 PreviousGold = Gold;
	Gold = static_cast<int32>(FMath::Clamp(static_cast<int64>(Gold) + Amount, int64(0), static_cast<int64>(MAX_int32)));
	if (Gold > PreviousGold)
	{
		if (AAPGameState* State = GetWorld()->GetGameState<AAPGameState>()) State->RegisterGoldEarned(Gold - PreviousGold);
		UAPInstanceSubsystem::NotifyEarned(this, Gold - PreviousGold, 0);
	}
	if (Gold != PreviousGold) OnGoldChanged.Broadcast(Gold);
}
void AAPPlayerState::OnRep_Gold()
{
	OnGoldChanged.Broadcast(Gold);
}
void AAPPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AAPPlayerState, Gold, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AAPPlayerState, UnspentStatPoints, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AAPPlayerState, SkillPoints, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AAPPlayerState, UltimateGauge, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AAPPlayerState, bSkillUnlocksEnabled, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AAPPlayerState, Friends, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AAPPlayerState, DailyEntries, COND_OwnerOnly);
	DOREPLIFETIME(AAPPlayerState, ActiveDungeonId);
	DOREPLIFETIME(AAPPlayerState, ActiveInstancePackage);
	DOREPLIFETIME(AAPPlayerState, CharacterClass);
	DOREPLIFETIME(AAPPlayerState, bIsInCombat);
	DOREPLIFETIME(AAPPlayerState, FamilyName);
	DOREPLIFETIME(AAPPlayerState, GivenName);
	DOREPLIFETIME(AAPPlayerState, CharacterRow);
	DOREPLIFETIME(AAPPlayerState, GuildName);
	DOREPLIFETIME(AAPPlayerState, GuildRank);
	DOREPLIFETIME(AAPPlayerState, PartyId);
	DOREPLIFETIME(AAPPlayerState, bIsPartyLeader);
}
void AAPPlayerState::SetCharacterClass(EAPCharacterClass NewClass)
{
	if (CharacterClass == NewClass) return;
	if (!HasAuthority()) { ServerSetCharacterClass(NewClass); return; }
	CharacterClass = NewClass;
	// The usable skill list changed: drop other-class skills from the quickslots, then register the new class's unlocked skills.
	if (SkillQuickslots)
	{
		SkillQuickslots->RemoveUnavailableSkills();
		SkillQuickslots->AutoAssignUnlockedSkills();
	}
	BroadcastProfileChanged();
}
int32 AAPPlayerState::GetMaxLevel() const { return GetDefault<UAPProgressionSettings>()->PlayerMaxLevel; }
int32 AAPPlayerState::GetCharacterLevel() const { return Attributes ? FMath::Max(1, FMath::RoundToInt(Attributes->GetLevel())) : 1; }
float AAPPlayerState::GetCombatPower() const
{
	if (!Attributes) return 0.0f;
	const float Attack = FMath::Max(Attributes->GetPhysicalAttack(), Attributes->GetMagicAttack());
	return UAPProgressionLibrary::CalculateCombatPower(Attack, Attributes->GetMaxHealth(), Attributes->GetDefense(), Attributes->GetCriticalChance(), Attributes->GetCriticalDamage());
}
void AAPPlayerState::RestoreHealth(float Amount) { if (HasAuthority() && Amount > 0.0f && !IsDead()) AbilitySystemComponent->ApplyModToAttribute(UAPAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, Amount); }
bool AAPPlayerState::SpendMana(float Amount)
{
	if (!HasAuthority() || Amount < 0.0f || IsDead() || Attributes->GetMana() < Amount) return false;
	AbilitySystemComponent->ApplyModToAttribute(UAPAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, -Amount); return true;
}
void AAPPlayerState::RestoreMana(float Amount) { if (HasAuthority() && Amount > 0.0f && !IsDead()) AbilitySystemComponent->ApplyModToAttribute(UAPAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, Amount); }
void AAPPlayerState::GainExperience(int32 Amount)
{
	if (!HasAuthority() || Amount <= 0 || IsDead()) return;
	if (FMath::RoundToInt(Attributes->GetLevel()) >= GetMaxLevel()) return;
	if (AAPGameState* State = GetWorld()->GetGameState<AAPGameState>()) State->RegisterExperienceEarned(Amount);
	UAPInstanceSubsystem::NotifyEarned(this, 0, Amount);
	float NewExperience = Attributes->GetExperience() + Amount;
	while (FMath::RoundToInt(Attributes->GetLevel()) < GetMaxLevel() && NewExperience >= Attributes->GetExperienceToNextLevel()) { NewExperience -= Attributes->GetExperienceToNextLevel(); LevelUp(); }
	if (FMath::RoundToInt(Attributes->GetLevel()) >= GetMaxLevel()) NewExperience = 0.0f;
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetExperienceAttribute(), NewExperience);
}
bool AAPPlayerState::IsDead() const { return Attributes && Attributes->GetHealth() <= 0.0f; }
float AAPPlayerState::GetHealth() const { return Attributes ? Attributes->GetHealth() : 0.0f; }
float AAPPlayerState::GetMaxHealth() const { return Attributes ? Attributes->GetMaxHealth() : 0.0f; }
float AAPPlayerState::GetMana() const { return Attributes ? Attributes->GetMana() : 0.0f; }
float AAPPlayerState::GetMaxMana() const { return Attributes ? Attributes->GetMaxMana() : 0.0f; }
float AAPPlayerState::GetExperience() const { return Attributes ? Attributes->GetExperience() : 0.0f; }
float AAPPlayerState::GetExperienceToNextLevel() const { return Attributes ? Attributes->GetExperienceToNextLevel() : 0.0f; }
float AAPPlayerState::ApplyDamageWithDefense(float RawDamage)
{
	if (RawDamage <= 0.0f || IsDead()) return 0.0f;
	// ZZZ-style: the defense constant grows with level, so ~600 DEF at Lv60 cuts damage ~43% (not ~86%).
	const float LevelFactor = GetDefenseLevelFactor(FMath::RoundToInt(Attributes->GetLevel()));
	const float FinalDamage = RawDamage * (LevelFactor / (LevelFactor + FMath::Max(0.0f, Attributes->GetDefense())));
	AbilitySystemComponent->ApplyModToAttribute(UAPAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, -FinalDamage); return FinalDamage;
}
void AAPPlayerState::LevelUp()
{
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetLevelAttribute(), Attributes->GetLevel() + 1.0f);
	ApplyLevelStats(true); // also sets ExperienceToNextLevel from the project EXP curve
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetManaAttribute(), Attributes->GetMaxMana());
	// Fires OnLevelUp on the server and every client (level-up VFX / UI for everyone nearby).
	MulticastLevelUp(FMath::RoundToInt(Attributes->GetLevel()));
	if (SkillQuickslots) SkillQuickslots->AutoAssignUnlockedSkills();
}
float AAPPlayerState::GetDefenseLevelFactor(int32 InLevel) const
{
	return UAPProgressionLibrary::GetDefenseLevelFactor(FMath::Clamp(InLevel, 1, GetMaxLevel()));
}
void AAPPlayerState::ApplyLevelStats(bool bRefillHealth)
{
	if (!AbilitySystemComponent || !Attributes || !HasAuthority()) return;
	const int32 CurrentLevel = FMath::Clamp(FMath::RoundToInt(Attributes->GetLevel()), 1, GetMaxLevel());
	float BaseAttack = 0.0f, BaseMaxHealth = 0.0f, BaseDefense = 0.0f, BaseMaxMana = 0.0f;
	UAPProgressionLibrary::GetPlayerBaseStats(CurrentLevel, BaseAttack, BaseMaxHealth, BaseDefense, BaseMaxMana);
	// Character identity: every level keeps the same ratio to the shared curve as the character's Lv1 stats.
	float HealthScale = 1.0f, ManaScale = 1.0f, PhysicalScale = 1.0f, MagicScale = 1.0f, DefenseScale = 1.0f;
	GetCharacterStatMultipliers(HealthScale, ManaScale, PhysicalScale, MagicScale, DefenseScale);
	const float BasePhysicalAttack = FMath::FloorToFloat(BaseAttack * PhysicalScale);
	const float BaseMagicAttack = FMath::FloorToFloat(BaseAttack * MagicScale);
	BaseMaxHealth = FMath::FloorToFloat(BaseMaxHealth * HealthScale);
	BaseMaxMana = FMath::FloorToFloat(BaseMaxMana * ManaScale);
	BaseDefense = FMath::FloorToFloat(BaseDefense * DefenseScale);
	// Every equipped piece: its DataTable row (+0) x enhancement multiplier. Weapons add to both attacks, accessories to one.
	FAPEquipmentStats Gear;
	if (Equipment)
	{
		FAPItemSlot Weapon, Head, UpperBody, LowerBody, Shoes;
		TArray<FAPItemSlot> Accessories;
		Equipment->GetAllEquippedItems(Weapon, Head, UpperBody, LowerBody, Shoes, Accessories);
		auto AddEquipmentStats = [&Gear](const FAPItemSlot& ItemSlot)
		{
			if (ItemSlot.IsEmpty() || !ItemSlot.Item || !ItemSlot.Item->IsEquipment()) return;
			const FAPEquipmentStats Stats = UAPProgressionLibrary::GetItemEquipmentStats(ItemSlot.Item, ItemSlot.EnhancementLevel);
			Gear.PhysicalAttack += Stats.PhysicalAttack;
			Gear.MagicAttack += Stats.MagicAttack;
			Gear.MaxHealth += Stats.MaxHealth;
			Gear.MaxMana += Stats.MaxMana;
			Gear.Defense += Stats.Defense;
			Gear.CriticalChance += Stats.CriticalChance;
			Gear.CriticalDamage += Stats.CriticalDamage;
		};
		AddEquipmentStats(Weapon); AddEquipmentStats(Head); AddEquipmentStats(UpperBody); AddEquipmentStats(LowerBody); AddEquipmentStats(Shoes);
		for (const FAPItemSlot& Accessory : Accessories) AddEquipmentStats(Accessory);
	}
	const UAPProgressionSettings* Settings = GetDefault<UAPProgressionSettings>();
	const float OldMaxHealth = FMath::Max(1.0f, Attributes->GetMaxHealth());
	const float HealthRatio = FMath::Clamp(Attributes->GetHealth() / OldMaxHealth, 0.0f, 1.0f);
	const float ManaRatio = FMath::Clamp(Attributes->GetMana() / FMath::Max(1.0f, Attributes->GetMaxMana()), 0.0f, 1.0f);
	// Skill costs use the shared-curve MaxMana (GetBaseMaxMana), so character MP ratio and equipment MaxMana = more casts.
	const float NewMaxMana = FMath::Max(1.0f, BaseMaxMana + Gear.MaxMana);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetMaxManaAttribute(), NewMaxMana);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetManaRegenerationAttribute(), NewMaxMana * ManaRegenPercentPerSecond);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetManaAttribute(), bRefillHealth ? Attributes->GetMaxMana() : Attributes->GetMaxMana() * ManaRatio);

	const float NewMaxHealth = FMath::Max(1.0f, BaseMaxHealth + Gear.MaxHealth);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetMaxHealthAttribute(), NewMaxHealth);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetPhysicalAttackAttribute(), BasePhysicalAttack + Gear.PhysicalAttack);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetMagicAttackAttribute(), BaseMagicAttack + Gear.MagicAttack);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetDefenseAttribute(), BaseDefense + Gear.Defense);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetCriticalChanceAttribute(), Settings->PlayerBaseCriticalChance + Gear.CriticalChance);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetCriticalDamageAttribute(), Settings->PlayerBaseCriticalDamage + Gear.CriticalDamage);
	// MaxHealth first so the Health clamp in PreAttributeChange uses the new maximum.
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetHealthAttribute(), bRefillHealth ? Attributes->GetMaxHealth() : Attributes->GetMaxHealth() * HealthRatio);
	// EXP needed for the next level (at the cap this keeps the last value; GainExperience stops adding EXP).
	const int32 ExperienceLevel = FMath::Min(CurrentLevel, FMath::Max(1, GetMaxLevel() - 1));
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetExperienceToNextLevelAttribute(), static_cast<float>(UAPProgressionLibrary::GetRequiredExperience(ExperienceLevel)));
}
void AAPPlayerState::HandleEquipmentChanged()
{
	// Keep the current HP percentage when changing a piece; max stats update immediately.
	if (HasAuthority()) ApplyLevelStats(false);
}
void AAPPlayerState::UpdateTownRegeneration(float DeltaTime)
{
	if (!HasAuthority()) return;
	const AAPGameState* State = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	// A training arena counts as a dungeon (no town regeneration).
	if (!State || State->IsInDungeon() || bHasInstanceReturn || IsInDungeonInstance() || IsDead() || (GetHealth() >= GetMaxHealth() && GetMana() >= GetMaxMana())) { TownRegenerationElapsed = 0.0f; return; }
	TownRegenerationElapsed += DeltaTime;
	while (TownRegenerationElapsed >= 1.0f) { TownRegenerationElapsed -= 1.0f; RestoreHealth(GetMaxHealth() * TownRegenerationPercentPerSecond); RestoreMana(GetMaxMana() * TownRegenerationPercentPerSecond); }
}
void AAPPlayerState::UpdateManaRegeneration(float DeltaTime)
{
	// Town has its own (faster) regeneration; this covers dungeons/combat.
	const AAPGameState* State = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	if (!HasAuthority() || !State || !(State->IsInDungeon() || bHasInstanceReturn || IsInDungeonInstance()) || IsDead() || GetMana() >= GetMaxMana()) { ManaRegenerationElapsed = 0.0f; return; }
	ManaRegenerationElapsed += DeltaTime;
	constexpr float Step = 0.25f; // apply in small steps instead of every frame
	while (ManaRegenerationElapsed >= Step) { ManaRegenerationElapsed -= Step; RestoreMana(Attributes->GetManaRegeneration() * Step); }
}
void AAPPlayerState::GetCharacterStatMultipliers(float& OutHealth, float& OutMana, float& OutPhysicalAttack, float& OutMagicAttack, float& OutDefense) const
{
	OutHealth = OutMana = OutPhysicalAttack = OutMagicAttack = OutDefense = 1.0f;
	// The replicated character row is per player; the GameInstance selection only describes the local player.
	FPlayerCharacterDataRow CharacterData;
	if (!GetCharacterData(CharacterData)) return;
	float Attack = 0.0f, MaxHealth = 0.0f, Defense = 0.0f, MaxMana = 0.0f;
	UAPProgressionLibrary::GetPlayerBaseStats(1, Attack, MaxHealth, Defense, MaxMana);
	auto Ratio = [](float CharacterValue, float CurveValue) { return CurveValue > 0.0f ? FMath::Max(0.0f, CharacterValue) / CurveValue : 1.0f; };
	OutHealth = Ratio(CharacterData.InitialHealth, MaxHealth);
	OutMana = Ratio(CharacterData.InitialMana, MaxMana);
	OutPhysicalAttack = Ratio(CharacterData.InitialPhysicalAttack, Attack);
	OutMagicAttack = Ratio(CharacterData.InitialMagicAttack, Attack);
	OutDefense = Ratio(CharacterData.InitialDefense, Defense);
}
float AAPPlayerState::GetBaseMaxMana() const
{
	float Attack = 0.0f, MaxHealth = 0.0f, Defense = 0.0f, MaxMana = 0.0f;
	UAPProgressionLibrary::GetPlayerBaseStats(GetCharacterLevel(), Attack, MaxHealth, Defense, MaxMana);
	return FMath::Max(1.0f, MaxMana);
}
const FAPSkillDataRow* AAPPlayerState::FindSkill(FName SkillId) const
{
	return SkillDataTable && !SkillId.IsNone() ? SkillDataTable->FindRow<FAPSkillDataRow>(SkillId, TEXT("AAPPlayerState::FindSkill"), false) : nullptr;
}
bool AAPPlayerState::GetSkillData(FName SkillId, FAPSkillDataRow& OutSkill) const
{
	if (const FAPSkillDataRow* Skill = FindSkill(SkillId)) { OutSkill = *Skill; return true; }
	return false;
}
float AAPPlayerState::GetSkillManaCost(FName SkillId) const
{
	const FAPSkillDataRow* Skill = FindSkill(SkillId);
	if (!Skill) return 0.0f;
	const float CostPercent = Skill->ManaCostPercent >= 0.0f ? Skill->ManaCostPercent : UAPProgressionLibrary::GetRecommendedManaCostPercent(Skill->DamageMultiplierPercent);
	return FMath::RoundToFloat(GetBaseMaxMana() * CostPercent / 100.0f);
}
float AAPPlayerState::GetSkillCooldown(FName SkillId) const
{
	const FAPSkillDataRow* Skill = FindSkill(SkillId);
	if (!Skill || !Attributes) return 0.0f;
	return Skill->Cooldown * (1.0f - FMath::Clamp(Attributes->GetCooldownReduction(), 0.0f, 80.0f) / 100.0f);
}
float AAPPlayerState::GetSkillCooldownRemaining(FName SkillId) const
{
	const float* EndTime = SkillCooldownEndTimes.Find(SkillId);
	return EndTime && GetWorld() ? FMath::Max(0.0f, *EndTime - GetWorld()->GetTimeSeconds()) : 0.0f;
}
float AAPPlayerState::GetSkillCooldownPercent(FName SkillId) const
{
	const float* Duration = SkillCooldownDurations.Find(SkillId);
	if (!Duration || *Duration <= 0.0f) return 0.0f;
	return FMath::Clamp(GetSkillCooldownRemaining(SkillId) / *Duration, 0.0f, 1.0f);
}
bool AAPPlayerState::CanUseSkill(FName SkillId) const
{
	const FAPSkillDataRow* Skill = FindSkill(SkillId);
	if (!Skill || !IsSkillUnlocked(SkillId) || IsDead() || GetSkillCooldownRemaining(SkillId) > 0.0f) return false;
	return Skill->bIsUltimate ? IsUltimateGaugeFull() : GetMana() >= GetSkillManaCost(SkillId);
}
void AAPPlayerState::SetSkillUnlocksEnabled(const bool bEnabled)
{
	if (bSkillUnlocksEnabled == bEnabled || !HasAuthority()) return;
	bSkillUnlocksEnabled = bEnabled;
	if (!bSkillUnlocksEnabled && SkillQuickslots)
	{
		// Existing slots must disappear along with the skill-book unlock state.
		SkillQuickslots->RemoveUnavailableSkills();
	}
}
bool AAPPlayerState::IsSkillUnlocked(FName SkillId) const
{
	const FAPSkillDataRow* Skill = FindSkill(SkillId);
	return bSkillUnlocksEnabled && Skill && IsSkillAvailableForClass(SkillId) && GetCharacterLevel() >= FMath::Max(1, Skill->RequiredLevel);
}
bool AAPPlayerState::IsSkillAvailableForClass(FName SkillId) const
{
	const FAPSkillDataRow* Skill = FindSkill(SkillId);
	if (!Skill) return false;
	return CharacterClass == EAPCharacterClass::None
		|| Skill->RequiredClass == EAPCharacterClass::None
		|| Skill->RequiredClass == CharacterClass;
}
TArray<FName> AAPPlayerState::GetAllSkillIds() const
{
	return GetSkillIdsForClass(CharacterClass);
}
TArray<FName> AAPPlayerState::GetSkillIdsForClass(EAPCharacterClass InClass) const
{
	TArray<FName> Result;
	if (!SkillDataTable) return Result;
	for (const FName& RowName : SkillDataTable->GetRowNames())
	{
		const FAPSkillDataRow* Skill = SkillDataTable->FindRow<FAPSkillDataRow>(RowName, TEXT("AAPPlayerState::GetSkillIdsForClass"), false);
		if (Skill && (InClass == EAPCharacterClass::None || Skill->RequiredClass == EAPCharacterClass::None || Skill->RequiredClass == InClass))
		{
			Result.Add(RowName);
		}
	}
	return Result;
}
void AAPPlayerState::AddUltimateGauge(float Amount)
{
	if (HasAuthority() && Amount > 0.0f) UltimateGauge = FMath::Clamp(UltimateGauge + Amount, 0.0f, UltimateGaugeMaximum);
}
bool AAPPlayerState::TryCommitSkill(FName SkillId)
{
	if (!HasAuthority() || !CanUseSkill(SkillId)) return false;
	const FAPSkillDataRow* Skill = FindSkill(SkillId);
	const bool bUltimate = Skill && Skill->bIsUltimate;
	const float ManaCost = bUltimate ? 0.0f : GetSkillManaCost(SkillId);
	if (!bUltimate && !SpendMana(ManaCost)) return false;
	if (bUltimate) UltimateGauge = 0.0f; // a full gauge is required and fully consumed
	const float CooldownSeconds = GetSkillCooldown(SkillId);
	SkillCooldownEndTimes.Add(SkillId, GetWorld()->GetTimeSeconds() + CooldownSeconds);
	SkillCooldownDurations.Add(SkillId, CooldownSeconds);
	OnSkillCommitted(SkillId, CooldownSeconds, ManaCost);
	if (const APlayerController* PC = GetPlayerController(); PC && !PC->IsLocalController()) ClientSkillCommitted(SkillId, CooldownSeconds, ManaCost);
	return true;
}
void AAPPlayerState::RefundSkill(FName SkillId, float ManaRefundRatio, float CooldownRatio)
{
	const FAPSkillDataRow* Skill = FindSkill(SkillId);
	if (!Skill || !GetWorld() || !HasAuthority()) return;
	if (!Skill->bIsUltimate && ManaRefundRatio > 0.0f) RestoreMana(GetSkillManaCost(SkillId) * FMath::Clamp(ManaRefundRatio, 0.0f, 1.0f));
	float* EndTime = SkillCooldownEndTimes.Find(SkillId);
	float* Duration = SkillCooldownDurations.Find(SkillId);
	if (EndTime && Duration && *Duration > 0.0f && CooldownRatio < 1.0f)
	{
		const float CooldownStartTime = *EndTime - *Duration;
		*Duration *= FMath::Clamp(CooldownRatio, 0.0f, 1.0f);
		*EndTime = CooldownStartTime + *Duration;
		if (const APlayerController* PC = GetPlayerController(); PC && !PC->IsLocalController())
			ClientSetSkillCooldown(SkillId, FMath::Max(0.0f, *EndTime - GetWorld()->GetTimeSeconds()), *Duration);
	}
}
float AAPPlayerState::RollSkillHitDamage(FName SkillId, bool& bOutCritical, float HitScale) const
{
	bOutCritical = false;
	const FAPSkillDataRow* Skill = FindSkill(SkillId);
	if (!Skill || !Attributes) return 0.0f;
	const float Attack = Skill->DamageAttribute == EAPSkillDamageAttribute::Magic ? Attributes->GetMagicAttack() : Attributes->GetPhysicalAttack();
	const float PerHitMultiplier = Skill->DamageMultiplierPercent / FMath::Max(1, Skill->HitCount) * FMath::Max(0.0f, HitScale);
	return UAPProgressionLibrary::RollHitDamage(Attack, PerHitMultiplier, Attributes->GetCriticalChance(), Attributes->GetCriticalDamage(), bOutCritical);
}
float AAPPlayerState::ApplySkillHit(FName SkillId, AActor* Target, bool& bOutCritical, float HitScale)
{
	bOutCritical = false;
	if (!HasAuthority() || !Target || IsDead()) return 0.0f;
	const float RawDamage = RollSkillHitDamage(SkillId, bOutCritical, HitScale);
	if (RawDamage <= 0.0f) return 0.0f;
	// The controller is passed as instigator so enemies credit EXP to this player on kill.
	const float FinalDamage = UGameplayStatics::ApplyDamage(Target, RawDamage, GetPlayerController(), GetPawn(), nullptr);
	if (UAPDamageNumberComponent* DamageNumberComponent = Target->FindComponentByClass<UAPDamageNumberComponent>())
	{
		DamageNumberComponent->ShowDamage(FinalDamage, bOutCritical);
	}
	return FinalDamage;
}
float AAPPlayerState::RollBasicAttackDamage(bool& bOutCritical) const
{
	bOutCritical = false;
	if (!Attributes) return 0.0f;
	float Attack = FMath::Max(Attributes->GetPhysicalAttack(), Attributes->GetMagicAttack());
	switch (UAPProgressionLibrary::GetPrimaryAttackTypeForClass(CharacterClass))
	{
	case EAPEquipmentAttackType::Physical: Attack = Attributes->GetPhysicalAttack(); break;
	case EAPEquipmentAttackType::Magic:    Attack = Attributes->GetMagicAttack(); break;
	default: break;
	}
	return UAPProgressionLibrary::RollHitDamage(Attack, 100.0f, Attributes->GetCriticalChance(), Attributes->GetCriticalDamage(), bOutCritical);
}
void AAPPlayerState::UpdateCombatState()
{
	for (auto It = CombatSources.CreateIterator(); It; ++It) if (!It->IsValid()) It.RemoveCurrent();
	bIsInCombat = CombatSources.Num() > 0;
}
void AAPPlayerState::GrantDefaultAbilities()
{
	if (!HasAuthority() || bDefaultAbilitiesGranted || !AbilitySystemComponent) return;
	for (const TSubclassOf<UGameplayAbility>& Class : DefaultAbilities) if (Class) AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(Class, 1));
	bDefaultAbilitiesGranted = true;
}
void AAPPlayerState::BindAttributeDelegates()
{
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetHealthAttribute()).RemoveAll(this);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetManaAttribute()).RemoveAll(this);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetExperienceAttribute()).RemoveAll(this);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetHealthAttribute()).AddUObject(this, &ThisClass::HandleHealthChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetManaAttribute()).AddUObject(this, &ThisClass::HandleManaChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetExperienceAttribute()).AddUObject(this, &ThisClass::HandleExperienceChanged);
}
void AAPPlayerState::HandleHealthChanged(const FOnAttributeChangeData&) { OnHealthChanged(GetHealth(), GetMaxHealth()); if (!bWasDead && IsDead()) { bWasDead = true; OnPlayerDied(); } else if (!IsDead()) bWasDead = false; }
void AAPPlayerState::HandleManaChanged(const FOnAttributeChangeData&) { OnManaChanged(GetMana(), GetMaxMana()); }
void AAPPlayerState::HandleExperienceChanged(const FOnAttributeChangeData&) { OnExperienceChanged(FMath::RoundToInt(Attributes->GetExperience()), FMath::RoundToInt(Attributes->GetExperienceToNextLevel())); }

// ------------------------------------------------------------------ Networking / MMO

void AAPPlayerState::OnRep_CharacterClass()
{
	BroadcastProfileChanged();
	if (SkillQuickslots) SkillQuickslots->OnSkillQuickslotsChanged.Broadcast();
}
void AAPPlayerState::OnRep_Profile() { BroadcastProfileChanged(); }
void AAPPlayerState::BroadcastProfileChanged()
{
	OnProfileChanged.Broadcast();
	OnProfileUpdated();
}
void AAPPlayerState::ServerSetCharacterClass_Implementation(EAPCharacterClass NewClass)
{
	// Character class is chosen when the server validates the character row. Do not let an
	// owning client switch classes through this RPC to gain access to another class's skills
	// or equipment. The replicated profile row is the authority for this value.
	FPlayerCharacterDataRow CharacterData;
	if (!HasAuthority() || !GetCharacterData(CharacterData) || CharacterData.CharacterClass == EAPCharacterClass::None
		|| NewClass != CharacterData.CharacterClass)
	{
		return;
	}
	SetCharacterClass(NewClass);
}
void AAPPlayerState::MulticastLevelUp_Implementation(int32 NewLevel) { OnLevelUp(NewLevel); }

void AAPPlayerState::ClientSkillCommitted_Implementation(FName SkillId, float CooldownSeconds, float ManaSpent)
{
	if (!GetWorld()) return;
	SkillCooldownEndTimes.Add(SkillId, GetWorld()->GetTimeSeconds() + CooldownSeconds);
	SkillCooldownDurations.Add(SkillId, CooldownSeconds);
	OnSkillCommitted(SkillId, CooldownSeconds, ManaSpent);
}
void AAPPlayerState::ClientSetSkillCooldown_Implementation(FName SkillId, float RemainingSeconds, float DurationSeconds)
{
	if (!GetWorld()) return;
	SkillCooldownEndTimes.Add(SkillId, GetWorld()->GetTimeSeconds() + RemainingSeconds);
	SkillCooldownDurations.Add(SkillId, DurationSeconds);
}

FString AAPPlayerState::GetCharacterName() const
{
	if (FamilyName.IsEmpty() && GivenName.IsEmpty()) return GetPlayerName();
	return FString::Printf(TEXT("%s %s"), *FamilyName, *GivenName).TrimStartAndEnd();
}
FText AAPPlayerState::GetCharacterNameText() const { return FText::FromString(GetCharacterName()); }
FText AAPPlayerState::GetGuildNameText() const
{
	return GuildName.IsEmpty() ? NSLOCTEXT("Guild", "NoGuild", "무소속") : FText::FromString(GuildName);
}
bool AAPPlayerState::IsPartyMemberOf(const AAPPlayerState* Other) const
{
	if (!Other) return false;
	return Other == this || (PartyId != 0 && Other->PartyId == PartyId);
}
bool AAPPlayerState::GetCharacterData(FPlayerCharacterDataRow& OutCharacterData) const
{
	if (const FPlayerCharacterDataRow* Row = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("AAPPlayerState::GetCharacterData")))
	{
		OutCharacterData = *Row;
		return true;
	}
	// Standalone / not yet replicated: the local selection.
	if (const UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>(); GameInstance && (GetNetMode() == NM_Standalone))
	{
		return GameInstance->GetSelectedPlayerCharacterData(OutCharacterData);
	}
	return false;
}
UTexture2D* AAPPlayerState::GetPortrait() const
{
	FPlayerCharacterDataRow CharacterData;
	return GetCharacterData(CharacterData) ? CharacterData.Portrait.LoadSynchronous() : nullptr;
}
void AAPPlayerState::SetProfile(const FString& InFamilyName, const FString& InGivenName, const FDataTableRowHandle& InCharacterRow)
{
	if (!HasAuthority()) return;
	FamilyName = InFamilyName.Left(16).TrimStartAndEnd();
	GivenName = InGivenName.Left(16).TrimStartAndEnd();
	if (InCharacterRow.DataTable && !InCharacterRow.RowName.IsNone()) CharacterRow = InCharacterRow;
	SetPlayerName(GetCharacterName());
	FPlayerCharacterDataRow CharacterData;
	if (GetCharacterData(CharacterData) && CharacterData.CharacterClass != EAPCharacterClass::None && CharacterClass == EAPCharacterClass::None)
	{
		SetCharacterClass(CharacterData.CharacterClass);
	}
	// Character identity changes the stat ratios.
	ApplyLevelStats(!bLevelStatsInitialized);
	bLevelStatsInitialized = true;
	BroadcastProfileChanged();
	ForceNetUpdate();
}
void AAPPlayerState::SetGuild(const FString& InGuildName, EAPGuildRank InRank)
{
	if (!HasAuthority()) return;
	GuildName = InGuildName;
	GuildRank = InGuildName.IsEmpty() ? EAPGuildRank::None : InRank;
	BroadcastProfileChanged();
	ForceNetUpdate();
}
void AAPPlayerState::SetParty(int32 InPartyId, bool bInIsLeader)
{
	if (!HasAuthority()) return;
	PartyId = InPartyId;
	bIsPartyLeader = InPartyId != 0 && bInIsLeader;
	BroadcastProfileChanged();
	ForceNetUpdate();
}
void AAPPlayerState::SetFriends(const TArray<FString>& InFriends)
{
	if (!HasAuthority()) return;
	Friends = InFriends;
	BroadcastProfileChanged();
}

void AAPPlayerState::Revive(float HealthPercent)
{
	if (!HasAuthority() || !AbilitySystemComponent || !Attributes) return;
	const float Ratio = FMath::Clamp(HealthPercent, 0.01f, 1.0f);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetHealthAttribute(), FMath::Max(1.0f, Attributes->GetMaxHealth() * Ratio));
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetManaAttribute(), Attributes->GetMaxMana() * Ratio);
	bWasDead = false;
	CombatSources.Reset();
	UpdateCombatState();
}

void AAPPlayerState::ExportSaveData(FAPPlayerSaveData& OutData) const
{
	OutData.AccountId = AccountId;
	OutData.FamilyName = FamilyName;
	OutData.GivenName = GivenName;
	OutData.CharacterRow = CharacterRow;
	OutData.CharacterClass = CharacterClass;
	if (Attributes)
	{
		OutData.Level = Attributes->GetLevel();
		OutData.Experience = Attributes->GetExperience();
		OutData.HealthRatio = Attributes->GetMaxHealth() > 0.0f ? FMath::Clamp(Attributes->GetHealth() / Attributes->GetMaxHealth(), 0.0f, 1.0f) : 1.0f;
		OutData.ManaRatio = Attributes->GetMaxMana() > 0.0f ? FMath::Clamp(Attributes->GetMana() / Attributes->GetMaxMana(), 0.0f, 1.0f) : 1.0f;
	}
	// Logging out dead must not keep the character dead forever.
	if (OutData.HealthRatio <= 0.0f) OutData.HealthRatio = 0.3f;
	OutData.Gold = Gold;
	OutData.UnspentStatPoints = UnspentStatPoints;
	OutData.SkillPoints = SkillPoints;
	OutData.UltimateGauge = UltimateGauge;

	auto StripPointers = [](TArray<FAPItemSlot>& Slots) { for (FAPItemSlot& Slot : Slots) { Slot.SyncRef(); Slot.Item = nullptr; } };
	if (Inventory)
	{
		Inventory->GetAllSlots(OutData.EquipmentInventory, OutData.ConsumableInventory, OutData.MaterialInventory, OutData.GrowthInventory, OutData.QuestInventory, OutData.MiscellaneousInventory);
		for (TArray<FAPItemSlot>* Slots : {&OutData.EquipmentInventory, &OutData.ConsumableInventory, &OutData.MaterialInventory, &OutData.GrowthInventory, &OutData.QuestInventory, &OutData.MiscellaneousInventory}) StripPointers(*Slots);
	}
	if (Equipment)
	{
		Equipment->GetAllEquippedItems(OutData.Weapon, OutData.Head, OutData.UpperBody, OutData.LowerBody, OutData.Shoes, OutData.Accessories);
		for (FAPItemSlot* Slot : {&OutData.Weapon, &OutData.Head, &OutData.UpperBody, &OutData.LowerBody, &OutData.Shoes}) { Slot->SyncRef(); Slot->Item = nullptr; }
		StripPointers(OutData.Accessories);
	}
	if (Quickslots) Quickslots->GetAssignedItemRefs(OutData.QuickslotItems);
	if (SkillQuickslots) SkillQuickslots->GetAssignedSkills(OutData.SkillQuickslotSkills, OutData.UltimateSkill);
	if (Quests) Quests->ExportProgress(OutData.ActiveQuests, OutData.CompletedQuests);
	OutData.Friends = Friends;
	OutData.DailyDayKey = DailyDayKey;
	OutData.DailyEntries = DailyEntries;
	if (bHasInstanceReturn)
	{
		// Dungeon copies are temporary; logging back in puts the player where they entered from.
		OutData.LastMapName = GetWorld() ? GetWorld()->GetMapName() : FString();
		OutData.LastLocation = InstanceReturnTransform.GetLocation();
		OutData.bHasLastLocation = true;
	}
	else if (const APawn* Pawn = GetPawn(); Pawn && !IsDead())
	{
		OutData.LastMapName = GetWorld() ? GetWorld()->GetMapName() : FString();
		OutData.LastLocation = Pawn->GetActorLocation();
		OutData.bHasLastLocation = true;
	}
}

void AAPPlayerState::ImportSaveData(const FAPPlayerSaveData& InData)
{
	if (!HasAuthority() || !AbilitySystemComponent || !Attributes) return;
	if (!InData.FamilyName.IsEmpty() || !InData.GivenName.IsEmpty())
	{
		FamilyName = InData.FamilyName;
		GivenName = InData.GivenName;
		SetPlayerName(GetCharacterName());
	}
	if (InData.CharacterRow.DataTable && !InData.CharacterRow.RowName.IsNone()) CharacterRow = InData.CharacterRow;
	CharacterClass = InData.CharacterClass;
	Gold = FMath::Max(0, InData.Gold);
	UnspentStatPoints = FMath::Max(0, InData.UnspentStatPoints);
	SkillPoints = FMath::Max(0, InData.SkillPoints);
	UltimateGauge = FMath::Clamp(InData.UltimateGauge, 0.0f, UltimateGaugeMaximum);

	// Items first: equipment stats feed ApplyLevelStats.
	if (Inventory) Inventory->RestoreAllSlots(InData.EquipmentInventory, InData.ConsumableInventory, InData.MaterialInventory, InData.GrowthInventory, InData.QuestInventory, InData.MiscellaneousInventory);
	if (Equipment) Equipment->RestoreAllEquippedItems(InData.Weapon, InData.Head, InData.UpperBody, InData.LowerBody, InData.Shoes, InData.Accessories);

	// Stats are always recomputed from level + gear (never trust stale saved stat values), then current HP/MP by ratio.
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetLevelAttribute(), FMath::Clamp(InData.Level, 1.0f, static_cast<float>(GetMaxLevel())));
	ApplyLevelStats(true);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetExperienceAttribute(), FMath::Max(0.0f, InData.Experience));
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetHealthAttribute(), FMath::Max(1.0f, Attributes->GetMaxHealth() * FMath::Clamp(InData.HealthRatio, 0.01f, 1.0f)));
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetManaAttribute(), Attributes->GetMaxMana() * FMath::Clamp(InData.ManaRatio, 0.0f, 1.0f));
	bLevelStatsInitialized = true;
	bHasRestoredRuntimeState = true;
	bWasDead = false;

	if (Quickslots) Quickslots->RestoreAssignedItemRefs(InData.QuickslotItems);
	if (SkillQuickslots)
	{
		SkillQuickslots->RestoreAssignedSkills(InData.SkillQuickslotSkills, InData.UltimateSkill);
		SkillQuickslots->AutoAssignUnlockedSkills();
	}
	if (Quests) Quests->ImportProgress(InData.ActiveQuests, InData.CompletedQuests);
	Friends = InData.Friends;
	SetDailyEntries(InData.DailyDayKey, InData.DailyEntries);
	OnGoldChanged.Broadcast(Gold);
	BroadcastProfileChanged();
	ForceNetUpdate();
}

// ------------------------------------------------------------------ Dungeons: daily entries / instance

FString AAPPlayerState::GetCurrentDayKey()
{
	const int32 ResetHour = FMath::Clamp(GetDefault<UAPMMOSettings>()->DailyResetHour, 0, 23);
	const FDateTime GameDay = FDateTime::Now() - FTimespan::FromHours(ResetHour);
	return GameDay.ToString(TEXT("%Y-%m-%d"));
}

int32 AAPPlayerState::GetDailyLimit(FName DungeonId) const
{
	const FAPDungeonRow* Row = UAPDungeonLibrary::FindDungeonRow(DungeonId);
	return Row ? FMath::Max(0, Row->DailyLimit) : 0;
}

int32 AAPPlayerState::GetRemainingEntries(FName DungeonId) const
{
	const int32 Limit = GetDailyLimit(DungeonId);
	if (Limit <= 0) return -1;
	// The server resets the counters when the day changes; the owner only reads the replicated values.
	if (HasAuthority() && DailyDayKey != GetCurrentDayKey()) return Limit;
	const FAPDailyEntryCount* Entry = DailyEntries.FindByPredicate([DungeonId](const FAPDailyEntryCount& Count) { return Count.DungeonId == DungeonId; });
	return FMath::Max(0, Limit - (Entry ? Entry->Used : 0));
}

void AAPPlayerState::RefreshDailyCounters()
{
	if (!HasAuthority()) return;
	const FString Today = GetCurrentDayKey();
	if (DailyDayKey == Today) return;
	DailyDayKey = Today;
	if (!DailyEntries.IsEmpty())
	{
		DailyEntries.Reset();
		BroadcastProfileChanged();
		ForceNetUpdate();
	}
}

bool AAPPlayerState::ConsumeDungeonEntry(FName DungeonId)
{
	if (!HasAuthority()) return false;
	RefreshDailyCounters();
	if (GetDailyLimit(DungeonId) <= 0) return true; // unlimited
	if (GetRemainingEntries(DungeonId) <= 0) return false;
	FAPDailyEntryCount* Entry = DailyEntries.FindByPredicate([DungeonId](const FAPDailyEntryCount& Count) { return Count.DungeonId == DungeonId; });
	if (!Entry) { Entry = &DailyEntries.AddDefaulted_GetRef(); Entry->DungeonId = DungeonId; }
	++Entry->Used;
	BroadcastProfileChanged();
	ForceNetUpdate();
	return true;
}

void AAPPlayerState::RefundDungeonEntry(FName DungeonId)
{
	if (!HasAuthority()) return;
	FAPDailyEntryCount* Entry = DailyEntries.FindByPredicate([DungeonId](const FAPDailyEntryCount& Count) { return Count.DungeonId == DungeonId; });
	if (!Entry || Entry->Used <= 0) return;
	--Entry->Used;
	BroadcastProfileChanged();
	ForceNetUpdate();
}

void AAPPlayerState::SetDailyEntries(const FString& InDayKey, const TArray<FAPDailyEntryCount>& InEntries)
{
	if (!HasAuthority()) return;
	DailyDayKey = InDayKey;
	DailyEntries = InEntries;
	RefreshDailyCounters();
	BroadcastProfileChanged();
}

void AAPPlayerState::SetActiveInstance(FName DungeonId, FName PackageName)
{
	if (!HasAuthority()) return;
	ActiveDungeonId = DungeonId;
	ActiveInstancePackage = PackageName;
	ForceNetUpdate();
	OnRep_Instance();
}

void AAPPlayerState::ClearInstance()
{
	if (!HasAuthority()) return;
	bHasInstanceReturn = false;
	if (ActiveDungeonId.IsNone() && ActiveInstancePackage.IsNone()) return;
	ActiveDungeonId = NAME_None;
	ActiveInstancePackage = NAME_None;
	ForceNetUpdate();
	OnRep_Instance();
}

void AAPPlayerState::OnRep_Instance()
{
	OnInstanceChanged.Broadcast();
	BroadcastProfileChanged();
}
