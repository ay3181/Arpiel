#include "Arpiel/UI/GameScreen/Enemy/APEnemyNameplateWidget.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UAPEnemyNameplateWidget::SetEnemy(AEnemyBase* InEnemy)
{
	if (Enemy.Get() == InEnemy)
	{
		return;
	}

	UnbindFromEnemy();
	Enemy = InEnemy;
	BindToEnemy();
	RefreshName();
	RefreshHealth();
}

void UAPEnemyNameplateWidget::NativeDestruct()
{
	UnbindFromEnemy();
	Super::NativeDestruct();
}

void UAPEnemyNameplateWidget::BindToEnemy()
{
	if (AEnemyBase* EnemyActor = Enemy.Get())
	{
		EnemyHealthChangedHandle = EnemyActor->OnEnemyHealthChanged().AddUObject(this, &ThisClass::HandleEnemyHealthChanged);
	}
}

void UAPEnemyNameplateWidget::UnbindFromEnemy()
{
	if (AEnemyBase* EnemyActor = Enemy.Get())
	{
		EnemyActor->OnEnemyHealthChanged().Remove(EnemyHealthChangedHandle);
	}

	EnemyHealthChangedHandle.Reset();
}

void UAPEnemyNameplateWidget::RefreshName()
{
	if (EnemyNameText)
	{
		EnemyNameText->SetText(Enemy.IsValid() ? Enemy->GetEnemyDisplayName() : FText::GetEmpty());
	}
}

void UAPEnemyNameplateWidget::RefreshHealth()
{
	if (AEnemyBase* EnemyActor = Enemy.Get())
	{
		HandleEnemyHealthChanged(EnemyActor->GetHealth(), EnemyActor->GetMaxHealth());
	}
}

void UAPEnemyNameplateWidget::HandleEnemyHealthChanged(float NewHealth, float NewMaxHealth)
{
	if (HealthBar)
	{
		HealthBar->SetPercent(NewMaxHealth > 0.0f ? FMath::Clamp(NewHealth / NewMaxHealth, 0.0f, 1.0f) : 0.0f);
	}

	OnEnemyHealthUpdated(NewHealth, NewMaxHealth);
}
