#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "APPlayerState.generated.h"

class AActor;
class UAbilitySystemComponent;
class UAPAttributeSet;
class UGameplayAbility;
struct FOnAttributeChangeData;

/** Persistent GAS owner: attributes and abilities survive player pawn replacement. */
UCLASS()
class ARPIEL_API AAPPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()
public:
	AAPPlayerState();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	void InitializeAbilitySystem(AActor* AvatarActor);

	UFUNCTION(BlueprintPure, Category = "GAS") UAPAttributeSet* GetAttributes() const { return Attributes; }
	UFUNCTION(BlueprintPure, Category = "Combat") bool IsInCombat() const { return bIsInCombat; }
	UFUNCTION(BlueprintCallable, Category = "Combat") void EnterCombat(AActor* CombatSource);
	UFUNCTION(BlueprintCallable, Category = "Combat") void ExitCombat(AActor* CombatSource);

	// Compatibility API. New ability logic should apply Gameplay Effects instead.
	UFUNCTION(BlueprintCallable, Category = "RPG|Health") float ReceiveDamage(float RawDamage);
	UFUNCTION(BlueprintCallable, Category = "RPG|Health") void RestoreHealth(float Amount);
	UFUNCTION(BlueprintCallable, Category = "RPG|Mana") bool SpendMana(float Amount);
	UFUNCTION(BlueprintCallable, Category = "RPG|Mana") void RestoreMana(float Amount);
	UFUNCTION(BlueprintCallable, Category = "RPG|Experience") void GainExperience(int32 Amount);
	UFUNCTION(BlueprintPure, Category = "RPG|Health") bool IsDead() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Health") float GetHealth() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Health") float GetMaxHealth() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Mana") float GetMana() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Mana") float GetMaxMana() const;
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") int32 GetGold() const { return Gold; }
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") int32 GetUnspentStatPoints() const { return UnspentStatPoints; }
	UFUNCTION(BlueprintPure, Category = "RPG|Progression") int32 GetSkillPoints() const { return SkillPoints; }

	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Health") void OnHealthChanged(float NewHealth, float NewMaxHealth);
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Mana") void OnManaChanged(float NewMana, float NewMaxMana);
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Experience") void OnExperienceChanged(int32 NewExperience, int32 RequiredExperience);
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Experience") void OnLevelUp(int32 NewLevel);
	UFUNCTION(BlueprintImplementableEvent, Category = "RPG|Health") void OnPlayerDied();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS") TObjectPtr<UAPAttributeSet> Attributes;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS") TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RPG|Town", meta = (ClampMin = "0.0")) float TownRegenerationPercentPerSecond = 0.1f;

	/** Persistent currencies/progression. Inventory and equipment will use separate components later. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 Gold = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 UnspentStatPoints = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "RPG|Progression", meta = (ClampMin = "0")) int32 SkillPoints = 0;

private:
	bool bIsInCombat = false;
	bool bDefaultAbilitiesGranted = false;
	bool bWasDead = false;
	TSet<TWeakObjectPtr<AActor>> CombatSources;
	float TownRegenerationElapsed = 0.0f;
	float ApplyDamageWithDefense(float RawDamage);
	void LevelUp();
	void UpdateTownRegeneration(float DeltaTime);
	void UpdateCombatState();
	void GrantDefaultAbilities();
	void BindAttributeDelegates();
	void HandleHealthChanged(const FOnAttributeChangeData& ChangeData);
	void HandleManaChanged(const FOnAttributeChangeData& ChangeData);
	void HandleExperienceChanged(const FOnAttributeChangeData& ChangeData);
};
