#include "Arpiel/Gameplay/Skill/APSkillActor.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AAPSkillActor::AAPSkillActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	bReplicates = true;
	SetReplicateMovement(false);
}

void AAPSkillActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AAPSkillActor, SkillId, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AAPSkillActor, TargetLocation, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AAPSkillActor, ReplicatedCaster, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AAPSkillActor, RandomSeed, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AAPSkillActor, TargetActor, COND_InitialOnly);
}

void AAPSkillActor::BeginPlay()
{
	Super::BeginPlay();
	bLocalBeginPlayDone = true;
	if (!HasAuthority())
	{
		TryStartFromReplication();
	}
}

void AAPSkillActor::OnRep_CastInfo()
{
	TryStartFromReplication();
}

void AAPSkillActor::TryStartFromReplication()
{
	if (bSkillStarted || HasAuthority() || SkillId.IsNone() || !ReplicatedCaster || !bLocalBeginPlayDone)
	{
		return;
	}
	Caster = ReplicatedCaster;
	if (!ReplicatedCaster->GetSkillData(SkillId, SkillData))
	{
		return;
	}
	RandomStream.Initialize(RandomSeed);
	bSkillStarted = true;
	if (SimulatesOnClients())
	{
		OnSkillStarted();
	}
	else
	{
		OnSkillStartedCosmetic();
	}
	if (IsValid(this))
	{
		ReceiveSkillStarted();
	}
}

void AAPSkillActor::InitSkill(FName InSkillId, AAPPlayerState* InCaster, const FVector& InTargetLocation, AActor* InTargetActor)
{
	SkillId = InSkillId;
	Caster = InCaster;
	ReplicatedCaster = InCaster;
	TargetLocation = InTargetLocation;
	TargetActor = InTargetActor;
	RandomSeed = FMath::Rand();
	RandomStream.Initialize(RandomSeed);

	if (!InCaster || !InCaster->GetSkillData(SkillId, SkillData))
	{
		Destroy();
		return;
	}

	StartSkill();
}

void AAPSkillActor::StartSkill()
{
	bSkillStarted = true;
	OnSkillStarted();
	if (IsValid(this))
	{
		ReceiveSkillStarted();
	}
}

void AAPSkillActor::DrawAimPreview(UWorld* World, const APawn* CasterPawn, const FVector& InTargetLocation, const FAPSkillDataRow& InSkillData) const
{
	if (!World || !CasterPawn)
	{
		return;
	}

	const FVector Up(0.0f, 0.0f, 5.0f);
	const FVector Feet = CasterPawn->GetActorLocation() - FVector(0.0f, 0.0f, CasterPawn->GetSimpleCollisionHalfHeight());
	if (InSkillData.Range > 0.0f)
	{
		DrawDebugCircle(World, Feet + Up, InSkillData.Range, 64, FColor(80, 160, 255), false, -1.0f, 0, 1.5f,
			FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
	}
	DrawDebugCircle(World, InTargetLocation + Up, InSkillData.AreaRadius, 48, FColor::Orange, false, -1.0f, 0, 3.0f,
		FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
}

APawn* AAPSkillActor::GetCasterPawn() const
{
	return Caster.IsValid() ? Caster->GetPawn() : nullptr;
}

int32 AAPSkillActor::HitEnemiesInRadius(const FVector& Center, float Radius, int32 MaxTargets)
{
	const TArray<AEnemyBase*> Enemies = FindEnemiesInRadius(Center, Radius, MaxTargets);
	for (AEnemyBase* Enemy : Enemies)
	{
		HitEnemy(Enemy);
	}
	return Enemies.Num();
}

TArray<AEnemyBase*> AAPSkillActor::FindEnemiesInRadius(const FVector& Center, float Radius, int32 MaxTargets) const
{
	TArray<AEnemyBase*> Enemies;
	UWorld* World = GetWorld();
	if (!World || Radius <= 0.0f)
	{
		return Enemies;
	}

	// Same vertical "cylinder" test as AAPPlayerController::ApplySkillAreaHit.
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(APSkillActorArea), false, GetCasterPawn());
	World->OverlapMultiByObjectType(Overlaps, Center + FVector(0.0f, 0.0f, 100.0f), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_GameTraceChannel2), FCollisionShape::MakeCapsule(Radius, Radius + 200.0f), Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AEnemyBase* Enemy = Cast<AEnemyBase>(Overlap.GetActor());
		if (Enemy && !Enemy->IsDead())
		{
			Enemies.AddUnique(Enemy);
		}
	}

	Enemies.Sort([&Center](const AEnemyBase& A, const AEnemyBase& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Center) < FVector::DistSquared2D(B.GetActorLocation(), Center);
	});
	if (MaxTargets > 0 && Enemies.Num() > MaxTargets)
	{
		Enemies.SetNum(MaxTargets);
	}
	return Enemies;
}

float AAPSkillActor::HitEnemy(AEnemyBase* Enemy, float HitScale)
{
	// Clients run the same skill for visuals only; damage is server authoritative.
	if (!HasAuthority() || !Enemy || Enemy->IsDead() || !Caster.IsValid())
	{
		return 0.0f;
	}
	bool bCritical = false;
	return Caster->ApplySkillHit(SkillId, Enemy, bCritical, HitScale);
}

const FName AAPSkillActor::GiantSizeTag(TEXT("Size.Giant"));

bool AAPSkillActor::IsGiantEnemy(const AActor* Enemy)
{
	return Enemy && Enemy->ActorHasTag(GiantSizeTag);
}

FVector AAPSkillActor::GetCastDirection2D(const APawn* CasterPawn, const FVector& InTargetLocation)
{
	if (!CasterPawn)
	{
		return FVector::ForwardVector;
	}
	FVector Direction = (InTargetLocation - CasterPawn->GetActorLocation()).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = CasterPawn->GetActorForwardVector().GetSafeNormal2D();
	}
	return Direction.IsNearlyZero() ? FVector::ForwardVector : Direction;
}

bool AAPSkillActor::SnapToGround(FVector& InOutLocation) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(APSkillActorGround), false, GetCasterPawn());
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, InOutLocation + FVector(0.0f, 0.0f, 500.0f), InOutLocation - FVector(0.0f, 0.0f, 2000.0f), ECC_GameTraceChannel1, Params))
	{
		InOutLocation = Hit.ImpactPoint;
		return true;
	}
	return false;
}
