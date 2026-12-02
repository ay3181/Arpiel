#include "Arpiel/UI/Character/APCharacterStatsWidget.h"

#include "AbilitySystemComponent.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"
#include "Components/TextBlock.h"

void UAPCharacterStatsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindPlayerState();
	RefreshStats();
}

void UAPCharacterStatsWidget::NativeDestruct()
{
	UnbindPlayerState();
	Super::NativeDestruct();
}

void UAPCharacterStatsWidget::BindPlayerState()
{
	UnbindPlayerState();
	PlayerState = ViewedPlayer.IsValid() ? ViewedPlayer.Get() : GetOwningPlayerState<AAPPlayerState>();
	if (!PlayerState) return;
	if (UAbilitySystemComponent* AbilitySystem = PlayerState->GetAbilitySystemComponent())
	{
		for (const FGameplayAttribute& Attribute : { UAPAttributeSet::GetPhysicalAttackAttribute(), UAPAttributeSet::GetMagicAttackAttribute(), UAPAttributeSet::GetDefenseAttribute(), UAPAttributeSet::GetCriticalChanceAttribute(), UAPAttributeSet::GetCriticalDamageAttribute(), UAPAttributeSet::GetLevelAttribute(), UAPAttributeSet::GetMaxHealthAttribute(), UAPAttributeSet::GetMaxManaAttribute() })
		{
			AttributeChangedHandles.Add(AbilitySystem->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &ThisClass::HandleStatChanged));
		}
	}
}

void UAPCharacterStatsWidget::SetViewedPlayer(AAPPlayerState* InPlayer)
{
	ViewedPlayer = InPlayer;
	BindPlayerState();
	RefreshStats();
}

void UAPCharacterStatsWidget::UnbindPlayerState()
{
	if (PlayerState)
	{
		if (UAbilitySystemComponent* AbilitySystem = PlayerState->GetAbilitySystemComponent())
		{
			const TArray<FGameplayAttribute> Attributes = { UAPAttributeSet::GetPhysicalAttackAttribute(), UAPAttributeSet::GetMagicAttackAttribute(), UAPAttributeSet::GetDefenseAttribute(), UAPAttributeSet::GetCriticalChanceAttribute(), UAPAttributeSet::GetCriticalDamageAttribute(), UAPAttributeSet::GetLevelAttribute(), UAPAttributeSet::GetMaxHealthAttribute(), UAPAttributeSet::GetMaxManaAttribute() };
			for (int32 Index = 0; Index < Attributes.Num() && Index < AttributeChangedHandles.Num(); ++Index) AbilitySystem->GetGameplayAttributeValueChangeDelegate(Attributes[Index]).Remove(AttributeChangedHandles[Index]);
		}
	}
	AttributeChangedHandles.Reset();
	PlayerState = nullptr;
}

void UAPCharacterStatsWidget::RefreshStats()
{
	if (!PlayerState || !PlayerState->GetAttributes()) return;
	const UAPAttributeSet* Attributes = PlayerState->GetAttributes();
	if (PhysicalAttackText) PhysicalAttackText->SetText(FText::AsNumber(FMath::RoundToInt(Attributes->GetPhysicalAttack())));
	if (MagicAttackText) MagicAttackText->SetText(FText::AsNumber(FMath::RoundToInt(Attributes->GetMagicAttack())));
	if (DefenseText) DefenseText->SetText(FText::AsNumber(FMath::RoundToInt(Attributes->GetDefense())));
	if (CriticalChanceText) CriticalChanceText->SetText(FText::Format(NSLOCTEXT("Character", "CriticalChance", "{0}%"), Attributes->GetCriticalChance()));
	if (CriticalDamageText) CriticalDamageText->SetText(FText::Format(NSLOCTEXT("Character", "CriticalDamage", "{0}%"), Attributes->GetCriticalDamage()));
	if (LevelText) LevelText->SetText(FText::Format(NSLOCTEXT("Character", "Level", "LV. {0}"), PlayerState->GetCharacterLevel()));
	if (CombatPowerText) CombatPowerText->SetText(FText::AsNumber(FMath::RoundToInt(PlayerState->GetCombatPower())));
	if (MaxHealthText) MaxHealthText->SetText(FText::AsNumber(FMath::RoundToInt(Attributes->GetMaxHealth())));
	if (MaxManaText) MaxManaText->SetText(FText::AsNumber(FMath::RoundToInt(Attributes->GetMaxMana())));
}

void UAPCharacterStatsWidget::HandleStatChanged(const FOnAttributeChangeData&)
{
	RefreshStats();
}
