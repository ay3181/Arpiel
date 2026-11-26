#include "AttackProjectile.h"

#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Arpiel/UI/GameScreen/Damage/APDamageNumberComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

AAttackProjectile::AAttackProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Collision"));
	SetRootComponent(Collision);

	Collision->InitCapsuleSize(14.0f, 70.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Collision->SetGenerateOverlapEvents(true);

	Collision->OnComponentHit.AddDynamic(this, &AAttackProjectile::HandleCollisionHit);
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AAttackProjectile::HandleCollisionOverlap);

	// Art-only component: collision must remain disabled here.
	ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
	ProjectileMesh->SetupAttachment(Collision);
	ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ProjectileMesh->SetGenerateOverlapEvents(false);
	ProjectileMesh->SetReceivesDecals(false);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = Collision;
	ProjectileMovement->InitialSpeed = Speed;
	ProjectileMovement->MaxSpeed = Speed;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	// The projectile must not move in its actor-forward direction before the
	// caller has supplied the cursor direction through LaunchInDirection.
	ProjectileMovement->SetAutoActivate(false);

	InitialLifeSpan = ProjectileLifeSpan;

	bReplicates = true;
	SetReplicateMovement(false);
}

void AAttackProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AAttackProjectile, ReplicatedLaunchDirection, COND_InitialOnly);
}

void AAttackProjectile::OnRep_LaunchDirection()
{
	if (!bHasLaunched && !ReplicatedLaunchDirection.IsNearlyZero())
	{
		StartFlight(ReplicatedLaunchDirection);
	}
}

void AAttackProjectile::LaunchInDirection(const FVector& WorldDirection, float InDamage, bool bInIsCritical)
{
	const FVector Direction = WorldDirection.GetSafeNormal();

	if (Direction.IsNearlyZero())
	{
		Destroy();
		return;
	}

	Damage = InDamage;
	bIsCritical = bInIsCritical;
	ReplicatedLaunchDirection = Direction;
	StartFlight(Direction);
}

void AAttackProjectile::StartFlight(const FVector& Direction)
{
	bHasLaunched = true;

	// Projectile collision responses alone are not enough when the owner's
	// capsule blocks WorldDynamic. Add mutual movement ignores so the caster
	// and their projectile never push, block, or overlap each other.
	if (AActor* LaunchOwner = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(LaunchOwner, true);
		if (UPrimitiveComponent* OwnerRoot = Cast<UPrimitiveComponent>(LaunchOwner->GetRootComponent()))
		{
			OwnerRoot->IgnoreActorWhenMoving(this, true);
		}
	}
	if (APawn* LaunchInstigator = GetInstigator())
	{
		Collision->IgnoreActorWhenMoving(LaunchInstigator, true);
		if (UPrimitiveComponent* InstigatorRoot = Cast<UPrimitiveComponent>(LaunchInstigator->GetRootComponent()))
		{
			InstigatorRoot->IgnoreActorWhenMoving(this, true);
		}
	}

	// Keep tunable Blueprint values authoritative if this function is called
	// after the native constructor has run.
	// A zero lifespan disables AActor's automatic destruction, so always retain
	// a small positive limit even if an older Blueprint stored an invalid value.
	SetLifeSpan(FMath::Max(0.1f, ProjectileLifeSpan));
	ProjectileMovement->InitialSpeed = Speed;
	ProjectileMovement->MaxSpeed = Speed;

	SetActorRotation(Direction.Rotation());

	ProjectileMovement->Velocity = Direction * Speed;
	ProjectileMovement->UpdateComponentVelocity();
	ProjectileMovement->Activate(true);
}

void AAttackProjectile::HandleCollisionHit(
	UPrimitiveComponent* HitComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComponent,
	FVector NormalImpulse,
	const FHitResult& Hit)
{
	if (ShouldIgnoreActor(OtherActor))
	{
		return;
	}

	const FVector ImpactLocation = Hit.ImpactPoint.IsNearlyZero()
		? GetActorLocation()
		: FVector(Hit.ImpactPoint.X, Hit.ImpactPoint.Y, Hit.ImpactPoint.Z);

	const FVector ImpactNormal = Hit.ImpactNormal.IsNearlyZero()
		? -GetVelocity().GetSafeNormal()
		: FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, Hit.ImpactNormal.Z);

	HandleImpact(OtherActor, ImpactLocation, ImpactNormal);
}

void AAttackProjectile::HandleCollisionOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComponent,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (ShouldIgnoreActor(OtherActor))
	{
		return;
	}

	const FVector ImpactLocation = bFromSweep
		? FVector(SweepResult.ImpactPoint.X, SweepResult.ImpactPoint.Y, SweepResult.ImpactPoint.Z)
		: GetActorLocation();

	const FVector ImpactNormal = bFromSweep
		? FVector(SweepResult.ImpactNormal.X, SweepResult.ImpactNormal.Y, SweepResult.ImpactNormal.Z)
		: -GetVelocity().GetSafeNormal();

	HandleImpact(OtherActor, ImpactLocation, ImpactNormal);
}

void AAttackProjectile::HandleImpact(
	AActor* HitActor,
	const FVector& ImpactLocation,
	const FVector& ImpactNormal)
{
	if (!bHasLaunched || bHasImpacted)
	{
		return;
	}

	bHasImpacted = true;

	if (!HasAuthority())
	{
		// Cosmetic copy: show the impact and vanish; the server's copy deals the damage and is destroyed.
		OnProjectileImpact(HitActor, ImpactLocation, ImpactNormal);
		ProjectileMovement->StopMovementImmediately();
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		return;
	}

	if (HitActor && Damage > 0.0f)
	{
		const float FinalDamage = UGameplayStatics::ApplyDamage(
			HitActor,
			Damage,
			GetInstigatorController(),
			this,
			DamageTypeClass);

		if (UAPDamageNumberComponent* DamageNumberComponent = HitActor->FindComponentByClass<UAPDamageNumberComponent>())
		{
			DamageNumberComponent->ShowDamage(FinalDamage, bIsCritical);
		}
	}

	OnProjectileImpact(HitActor, ImpactLocation, ImpactNormal);
	Destroy();
}

bool AAttackProjectile::ShouldIgnoreActor(const AActor* OtherActor) const
{
	return !OtherActor
		|| OtherActor == this
		|| OtherActor == GetOwner()
		|| OtherActor == GetInstigator();
}
