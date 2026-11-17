#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "Arpiel/Gameplay/APSkillData.h"
#include "APPlayerState.generated.h"

class AActor;
class UDataTable;
class UAbilitySystemComponent;
class UAPAttributeSet;
class UGameplayAbility;
class UAPInventoryComponent;
class UAPEquipmentComponent;
class UAPQuickslotComponent;
struct FOnAttributeChangeData;

UCLASS()
class ARPIEL_API AAPPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()
public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnGoldChanged, int32 /* NewGold */);
	AAPPlayerState();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	void InitializeAbilitySystem(AActor* AvatarActor);

	UFUNCTION(BlueprintPure, Category = "GAS") UAPAttributeSet* GetAttributes() const { return Attributes; }
	UFUNCTION(BlueprintPure, Category = "RPG|Inventory") UAPInventoryComponent* GetInventory() const { return Inventory; }
	UFUNCTION(BlueprintPure, Category = "RPG|Equipment") UAPEquipmentComponent* GetEquipment() const { return Equipment; }
	UFUNCTION(BlueprintPure, Category = "RPG|Quickslot") UAPQuickslotComponent* GetQuickslots() const { return Quickslots; }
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
	UFUNCTION(BlueprintPure, Category = "RPG|Skill") bool CanUseSkill(FName SkillId) const;
	/** Checks cooldown + mana, then spends mana and starts the cooldown. Call when the cast begins. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") bool TryCommitSkill(FName SkillId);
	/** Rolls one hit of the skill (total multiplier / HitCount, crit included) before target defense. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") float RollSkillHitDamage(FName SkillId, bool& bOutCritical) const;
	/** Applies one hit to Target. Call from the animation's hit Notify once per hit. Returns damage dealt. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") float ApplySkillHit(FName SkillId, AActor* Target, bool& bOutCritical);
	/** Basic attack = 100% of the class's attack (Ninja/Healer Physical, Mage/Summoner Magic, None = higher one) with crit. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Skill") float RollBasicAttackDamage(bool& bOutCritical) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Skill") void OnSkillCommitted(FName SkillId, float CooldownSeconds, float ManaSpent);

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
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS") TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Town", meta = (ClampMin = "0.0")) float TownRegenerationPercentPerSecond = 0.1f;

	/** Persistent currencies/progression. Inventory and equipment will use separate components later. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 Gold = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 UnspentStatPoints = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 SkillPoints = 0;

	/** Player class. None = not chosen yet (every weapon allowed). Set per character Blueprint or via SetCharacterClass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Class") EAPCharacterClass CharacterClass = EAPCharacterClass::None;

	/** Mana regenerated per second in dungeons, as a fraction of MaxMana including equipment (0.015 = 1.5%/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Stats", meta = (ClampMin = "0.0")) float ManaRegenPercentPerSecond = 0.015f;

	/** DataTable using FAPSkillDataRow. Row name = skill ID. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Skill") TObjectPtr<UDataTable> SkillDataTable;

private:
	bool bIsInCombat = false;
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
};
