#include "HealthComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentStability = MaxStability;

	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::HandleOwnerDamaged);
	}
}

float UHealthComponent::GetStabilityPercent() const
{
	return MaxStability > 0.0f ? CurrentStability / MaxStability : 0.0f;
}

void UHealthComponent::RestoreFullStability()
{
	bIsDepleted = false;
	bCanReceiveDamage = true;
	CurrentStability = MaxStability;
	OnStabilityChanged.Broadcast(CurrentStability, MaxStability);
}

void UHealthComponent::RestoreStability(float Amount)
{
	if (bIsDepleted || Amount <= 0.0f)
	{
		return;
	}

	CurrentStability = FMath::Clamp(CurrentStability + Amount, 0.0f, MaxStability);
	OnStabilityChanged.Broadcast(CurrentStability, MaxStability);
}

void UHealthComponent::HandleOwnerDamaged(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (bIsDepleted || !bCanReceiveDamage || Damage <= 0.0f)
	{
		return;
	}

	CurrentStability = FMath::Max(0.0f, CurrentStability - Damage);
	OnStabilityChanged.Broadcast(CurrentStability, MaxStability);

	if (CurrentStability <= 0.0f)
	{
		bIsDepleted = true;
		OnStabilityDepleted.Broadcast();
		return;
	}

	if (DamageInvulnerabilitySeconds > 0.0f)
	{
		bCanReceiveDamage = false;
		GetWorld()->GetTimerManager().SetTimer(DamageInvulnerabilityTimer, this, &UHealthComponent::ResetDamageInvulnerability, DamageInvulnerabilitySeconds, false);
	}
}

void UHealthComponent::ResetDamageInvulnerability()
{
	bCanReceiveDamage = true;
}
