#include "APStatusBarWidget.h"

#include "AbilitySystemComponent.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UAPStatusBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	BindToPlayerState();
}

void UAPStatusBarWidget::NativeDestruct()
{
	UnbindFromPlayerState();

	Super::NativeDestruct();
}

void UAPStatusBarWidget::BindToPlayerState()
{
	UnbindFromPlayerState();

	PlayerState = GetOwningPlayerState<AAPPlayerState>();
	if (!IsValid(PlayerState))
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystemComponent = PlayerState->GetAbilitySystemComponent();
	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}

	HealthChangedHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetHealthAttribute())
		.AddUObject(this, &ThisClass::HandleHealthChanged);
	ManaChangedHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetManaAttribute())
		.AddUObject(this, &ThisClass::HandleManaChanged);

	UpdateHealth();
	UpdateMana();
}

void UAPStatusBarWidget::UnbindFromPlayerState()
{
	if (IsValid(PlayerState))
	{
		if (UAbilitySystemComponent* AbilitySystemComponent = PlayerState->GetAbilitySystemComponent())
		{
			AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetHealthAttribute()).Remove(HealthChangedHandle);
			AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetManaAttribute()).Remove(ManaChangedHandle);
		}
	}

	HealthChangedHandle.Reset();
	ManaChangedHandle.Reset();
	PlayerState = nullptr;
}

void UAPStatusBarWidget::UpdateHealth()
{
	if (!IsValid(PlayerState))
	{
		return;
	}

	const float Health = PlayerState->GetHealth();
	const float MaxHealth = PlayerState->GetMaxHealth();
	if (HPText)
	{
		HPText->SetText(FText::Format(NSLOCTEXT("StatusBar", "HealthText", "{0} / {1}"), FMath::RoundToInt(Health), FMath::RoundToInt(MaxHealth)));
	}
	if (HPBar)
	{
		HPBar->SetPercent(MaxHealth > 0.0f ? FMath::Clamp(Health / MaxHealth, 0.0f, 1.0f) : 0.0f);
	}
}

void UAPStatusBarWidget::UpdateMana()
{
	if (!IsValid(PlayerState))
	{
		return;
	}

	const float Mana = PlayerState->GetMana();
	const float MaxMana = PlayerState->GetMaxMana();
	if (MPText)
	{
		MPText->SetText(FText::Format(NSLOCTEXT("StatusBar", "ManaText", "{0} / {1}"), FMath::RoundToInt(Mana), FMath::RoundToInt(MaxMana)));
	}
	if (MPBar)
	{
		MPBar->SetPercent(MaxMana > 0.0f ? FMath::Clamp(Mana / MaxMana, 0.0f, 1.0f) : 0.0f);
	}
}

void UAPStatusBarWidget::HandleHealthChanged(const FOnAttributeChangeData& ChangeData)
{
	UpdateHealth();
}

void UAPStatusBarWidget::HandleManaChanged(const FOnAttributeChangeData& ChangeData)
{
	UpdateMana();
}
