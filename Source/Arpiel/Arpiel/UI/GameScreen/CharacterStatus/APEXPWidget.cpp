#include "APEXPWidget.h"
#include "AbilitySystemComponent.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UAPEXPWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	BindToPlayerState();
}

void UAPEXPWidget::NativeDestruct()
{
	UnbindFromPlayerState();
	
	Super::NativeDestruct();
}

void UAPEXPWidget::BindToPlayerState()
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
	
	LevelChangedHandle = AbilitySystemComponent
		->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetLevelAttribute())
		.AddUObject(this, &ThisClass::HandleLevelChanged);
	EXPChangedHandle = AbilitySystemComponent
	->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetExperienceAttribute())
		.AddUObject(this, &ThisClass::HandleEXPChanged);

	UpdateLevel();
	UpdateEXP();
}

void UAPEXPWidget::UnbindFromPlayerState()
{
	if (IsValid(PlayerState))
	{
		if (UAbilitySystemComponent* AbilitySystemComponent = PlayerState->GetAbilitySystemComponent())
		{
			AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetLevelAttribute()).Remove(LevelChangedHandle);
			AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetExperienceAttribute()).Remove(EXPChangedHandle);
		}
	}
	
	LevelChangedHandle.Reset();
	EXPChangedHandle.Reset();
	PlayerState = nullptr;
}

void UAPEXPWidget::UpdateLevel()
{
	if (!IsValid(PlayerState) || !LevelText)
	{
		return;
	}

	LevelText->SetText(FText::Format(NSLOCTEXT("Experience", "Level", "LV. {0}"), PlayerState->GetCharacterLevel()));
}

void UAPEXPWidget::UpdateEXP()
{
	if (!IsValid(PlayerState))
	{
		return;
	}

	const float EXP = PlayerState->GetExperience();
	const float RequiredEXP = PlayerState->GetExperienceToNextLevel();
	const float EXPPercent = RequiredEXP > 0.0f
		? FMath::Clamp(EXP / RequiredEXP, 0.0f, 1.0f)
		: 0.0f;
	
	if (EXPText)
	{
		EXPText->SetText(FText::FromString(FString::Printf(TEXT("%.2f%%"), EXPPercent * 100.0f)));
	}
	if (EXPBar)
	{
		EXPBar->SetPercent(EXPPercent);
	}
}

void UAPEXPWidget::HandleLevelChanged(const FOnAttributeChangeData& ChangeData)
{
	UpdateLevel();
}

void UAPEXPWidget::HandleEXPChanged(const FOnAttributeChangeData& ChangeData)
{
	UpdateEXP();
}
