#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "Arpiel/Gameplay/APSkillData.h"
#include "Arpiel/Character/Player/PlayerCharacterData.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "Arpiel/MMO/Persistence/APSaveTypes.h"
#include "APPlayerState.generated.h"

class AActor;
class UDataTable;
class UAbilitySystemComponent;
class UAPAttributeSet;
class UGameplayAbility;
class UAPInventoryComponent;
class UAPEquipmentComponent;
class UAPQuickslotComponent;
class UAPSkillQuickslotComponent;
class UAPQuestComponent;
class UTexture2D;
struct FOnAttributeChangeData;

UCLASS()
class ARPIEL_API AAPPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()
public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnGoldChanged, int32 /* NewGold */);
	/** Name, character, class, guild or party changed (fires on every machine). */
	DECLARE_MULTICAST_DELEGATE(FOnPlayerProfileChanged);
	AAPPlayerState();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	void InitializeAbilitySystem(AActor* AvatarActor);

	UFUNCTION(BlueprintPure, Category = "GAS") UAPAttributeSet* GetAttributes() const { return Attributes; }
	UFUNCTION(BlueprintPure, Category = "RPG|Inventory") UAPInventoryComponent* GetInventory() const { return Inventory; }
	/** Resolves an equipment/consumable DataTable row to this player's cached runtime item definition. */
	UAPItemDataAsset* ResolveItemDataTableRow(const FDataTableRowHandle& ItemRow);
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment") UAPEquipmentComponent* GetEquipment() const { return Equipment; }
	UFUNCTION(BlueprintPure, Category = "RPG|Quickslot") UAPQuickslotComponent* GetQuickslots() const { return Quickslots; }
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") UAPSkillQuickslotComponent* GetSkillQuickslots() const { return SkillQuickslots; }
	UFUNCTION(BlueprintPure, Category = "RPG|Quest") UAPQuestComponent* GetQuests() const { return Quests; }

	// ---- Online profile (replicated to everyone) ----
	UFUNCTION(BlueprintPure, Category = "Player|Profile") FText GetFamilyNameText() const { return FText::FromString(FamilyName); }
	UFUNCTION(BlueprintPure, Category = "Player|Profile") FText GetGivenNameText() const { return FText::FromString(GivenName); }
	/** "Family Given" - also mirrored into APlayerState::PlayerName. */
	UFUNCTION(BlueprintPure, Category = "Player|Profile") FText GetCharacterNameText() const;
	UFUNCTION(BlueprintPure, Category = "Player|Profile") FString GetCharacterName() const;
	UFUNCTION(BlueprintPure, Category = "Player|Guild") FText GetGuildNameText() const;
	UFUNCTION(BlueprintPure, Category = "Player|Guild") FString GetGuildName() const { return GuildName; }
	UFUNCTION(BlueprintPure, Category = "Player|Guild") bool IsInGuild() const { return !GuildName.IsEmpty(); }
	UFUNCTION(BlueprintPure, Category = "Player|Guild") EAPGuildRank GetGuildRank() const { return GuildRank; }
	UFUNCTION(BlueprintPure, Category = "Player|Party") int32 GetPartyId() const { return PartyId; }
	UFUNCTION(BlueprintPure, Category = "Player|Party") bool IsInParty() const { return PartyId != 0; }
	UFUNCTION(BlueprintPure, Category = "Player|Party") bool IsPartyLeader() const { return PartyId != 0 && bIsPartyLeader; }
	/** True when both are in the same party (a player is always "in party" with themselves). */
	UFUNCTION(BlueprintPure, Category = "Player|Party") bool IsPartyMemberOf(const AAPPlayerState* Other) const;
	UFUNCTION(BlueprintPure, Category = "Player|Character") FDataTableRowHandle GetCharacterRow() const { return CharacterRow; }
	UFUNCTION(BlueprintPure, Category = "Player|Character") bool GetCharacterData(FPlayerCharacterDataRow& OutCharacterData) const;
	UFUNCTION(BlueprintPure, Category = "Player|Character") UTexture2D* GetPortrait() const;
	UFUNCTION(BlueprintPure, Category = "Player|Friends") TArray<FString> GetFriends() const { return Friends; }

	/** Server: login account used as the save key (never replicated). */
	const FString& GetAccountId() const { return AccountId; }
	void SetAccountId(const FString& InAccountId) { AccountId = InAccountId; }
	/** Server: names + selected character row (from login options or the host's GameInstance). */
	void SetProfile(const FString& InFamilyName, const FString& InGivenName, const FDataTableRowHandle& InCharacterRow);
	/** Server: guild membership mirror (the guild subsystem is the source of truth). */
	void SetGuild(const FString& InGuildName, EAPGuildRank InRank);
	/** Server: party membership mirror (the party subsystem is the source of truth). */
	void SetParty(int32 InPartyId, bool bInIsLeader);
	/** Server: friends list (character names). */
	void SetFriends(const TArray<FString>& InFriends);
	FOnPlayerProfileChanged OnProfileChanged;
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Profile") void OnProfileUpdated();

	// ---- Persistence (server) ----
	void ExportSaveData(FAPPlayerSaveData& OutData) const;
	void ImportSaveData(const FAPPlayerSaveData& InData);
	/** True once ImportSaveData ran for this PlayerState (prevents level defaults from overwriting it). */
	bool HasLoadedSaveData() const { return bHasRestoredRuntimeState; }

	// ---- Dungeons: daily entries + current instance ----
	/** Entries left today for a dungeon; -1 = unlimited. Owner client reads its replicated counters. */
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetRemainingEntries(FName DungeonId) const;
	/** 0 = unlimited (dungeon table DailyLimit). */
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetDailyLimit(FName DungeonId) const;
	/** Server: uses one entry. False when none are left today. */
	bool ConsumeDungeonEntry(FName DungeonId);
	/** Server: gives one entry back (the dungeon could not be entered). */
	void RefundDungeonEntry(FName DungeonId);
	/** "yyyy-mm-dd" of the current game day (server clock, shifted by the reset hour). */
	static FString GetCurrentDayKey();
	/** Snapshot / save helpers. */
	void GetDailyEntries(FString& OutDayKey, TArray<FAPDailyEntryCount>& OutEntries) const { OutDayKey = DailyDayKey; OutEntries = DailyEntries; }
	void SetDailyEntries(const FString& InDayKey, const TArray<FAPDailyEntryCount>& InEntries);

	/** Server: joined an instance. ReturnTransform is where the player goes back to (and what gets saved meanwhile). */
	void SetInstanceReturn(const FTransform& ReturnTransform) { InstanceReturnTransform = ReturnTransform; bHasInstanceReturn = true; }
	bool GetInstanceReturn(FTransform& OutTransform) const { OutTransform = InstanceReturnTransform; return bHasInstanceReturn; }
	/** Server: arrived inside (DungeonId / package replicated to everyone, e.g. for HUD and anim). */
	void SetActiveInstance(FName DungeonId, FName PackageName);
	/** Server: back home. */
	void ClearInstance();
	/** True while this player is inside a dungeon / training copy (any machine). */
	UFUNCTION(BlueprintPure, Category = "Dungeon") bool IsInDungeonInstance() const { return !ActiveDungeonId.IsNone(); }
	UFUNCTION(BlueprintPure, Category = "Dungeon") FName GetActiveDungeonId() const { return ActiveDungeonId; }
	FName GetActiveInstancePackage() const { return ActiveInstancePackage; }
	/** Any machine: entered / left an instance. */
	FOnPlayerProfileChanged OnInstanceChanged;

	// ---- Death ----
	/** Server: brings a dead player back with HealthPercent (0-1) of max health and mana. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "RPG|Health") void Revive(float HealthPercent = 0.3f);
	UFUNCTION(BlueprintPure, Category = "Combat") bool IsInCombat() const { return bIsInCombat; }
	UFUNCTION(BlueprintCallable, Category = "Combat") void EnterCombat(AActor* CombatSource);
	UFUNCTION(BlueprintCallable, Category = "Combat") void ExitCombat(AActor* CombatSource);

	UFUNCTION(BlueprintCallable, Category = "RPG|Health") float ReceiveDamage(float RawDamage, int32 AttackerLevel = 0);
	UFUNCTION(BlueprintCallable, Category = "RPG|Health") void RestoreHealth(float Amount);
	UFUNCTION(BlueprintCallable, Category = "RPG|Mana") bool SpendMana(float Amount);
	UFUNCTION(BlueprintCallable, Category = "RPG|Mana") void RestoreMana(float Amount);
	UFUNCTION(BlueprintCallable, Category = "RPG|Experience") void GainExperience(int32 Amount);
	UFUNCTION(BlueprintPure, Category = "RPG|Health") bool IsDead() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Health") float GetHealth() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Health") float GetMaxHealth() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Mana") float GetMana() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Mana") float GetMaxMana() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Experience") float GetExperience() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Experience") float GetExperienceToNextLevel() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") int32 GetGold() const { return Gold; }
	/** Adds or removes gold (negative values spend it). Values never fall below zero. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Progression") void AddGold(int32 Amount);
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") int32 GetUnspentStatPoints() const { return UnspentStatPoints; }
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") int32 GetSkillPoints() const { return SkillPoints; }
	/** Used by the GameInstance when restoring a player after a map transition. */
	void SetPersistentProgress(int32 InGold, int32 InUnspentStatPoints, int32 InSkillPoints);
	/** Player class. Decides which class weapon can be equipped and which attack the basic attack uses. */
	UFUNCTION(BlueprintPure, Category = "RPG|Class") EAPCharacterClass GetCharacterClass() const { return CharacterClass; }
	/** Changes the class (e.g. from class selection). Already-equipped items stay equipped. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Class") void SetCharacterClass(EAPCharacterClass NewClass);
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") int32 GetMaxLevel() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") int32 GetCharacterLevel() const;
	/** Combat power from current base and equipped-item attributes. Shown in the character window. */
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") float GetCombatPower() const;
	/** Recomputes level-based base stats from Project Settings > Arpiel Progression > Player curves. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Progression") void ApplyLevelStats(bool bRefillHealth);
	/** ZZZ-style defense constant: damage taken = Raw * K / (K + DEF). */
	UFUNCTION(BlueprintPure, Category = "RPG|Health") float GetDefenseLevelFactor(int32 InLevel) const;

	// ---- Skills (data only; animation/VFX call these later) ----
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") bool GetSkillData(FName SkillId, FAPSkillDataRow& OutSkill) const;
	/** Mana spent by one cast (ManaCostPercent of this level's base MaxMana). */
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") float GetSkillManaCost(FName SkillId) const;
	/** Cooldown after CooldownReduction. */
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") float GetSkillCooldown(FName SkillId) const;
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") float GetSkillCooldownRemaining(FName SkillId) const;
	/** Remaining / total of the running cooldown (0..1). Uses the duration fixed at cast time, so gear swaps don't make the bar jump. */
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") float GetSkillCooldownPercent(FName SkillId) const;
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") bool CanUseSkill(FName SkillId) const;
	/** Temporarily hides all otherwise level-eligible skills. Used by tutorial-only flow. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") void SetSkillUnlocksEnabled(bool bEnabled);
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") bool AreSkillUnlocksEnabled() const { return bSkillUnlocksEnabled; }
	/** Level reached AND the skill belongs to this player's class. */
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") bool IsSkillUnlocked(FName SkillId) const;
	/** True if the skill is common (RequiredClass None), matches this player's class, or the player's class is still None. */
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") bool IsSkillAvailableForClass(FName SkillId) const;
	/** Skill IDs of this player's class (+ common skills) in DataTable order, for the skill book and auto-registration. */
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") TArray<FName> GetAllSkillIds() const;
	/** Skill IDs a given class would get (+ common skills), e.g. for a class preview on the character-creation screen. */
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") TArray<FName> GetSkillIdsForClass(EAPCharacterClass InClass) const;
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") float GetUltimateGauge() const { return UltimateGauge; }
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") float GetUltimateGaugePercent() const { return UltimateGaugeMaximum > 0.0f ? FMath::Clamp(UltimateGauge / UltimateGaugeMaximum, 0.0f, 1.0f) : 0.0f; }
	/** Ultimates can only be cast with a completely full gauge. */
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") bool IsUltimateGaugeFull() const { return UltimateGauge >= UltimateGaugeMaximum; }
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") void AddUltimateGauge(float Amount);
	/** Checks cooldown + mana, then spends mana and starts the cooldown. Call when the cast begins. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") bool TryCommitSkill(FName SkillId);
	/**
	 * Gives back part of a committed cast (e.g. the paper crane found no enemy).
	 * ManaRefundRatio 0.5 = half of the skill's mana cost back.
	 * CooldownRatio 0.5 = the cooldown that started at commit becomes half as long (only shortens, never lengthens).
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") void RefundSkill(FName SkillId, float ManaRefundRatio, float CooldownRatio);
	/**
	 * Rolls one hit of the skill (total multiplier / HitCount, crit included) before target defense.
	 * HitScale multiplies that one hit (e.g. 6 = a finisher worth 6 normal hits). Default 1.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") float RollSkillHitDamage(FName SkillId, bool& bOutCritical, float HitScale = 1.0f) const;
	/** Applies one hit to Target. Call from the animation's hit Notify once per hit. Returns damage dealt. HitScale: see RollSkillHitDamage. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") float ApplySkillHit(FName SkillId, AActor* Target, bool& bOutCritical, float HitScale = 1.0f);
	/** Basic attack = 100% of the class's attack (Ninja/Healer Physical, Mage/Summoner Magic, None = higher one) with crit. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") float RollBasicAttackDamage(bool& bOutCritical) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Skill") void OnSkillCommitted(FName SkillId, float CooldownSeconds, float ManaSpent);

	/** Server -> owning client: mirror a committed cast so the HUD cooldown sweep / aiming checks work locally. */
	UFUNCTION(Client, Reliable) void ClientSkillCommitted(FName SkillId, float CooldownSeconds, float ManaSpent);
	/** Server -> owning client: cooldown changed after a refund. */
	UFUNCTION(Client, Reliable) void ClientSetSkillCooldown(FName SkillId, float RemainingSeconds, float DurationSeconds);

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Health") void OnHealthChanged(float NewHealth, float NewMaxHealth);
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Mana") void OnManaChanged(float NewMana, float NewMaxMana);
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Experience") void OnExperienceChanged(int32 NewExperience, int32 RequiredExperience);
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Experience") void OnLevelUp(int32 NewLevel);
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Health") void OnPlayerDied();

	/** Native notification used by HUD widgets that display currency. */
	FOnGoldChanged OnGoldChanged;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAPAttributeSet> Attributes;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Inventory") TObjectPtr<UAPInventoryComponent> Inventory;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Equipment") TObjectPtr<UAPEquipmentComponent> Equipment;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Quickslot") TObjectPtr<UAPQuickslotComponent> Quickslots;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Skill") TObjectPtr<UAPSkillQuickslotComponent> SkillQuickslots;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Quest") TObjectPtr<UAPQuestComponent> Quests;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS") TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Town", meta = (ClampMin = "0.0")) float TownRegenerationPercentPerSecond = 0.1f;

	/** Persistent currencies/progression. Inventory and equipment will use separate components later. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Gold, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 Gold = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 UnspentStatPoints = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 SkillPoints = 0;

	/** Player class. None = not chosen yet (every weapon allowed). Set per character Blueprint or via SetCharacterClass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_CharacterClass, Category = "RPG|Class") EAPCharacterClass CharacterClass = EAPCharacterClass::None;

	/** Mana regenerated per second in dungeons, as a fraction of MaxMana including equipment (0.002 = 0.2%/s = 1% every 5s). 0 = no regeneration. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Stats", meta = (ClampMin = "0.0")) float ManaRegenPercentPerSecond = 0.002f;

	/** DataTable using FAPSkillDataRow. Row name = skill ID. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Skill") TObjectPtr<UDataTable> SkillDataTable;
	/** Normal maps leave this enabled. The tutorial controller disables it until its skill lesson completes. */
	UPROPERTY(Replicated) bool bSkillUnlocksEnabled = true;
	/** Filled by defeating monsters. Ultimate rows consume this instead of MP. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "RPG|Skill", meta = (ClampMin = "0.0", ClampMax = "100.0")) float UltimateGauge = 0.0f;

	// ---- Replicated profile ----
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Player|Profile") FString FamilyName;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Player|Profile") FString GivenName;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Player|Character") FDataTableRowHandle CharacterRow;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Player|Guild") FString GuildName;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Player|Guild") EAPGuildRank GuildRank = EAPGuildRank::None;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Player|Party") int32 PartyId = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Player|Party") bool bIsPartyLeader = false;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Player|Friends") TArray<FString> Friends;

	/** Entries used today per dungeon (owner only). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Profile, Category = "Dungeon") TArray<FAPDailyEntryCount> DailyEntries;
	/** Server only: the day DailyEntries belong to. */
	FString DailyDayKey;
	/** Server: starts a new day when the day key changed. */
	void RefreshDailyCounters();
	float DailyRefreshElapsed = 0.0f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Instance, Category = "Dungeon") FName ActiveDungeonId;
	UPROPERTY(ReplicatedUsing = OnRep_Instance) FName ActiveInstancePackage;
	UFUNCTION() void OnRep_Instance();
	FTransform InstanceReturnTransform;
	bool bHasInstanceReturn = false;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Skill", meta = (ClampMin = "1.0")) float UltimateGaugeMaximum = 100.0f;

private:
	UPROPERTY(Replicated) bool bIsInCombat = false;
	/** Server only. Login account / save key. */
	FString AccountId;
	bool bDefaultAbilitiesGranted = false;
	bool bWasDead = false;
	bool bLevelStatsInitialized = false;
	/** Prevent a later PossessedBy InitializeAbilitySystem call from overwriting a restored map-transition snapshot. */
	bool bHasRestoredRuntimeState = false;
	TSet<TWeakObjectPtr<AActor>> CombatSources;
	float TownRegenerationElapsed = 0.0f;
	float ManaRegenerationElapsed = 0.0f;
	/** SkillId -> world time when the cooldown ends. */
	TMap<FName, float> SkillCooldownEndTimes;
	/** SkillId -> total cooldown length fixed when the cast was committed (for the HUD progress bar). */
	TMap<FName, float> SkillCooldownDurations;
	/** Keeps runtime DataTable-backed item definitions alive and makes equal rows stack together. */
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UAPItemDataAsset>> RuntimeTableItems;
	const FAPSkillDataRow* FindSkill(FName SkillId) const;
	float GetBaseMaxMana() const;
	/** Selected character's Lv1 stats divided by the shared Lv1 curve (1.0 when no character row is selected). */
	void GetCharacterStatMultipliers(float& OutHealth, float& OutMana, float& OutPhysicalAttack, float& OutMagicAttack, float& OutDefense) const;
	void UpdateManaRegeneration(float DeltaTime);
	float ApplyDamageWithDefense(float RawDamage);
	void LevelUp();
	void UpdateTownRegeneration(float DeltaTime);
	void UpdateCombatState();
	void GrantDefaultAbilities();
	void BindAttributeDelegates();
	void HandleHealthChanged(const FOnAttributeChangeData& ChangeData);
	void HandleManaChanged(const FOnAttributeChangeData& ChangeData);
	void HandleExperienceChanged(const FOnAttributeChangeData& ChangeData);
	void HandleEquipmentChanged();
	UFUNCTION() void OnRep_Gold();
	UFUNCTION() void OnRep_CharacterClass();
	UFUNCTION() void OnRep_Profile();
	void BroadcastProfileChanged();
	UFUNCTION(Server, Reliable) void ServerSetCharacterClass(EAPCharacterClass NewClass);
	UFUNCTION(NetMulticast, Reliable) void MulticastLevelUp(int32 NewLevel);
};
