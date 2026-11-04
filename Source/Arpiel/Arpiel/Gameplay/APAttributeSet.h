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

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health")
	FGameplayAttributeData Health;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Health);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health")
	FGameplayAttributeData MaxHealth;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, MaxHealth);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health")
	FGameplayAttributeData HealthRegeneration;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, HealthRegeneration);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Mana")
	FGameplayAttributeData Mana;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Mana);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Mana")
	FGameplayAttributeData MaxMana;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, MaxMana);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Mana")
	FGameplayAttributeData ManaRegeneration;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, ManaRegeneration);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Progression")
	FGameplayAttributeData Level;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Level);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Progression")
	FGameplayAttributeData Experience;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Experience);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Progression")
	FGameplayAttributeData ExperienceToNextLevel;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, ExperienceToNextLevel);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Stats")
	FGameplayAttributeData PhysicalAttack;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, PhysicalAttack);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Stats")
	FGameplayAttributeData MagicAttack;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, MagicAttack);

	/** Flat defense applied to all incoming damage. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Stats")
	FGameplayAttributeData Defense;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, Defense);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData AttackSpeed;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, AttackSpeed);

	/** Percentage chance, in the range 0-100. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData CriticalChance;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, CriticalChance);

	/** Percentage of normal damage dealt by a critical hit. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData CriticalDamage;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, CriticalDamage);

	/** Percentage reduction to ability cooldowns, capped at 80. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData CooldownReduction;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, CooldownReduction);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData LifeSteal;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, LifeSteal);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Movement")
	FGameplayAttributeData MoveSpeed;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, MoveSpeed);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Survival")
	FGameplayAttributeData DodgeChance;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, DodgeChance);

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Survival")
	FGameplayAttributeData ControlResistance;
	AP_ATTRIBUTE_ACCESSORS(UAPAttributeSet, ControlResistance);

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
};
