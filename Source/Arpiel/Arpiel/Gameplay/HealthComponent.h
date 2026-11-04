// Core health/stability state shared by the player and bug monsters.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStabilityChanged, float, CurrentStability, float, MaxStability);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStabilityDepleted);

/**
 * Small, reusable health component. The player-facing term is "Stability";
 * enemy Blueprints can label the same values as bug integrity.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class ARPIEL_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stability", meta = (ClampMin = "1.0"))
	float MaxStability = 100.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stability")
	float CurrentStability = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stability", meta = (ClampMin = "0.0"))
	float DamageInvulnerabilitySeconds = 0.15f;

	UPROPERTY(BlueprintAssignable, Category = "Stability")
	FOnStabilityChanged OnStabilityChanged;

	UPROPERTY(BlueprintAssignable, Category = "Stability")
	FOnStabilityDepleted OnStabilityDepleted;

	UFUNCTION(BlueprintPure, Category = "Stability")
	bool IsDepleted() const { return bIsDepleted; }

	UFUNCTION(BlueprintPure, Category = "Stability")
	float GetStabilityPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Stability")
	void RestoreFullStability();

	UFUNCTION(BlueprintCallable, Category = "Stability")
	void RestoreStability(float Amount);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOwnerDamaged(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	void ResetDamageInvulnerability();

	bool bIsDepleted = false;
	bool bCanReceiveDamage = true;
	FTimerHandle DamageInvulnerabilityTimer;
};
