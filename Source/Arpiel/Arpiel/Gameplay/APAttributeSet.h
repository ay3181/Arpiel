// Gameplay Ability System attributes shared by player and enemy combatants.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "APAttributeSet.generated.h"

#define AP_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Authoritative combat values.  Gameplay Effects and abilities should modify
 * these attributes instead of maintaining duplicate health/stat variables.
 */
UCLASS()
class ARPIEL_API UAPAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UAPAttributeSet();

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Attributes|Health")
	FGameplayAttributeData Health;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Health);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Attributes|Health")
	FGameplayAttributeData MaxHealth;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, MaxHealth);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_HealthRegeneration, Category = "Attributes|Health")
	FGameplayAttributeData HealthRegeneration;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, HealthRegeneration);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "Attributes|Mana")
	FGameplayAttributeData Mana;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Mana);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "Attributes|Mana")
	FGameplayAttributeData MaxMana;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, MaxMana);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ManaRegeneration, Category = "Attributes|Mana")
	FGameplayAttributeData ManaRegeneration;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, ManaRegeneration);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Level, Category = "Attributes|Progression")
	FGameplayAttributeData Level;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Level);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Experience, Category = "Attributes|Progression")
	FGameplayAttributeData Experience;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Experience);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ExperienceToNextLevel, Category = "Attributes|Progression")
	FGameplayAttributeData ExperienceToNextLevel;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, ExperienceToNextLevel);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_PhysicalAttack, Category = "Attributes|Stats")
	FGameplayAttributeData PhysicalAttack;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, PhysicalAttack);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MagicAttack, Category = "Attributes|Stats")
	FGameplayAttributeData MagicAttack;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, MagicAttack);

	/** Flat defense applied to all incoming damage. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Defense, Category = "Attributes|Stats")
	FGameplayAttributeData Defense;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Defense);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_AttackSpeed, Category = "Attributes|Combat")
	FGameplayAttributeData AttackSpeed;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, AttackSpeed);

	/** Percentage chance, in the range 0-100. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_CriticalChance, Category = "Attributes|Combat")
	FGameplayAttributeData CriticalChance;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, CriticalChance);

	/** Percentage of normal damage dealt by a critical hit. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_CriticalDamage, Category = "Attributes|Combat")
	FGameplayAttributeData CriticalDamage;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, CriticalDamage);

	/** Percentage reduction to ability cooldowns, capped at 80. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_CooldownReduction, Category = "Attributes|Combat")
	FGameplayAttributeData CooldownReduction;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, CooldownReduction);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_LifeSteal, Category = "Attributes|Combat")
	FGameplayAttributeData LifeSteal;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, LifeSteal);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MoveSpeed, Category = "Attributes|Movement")
	FGameplayAttributeData MoveSpeed;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, MoveSpeed);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_DodgeChance, Category = "Attributes|Survival")
	FGameplayAttributeData DodgeChance;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, DodgeChance);

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ControlResistance, Category = "Attributes|Survival")
	FGameplayAttributeData ControlResistance;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, ControlResistance);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

protected:
	UFUNCTION() void OnRep_Health(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_HealthRegeneration(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_Mana(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_MaxMana(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_ManaRegeneration(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_Level(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_Experience(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_ExperienceToNextLevel(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_PhysicalAttack(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_MagicAttack(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_Defense(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_AttackSpeed(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_CriticalChance(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_CriticalDamage(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_CooldownReduction(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_LifeSteal(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_MoveSpeed(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_DodgeChance(const FGameplayAttributeData& OldValue);
	UFUNCTION() void OnRep_ControlResistance(const FGameplayAttributeData& OldValue);
};
