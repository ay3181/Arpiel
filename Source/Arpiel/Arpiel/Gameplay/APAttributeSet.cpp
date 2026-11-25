#include "Arpiel/Gameplay/APAttributeSet.h"

#include "GameplayEffectExtension.h"

UAPAttributeSet::UAPAttributeSet()
{
	InitHealth(100.0f);
	InitMaxHealth(100.0f);
	InitHealthRegeneration(0.0f);
	InitMana(300.0f);
	InitMaxMana(300.0f);
	InitManaRegeneration(0.0f);
	InitLevel(1.0f);
	InitExperience(0.0f);
	InitExperienceToNextLevel(100.0f);
	InitPhysicalAttack(15.0f);
	InitMagicAttack(10.0f);
	InitDefense(5.0f);
	InitAttackSpeed(1.0f);
	InitCriticalChance(5.0f);
	InitCriticalDamage(150.0f);
	InitCooldownReduction(0.0f);
	InitLifeSteal(0.0f);
	InitMoveSpeed(500.0f);
	InitDodgeChance(0.0f);
	InitControlResistance(0.0f);
}

void UAPAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
	}
	else if (Attribute == GetMaxHealthAttribute() || Attribute == GetMaxManaAttribute() || Attribute == GetExperienceToNextLevelAttribute())
	{
		NewValue = FMath::Max(1.0f, NewValue);
	}
	else if (Attribute == GetLevelAttribute())
	{
		NewValue = FMath::Max(1.0f, NewValue);
	}
	else if (Attribute == GetAttackSpeedAttribute())
	{
		NewValue = FMath::Max(0.1f, NewValue);
	}
	else if (Attribute == GetCriticalDamageAttribute())
	{
		NewValue = FMath::Max(100.0f, NewValue);
	}
	else if (Attribute == GetCriticalChanceAttribute() || Attribute == GetLifeStealAttribute() || Attribute == GetDodgeChanceAttribute() || Attribute == GetControlResistanceAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 100.0f);
	}
	else if (Attribute == GetCooldownReductionAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 80.0f);
	}
	else if (Attribute == GetHealthRegenerationAttribute() || Attribute == GetManaRegenerationAttribute() || Attribute == GetMoveSpeedAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
}

void UAPAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}
	else if (Data.EvaluatedData.Attribute == GetManaAttribute())
	{
		SetMana(FMath::Clamp(GetMana(), 0.0f, GetMaxMana()));
	}
}
