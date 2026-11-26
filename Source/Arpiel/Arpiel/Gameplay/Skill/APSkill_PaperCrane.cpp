#include "Arpiel/Gameplay/Skill/APSkill_PaperCrane.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

AAPSkill_PaperCrane::AAPSkill_PaperCrane()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(60.0f);
}

void AAPSkill_PaperCrane::CreateCraneMesh()
{
	if (!CraneMesh || CraneMeshComponent)
	{
		return;
	}
	CraneMeshComponent = NewObject<UStaticMeshComponent>(this);
	CraneMeshComponent->SetStaticMesh(CraneMesh);
	CraneMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CraneMeshComponent->SetGenerateOverlapEvents(false);
	CraneMeshComponent->SetupAttachment(GetRootComponent());
	CraneMeshComponent->RegisterComponent();
	CraneMeshComponent->SetRelativeScale3D(CraneMeshScale);
}

void AAPSkill_PaperCrane::OnSkillStartedCosmetic()
{
	CreateCraneMesh();
}

void AAPSkill_PaperCrane::MulticastCraneHit_Implementation(AEnemyBase* Enemy, FVector_NetQuantize HitLocation, float Damage)
{
	if (CraneMeshComponent) CraneMeshComponent->SetVisibility(false);
	OnCraneHit(Enemy, HitLocation, Damage);
}

void AAPSkill_PaperCrane::MulticastCraneFizzleStarted_Implementation()
{
	OnCraneFizzleStarted();
}

void AAPSkill_PaperCrane::MulticastCraneVanished_Implementation()
{
	if (CraneMeshComponent) CraneMeshComponent->SetVisibility(false);
	OnCraneVanished();
}

bool AAPSkill_PaperCrane::IsValidTarget(const AEnemyBase* Enemy)
{
	return IsValid(Enemy) && !Enemy->IsDead();
}

AEnemyBase* AAPSkill_PaperCrane::GetEnemyUnderCursor(const APawn* CasterPawn)
{
	const APlayerController* PC = CasterPawn ? Cast<APlayerController>(CasterPawn->GetController()) : nullptr;
	if (!PC)
	{
		return nullptr;
	}

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_GameTraceChannel2));
	FHitResult Hit;
	if (PC->GetHitResultUnderCursorForObjects(ObjectTypes, false, Hit))
	{
		AEnemyBase* Enemy = Cast<AEnemyBase>(Hit.GetActor());
		return IsValidTarget(Enemy) ? Enemy : nullptr;
	}
	return nullptr;
}

AEnemyBase* AAPSkill_PaperCrane::PickRandomEnemy() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const APawn* CasterPawn = GetCasterPawn();
	const FVector Origin = CasterPawn ? CasterPawn->GetActorLocation() : GetActorLocation();
	const float MaxDistSq = AutoTargetRadius > 0.0f ? FMath::Square(AutoTargetRadius) : TNumericLimits<float>::Max();

	TArray<AEnemyBase*> Candidates;
	for (TActorIterator<AEnemyBase> It(World); It; ++It)
	{
		AEnemyBase* Enemy = *It;
		if (IsValidTarget(Enemy) && FVector::DistSquared2D(Enemy->GetActorLocation(), Origin) <= MaxDistSq)
		{
			Candidates.Add(Enemy);
		}
	}
	return Candidates.Num() > 0 ? Candidates[FMath::RandRange(0, Candidates.Num() - 1)] : nullptr;
}

void AAPSkill_PaperCrane::DrawAimPreview(UWorld* World, const APawn* CasterPawn, const FVector& InTargetLocation, const FAPSkillDataRow& InSkillData) const
{
	const AEnemyBase* Enemy = GetEnemyUnderCursor(CasterPawn);
	if (!World || !Enemy)
	{
		return;
	}

	const FVector Feet = Enemy->GetActorLocation() - FVector(0.0f, 0.0f, Enemy->GetSimpleCollisionHalfHeight() - 5.0f);
	DrawDebugCircle(World, Feet, Enemy->GetSimpleCollisionRadius() + 30.0f, 32, FColor::Cyan, false, -1.0f, 0, 4.0f,
		FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
}

void AAPSkill_PaperCrane::OnSkillStarted()
{
	const APawn* CasterPawn = GetCasterPawn();
	const FVector Start = (CasterPawn ? CasterPawn->GetActorLocation() : GetActorLocation()) + FVector(0.0f, 0.0f, LaunchHeight);
	SetActorLocation(Start);

	CreateCraneMesh();

	// 1) Enemy the caster aimed at (sent with the cast), 2) enemy under a local cursor, 3) random enemy, 4) none -> fizzle.
	AEnemyBase* Target = Cast<AEnemyBase>(TargetActor.Get());
	if (!IsValidTarget(Target))
	{
		Target = GetEnemyUnderCursor(CasterPawn);
	}
	if (!Target)
	{
		Target = PickRandomEnemy();
	}

	// Launch toward the mouse point so the first frame already looks like it was "thrown" there.
	FVector LaunchDir = (TargetLocation - Start).GetSafeNormal2D();
	if (LaunchDir.IsNearlyZero())
	{
		LaunchDir = CasterPawn ? CasterPawn->GetActorForwardVector() : FVector::ForwardVector;
	}
	Velocity = LaunchDir * FlightSpeed;
	SetActorRotation(Velocity.Rotation());

	if (!Target)
	{
		StartFizzle();
		return;
	}
	CurrentTarget = Target;
}

void AAPSkill_PaperCrane::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Not initialised yet, or already done. Clients only follow the replicated movement.
	if (SkillId.IsNone() || bFinished || !HasAuthority())
	{
		return;
	}

	if (bFizzling)
	{
		TickFizzle(DeltaSeconds);
	}
	else
	{
		TickHoming(DeltaSeconds);
	}
}

void AAPSkill_PaperCrane::TickHoming(float DeltaSeconds)
{
	FlightElapsed += DeltaSeconds;
	if (FlightElapsed > MaxFlightTime)
	{
		StartFizzle();
		return;
	}

	// Target died / despawned -> pick another one. None left -> fizzle.
	AEnemyBase* Target = CurrentTarget.Get();
	if (!IsValidTarget(Target))
	{
		Target = PickRandomEnemy();
		CurrentTarget = Target;
		if (!Target)
		{
			StartFizzle();
			return;
		}
	}

	const FVector Location = GetActorLocation();
	const FVector Aim = Target->GetActorLocation();
	const FVector ToTarget = Aim - Location;
	const float HitDistance = Target->GetSimpleCollisionRadius() + HitRadius;

	// Close enough (also catches the case where this frame's step would overshoot).
	if (ToTarget.Size() <= HitDistance + FlightSpeed * DeltaSeconds * 0.5f)
	{
		HitTarget(Target);
		return;
	}

	// Rotate the current direction toward the target, limited by TurnRateDegrees.
	const FVector CurrentDir = Velocity.GetSafeNormal();
	const FVector DesiredDir = ToTarget.GetSafeNormal();
	const float AngleBetween = FMath::Acos(FMath::Clamp(FVector::DotProduct(CurrentDir, DesiredDir), -1.0f, 1.0f));
	const float MaxStep = FMath::DegreesToRadians(TurnRateDegrees) * DeltaSeconds;
	FVector NewDir = DesiredDir;
	if (AngleBetween > MaxStep && AngleBetween > KINDA_SMALL_NUMBER)
	{
		NewDir = FQuat::Slerp(CurrentDir.ToOrientationQuat(), DesiredDir.ToOrientationQuat(), MaxStep / AngleBetween).GetForwardVector();
	}

	Velocity = NewDir * FlightSpeed;
	SetActorLocationAndRotation(Location + Velocity * DeltaSeconds, Velocity.Rotation());

	if (bDrawDebug)
	{
		DrawDebugSphere(GetWorld(), GetActorLocation(), 15.0f, 8, FColor::Cyan, false, 0.0f, 0, 1.5f);
		DrawDebugLine(GetWorld(), Location, GetActorLocation(), FColor::Cyan, false, 0.6f, 0, 2.0f);
	}
}

void AAPSkill_PaperCrane::HitTarget(AEnemyBase* Enemy)
{
	bFinished = true;
	SetActorTickEnabled(false);

	const FVector HitLocation = Enemy->GetActorLocation();
	const float Damage = HitEnemy(Enemy);
	MulticastCraneHit(Enemy, HitLocation, Damage);

	if (bDrawDebug)
	{
		DrawDebugSphere(GetWorld(), HitLocation, Enemy->GetSimpleCollisionRadius() + HitRadius, 12, FColor::Red, false, 0.5f, 0, 3.0f);
	}

	SetLifeSpan(2.0f); // let OnCraneHit's VFX finish
}

void AAPSkill_PaperCrane::StartFizzle()
{
	if (bFizzling)
	{
		return;
	}
	bFizzling = true;
	FizzleElapsed = 0.0f;
	CurrentTarget = nullptr;

	const APawn* CasterPawn = GetCasterPawn();
	FizzleCenter = CasterPawn ? CasterPawn->GetActorLocation() : GetActorLocation();
	const FVector Offset = (GetActorLocation() - FizzleCenter).GetSafeNormal2D();
	FizzleAngle = Offset.IsNearlyZero() ? 0.0f : FMath::Atan2(Offset.Y, Offset.X);

	MulticastCraneFizzleStarted();

	if (FizzleTime <= 0.0f)
	{
		FinishFizzle();
	}
}

void AAPSkill_PaperCrane::TickFizzle(float DeltaSeconds)
{
	FizzleElapsed += DeltaSeconds;
	if (FizzleElapsed >= FizzleTime)
	{
		FinishFizzle();
		return;
	}

	// Follow the caster while circling.
	if (const APawn* CasterPawn = GetCasterPawn())
	{
		FizzleCenter = CasterPawn->GetActorLocation();
	}

	const float AngularSpeed = FlightSpeed / FMath::Max(FizzleOrbitRadius, 1.0f); // rad/s
	FizzleAngle += AngularSpeed * DeltaSeconds * 0.5f;
	const FVector Desired = FizzleCenter
		+ FVector(FMath::Cos(FizzleAngle), FMath::Sin(FizzleAngle), 0.0f) * FizzleOrbitRadius
		+ FVector(0.0f, 0.0f, LaunchHeight);

	// Ease from wherever the crane was into the orbit.
	const FVector Location = GetActorLocation();
	const FVector NewLocation = FMath::VInterpTo(Location, Desired, DeltaSeconds, 8.0f);
	const FVector Move = NewLocation - Location;
	SetActorLocationAndRotation(NewLocation, Move.IsNearlyZero() ? GetActorRotation() : Move.Rotation());

	if (bDrawDebug)
	{
		DrawDebugSphere(GetWorld(), NewLocation, 15.0f, 8, FColor::Silver, false, 0.0f, 0, 1.5f);
	}
}

void AAPSkill_PaperCrane::FinishFizzle()
{
	bFinished = true;
	SetActorTickEnabled(false);

	if (Caster.IsValid())
	{
		Caster->RefundSkill(SkillId, FizzleManaRefundRatio, FizzleCooldownRatio);
	}

	MulticastCraneVanished();
	SetLifeSpan(1.0f);
}
