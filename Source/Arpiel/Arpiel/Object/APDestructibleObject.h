// Server-authoritative, shared destructible prop with a Chaos Geometry Collection.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "APDestructibleObject.generated.h"

class AController;
class UGeometryCollectionComponent;
class USceneComponent;

/** Shared breakable prop. Only the first killing blow awards gold and starts the fracture. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API AAPDestructibleObject : public AActor
{
	GENERATED_BODY()

public:
	AAPDestructibleObject();
	virtual void BeginPlay() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Destructible") bool IsDestroyed() const { return bDestroyed; }
	UFUNCTION(BlueprintPure, Category = "Destructible") float GetHealth() const { return CurrentHealth; }
	UFUNCTION(BlueprintPure, Category = "Destructible") float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Destructible") void OnDamaged(float NewHealth, float InMaxHealth);
	UFUNCTION(BlueprintImplementableEvent, Category = "Destructible") void OnDestroyed(AController* DestroyingController);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Destructible") TObjectPtr<USceneComponent> Root;
	/** Assign a Geometry Collection asset in a child Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Destructible") TObjectPtr<UGeometryCollectionComponent> FractureCollection;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Destructible|Stats", meta = (ClampMin = "1.0")) float MaxHealth = 30.0f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "Destructible|Stats") float CurrentHealth = 30.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Destructible|Rewards", meta = (ClampMin = "0")) int32 GoldReward = 3;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Destructible|Fracture", meta = (ClampMin = "0.0")) float FractureRadius = 150.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Destructible|Fracture", meta = (ClampMin = "0.0")) float FractureStrain = 100000.0f;

private:
	UPROPERTY(ReplicatedUsing = OnRep_Destroyed) bool bDestroyed = false;
	bool bFracturePlayed = false;
	UFUNCTION() void OnRep_Destroyed();
	UFUNCTION(NetMulticast, Reliable) void MulticastPlayFracture(AController* DestroyingController);
	void DestroyShared(AController* DestroyingController, const FVector& HitLocation);
	void PlayFracture(AController* DestroyingController, const FVector& HitLocation);
};
