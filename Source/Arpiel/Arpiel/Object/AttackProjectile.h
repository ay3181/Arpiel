#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AttackProjectile.generated.h"

class UDamageType;
class UProjectileMovementComponent;
class UCapsuleComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;

struct FHitResult;

UCLASS()
class ARPIEL_API AAttackProjectile : public AActor
{
	GENERATED_BODY()

public:
	AAttackProjectile();

	/**
	 * Arms this projectile and begins straight-line movement. Call this once
	 * immediately after spawning, using the mouse aim direction captured at
	 * that moment.
	 */
	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void LaunchInDirection(const FVector& WorldDirection, float InDamage, bool bInIsCritical = false);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	/** Vertical hit volume. Its size is driven by the values below in Blueprint children. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Collision")
	TObjectPtr<UCapsuleComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> ProjectileMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	/** Units per second. A Blueprint child may tune this for each character. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Movement", meta = (ClampMin = "0.0"))
	float Speed = 1800.0f;

	/** Maximum flight time before an unblocked projectile destroys itself. Configure per projectile Blueprint. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Movement", meta = (ClampMin = "0.1", UIMin = "0.1"))
	float ProjectileLifeSpan = 3.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Damage")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Projectile|Damage")
	float Damage = 0.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Projectile|Damage")
	bool bIsCritical = false;

	/** Implement in a Blueprint child to spawn the impact Niagara/SFX. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Projectile|Effects")
	void OnProjectileImpact(AActor* HitActor, FVector ImpactLocation, FVector ImpactNormal);

private:
	bool bHasImpacted = false;
	bool bHasLaunched = false;

	/**
	 * Server sets this once; clients start an identical local flight from it (smooth, no movement replication).
	 * Damage is applied only on the server; clients merely play the impact effect.
	 */
	UPROPERTY(ReplicatedUsing = OnRep_LaunchDirection)
	FVector_NetQuantizeNormal ReplicatedLaunchDirection;

	UFUNCTION()
	void OnRep_LaunchDirection();

	void StartFlight(const FVector& Direction);

	UFUNCTION()
	void HandleCollisionHit(
		UPrimitiveComponent* HitComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComponent,
		FVector NormalImpulse,
		const FHitResult& Hit);

	UFUNCTION()
	void HandleCollisionOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	void HandleImpact(AActor* HitActor, const FVector& ImpactLocation, const FVector& ImpactNormal);
	bool ShouldIgnoreActor(const AActor* OtherActor) const;
};
