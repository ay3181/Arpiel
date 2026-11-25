#include "Arpiel/Gameplay/Skill/APSkill_ThousandPlanes.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/PlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

AAPSkill_ThousandPlanes::AAPSkill_ThousandPlanes()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	CloseUpCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CloseUpCamera"));
	CloseUpCamera->SetupAttachment(GetRootComponent());
	CloseUpCamera->SetFieldOfView(55.0f);

	SweepRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SweepRoot"));
	SweepRoot->SetupAttachment(GetRootComponent());

	FinalPlaneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("FinalPlaneRoot"));
	FinalPlaneRoot->SetupAttachment(GetRootComponent());
}

// ------------------------------------------------------------------ helpers

APlayerController* AAPSkill_ThousandPlanes::GetCasterLocalController() const
{
	const APawn* CasterPawn = GetCasterPawn();
	APlayerController* PC = CasterPawn ? Cast<APlayerController>(CasterPawn->GetController()) : nullptr;
	return PC && PC->IsLocalController() ? PC : nullptr;
}

void AAPSkill_ThousandPlanes::ComputeSweepPath(const APawn* CasterPawn, const FVector& InTargetLocation, float Range,
	FVector& OutDirection, FVector& OutStart, FVector& OutEnd) const
{
	OutDirection = GetCastDirection2D(CasterPawn, InTargetLocation);
	const FVector Origin = CasterPawn ? CasterPawn->GetActorLocation() : GetActorLocation();
	OutStart = Origin - OutDirection * SweepStartBehind;
	OutEnd = Origin + OutDirection * FMath::Max(Range, 1.0f);
}

void AAPSkill_ThousandPlanes::DrawAimPreview(UWorld* World, const APawn* CasterPawn, const FVector& InTargetLocation, const FAPSkillDataRow& InSkillData) const
{
	if (!World || !CasterPawn)
	{
		return;
	}

	FVector Direction, Start, End;
	ComputeSweepPath(CasterPawn, InTargetLocation, InSkillData.Range, Direction, Start, End);
	const float FeetZ = CasterPawn->GetActorLocation().Z - CasterPawn->GetSimpleCollisionHalfHeight();

	// Whole area the box passes through (box center travels Start -> End, plus half its depth on each side).
	FVector Center = (Start + End) * 0.5f;
	Center.Z = FeetZ;
	const float HalfLength = FVector::Dist2D(Start, End) * 0.5f + SweepDepth * 0.5f;
	DrawDebugBox(World, Center, FVector(HalfLength, InSkillData.AreaRadius, 10.0f), Direction.ToOrientationQuat(),
		FColor(255, 200, 60), false, -1.0f, 0, 3.0f);
	DrawDebugDirectionalArrow(World, FVector(Start.X, Start.Y, FeetZ + 10.0f), FVector(End.X, End.Y, FeetZ + 10.0f),
		120.0f, FColor(255, 200, 60), false, -1.0f, 0, 3.0f);
}

TArray<AEnemyBase*> AAPSkill_ThousandPlanes::FindEnemiesInSweepBox() const
{
	TArray<AEnemyBase*> Enemies;
	UWorld* World = GetWorld();
	if (!World)
	{
		return Enemies;
	}

	const FVector HalfExtent(SweepDepth * 0.5f, FMath::Max(SkillData.AreaRadius, 1.0f), SweepHalfHeight);
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(APThousandPlanesSweep), false, GetCasterPawn());
	World->OverlapMultiByObjectType(Overlaps, SweepRoot->GetComponentLocation(), SweepRoot->GetComponentQuat(),
		FCollisionObjectQueryParams(ECC_GameTraceChannel2), FCollisionShape::MakeBox(HalfExtent), Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AEnemyBase* Enemy = Cast<AEnemyBase>(Overlap.GetActor());
		if (Enemy && !Enemy->IsDead())
		{
			Enemies.AddUnique(Enemy);
		}
	}
	return Enemies;
}

// ------------------------------------------------------------------ flow

void AAPSkill_ThousandPlanes::OnSkillStarted()
{
	const APawn* CasterPawn = GetCasterPawn();
	if (!CasterPawn)
	{
		Destroy();
		return;
	}

	SetActorLocation(CasterPawn->GetActorLocation());

	// Direction is fixed at cast time (where the player aimed), the sweep origin when the sweep starts.
	SweepDirection = GetCastDirection2D(CasterPawn, TargetLocation);

	if (FinalPlaneMesh)
	{
		FinalPlaneMeshComponent = NewObject<UStaticMeshComponent>(this);
		FinalPlaneMeshComponent->SetStaticMesh(FinalPlaneMesh);
		FinalPlaneMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FinalPlaneMeshComponent->SetGenerateOverlapEvents(false);
		FinalPlaneMeshComponent->SetupAttachment(FinalPlaneRoot);
		FinalPlaneMeshComponent->RegisterComponent();
		FinalPlaneMeshComponent->SetRelativeScale3D(FinalPlaneMeshScale);
		FinalPlaneMeshComponent->SetVisibility(false);
	}

	if (IntroDuration > 0.0f)
	{
		StartIntro();
	}
	else
	{
		StartSweep();
	}
}

void AAPSkill_ThousandPlanes::StartIntro()
{
	Phase = EAPThousandPlanesPhase::Intro;
	PhaseElapsed = 0.0f;

	APawn* CasterPawn = GetCasterPawn();
	if (!CasterPawn)
	{
		StartSweep();
		return;
	}

	// Face the aimed direction so the close-up and the sweep line up.
	CasterPawn->SetActorRotation(SweepDirection.Rotation());

	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(CasterPawn))
	{
		PlayerCharacter->BeginSkillCastLock(bInvulnerableDuringIntro);
		bCasterLocked = true;
	}

	// Close-up from the caster's right-front, looking at the face.
	const FVector PawnLocation = CasterPawn->GetActorLocation();
	const FVector Forward = SweepDirection;
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
	const FVector CameraLocation = PawnLocation + Forward * CloseUpOffset.X + Right * CloseUpOffset.Y + FVector::UpVector * CloseUpOffset.Z;
	const FVector LookAt = PawnLocation + FVector(0.0f, 0.0f, CloseUpLookAtHeight);
	CloseUpCamera->SetWorldLocationAndRotation(CameraLocation, (LookAt - CameraLocation).Rotation());

	// Only the caster's own screen changes; other players keep their normal view (no global pause).
	if (APlayerController* PC = GetCasterLocalController())
	{
		PC->SetViewTargetWithBlend(this, BlendInTime, VTBlend_EaseInOut, 2.0f);
		bCameraSwitched = true;
	}

	OnIntroStarted(CasterPawn);
}

void AAPSkill_ThousandPlanes::EndIntro()
{
	RestoreCasterState();
	StartSweep();
}

void AAPSkill_ThousandPlanes::RestoreCasterState()
{
	APawn* CasterPawn = GetCasterPawn();

	if (bCameraSwitched)
	{
		bCameraSwitched = false;
		if (APlayerController* PC = GetCasterLocalController())
		{
			if (PC->GetViewTarget() == this && CasterPawn)
			{
				PC->SetViewTargetWithBlend(CasterPawn, BlendOutTime, VTBlend_EaseInOut, 2.0f);
			}
		}
	}

	if (bCasterLocked)
	{
		bCasterLocked = false;
		if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(CasterPawn))
		{
			PlayerCharacter->EndSkillCastLock();
		}
	}
}

void AAPSkill_ThousandPlanes::StartSweep()
{
	Phase = EAPThousandPlanesPhase::Sweep;
	PhaseElapsed = 0.0f;

	const APawn* CasterPawn = GetCasterPawn();
	const FVector Origin = CasterPawn ? CasterPawn->GetActorLocation() : GetActorLocation();
	SweepStart = Origin - SweepDirection * SweepStartBehind;
	SweepEnd = Origin + SweepDirection * FMath::Max(SkillData.Range, 1.0f);

	const float Interval = FMath::Max(0.05f, SkillData.HitInterval);
	SweepTicksTotal = FMath::Max(1, SkillData.HitCount - FinalStrikeHitWeight);
	SweepTicksDone = 0;
	SweepDuration = Interval * SweepTicksTotal;

	SweepRoot->SetWorldLocationAndRotation(SweepStart, SweepDirection.Rotation());

	// Ticks land in the middle of each interval: 0.5, 1.5, ... x Interval.
	GetWorldTimerManager().SetTimer(SweepTimerHandle, this, &AAPSkill_ThousandPlanes::SweepTick, Interval, true, Interval * 0.5f);

	OnSweepStarted(SweepDirection, SweepDuration);
}

void AAPSkill_ThousandPlanes::SweepTick()
{
	if (Phase != EAPThousandPlanesPhase::Sweep)
	{
		return;
	}

	const TArray<AEnemyBase*> Enemies = FindEnemiesInSweepBox();
	int32 NumHit = 0;
	for (AEnemyBase* Enemy : Enemies)
	{
		if (SkillData.MaxTargets > 0 && NumHit >= SkillData.MaxTargets)
		{
			break;
		}
		HitEnemy(Enemy);
		SweptEnemies.AddUnique(Enemy);
		++NumHit;
	}
	OnSweepTick(SweepTicksDone, NumHit);

	if (bDrawDebug)
	{
		const FVector HalfExtent(SweepDepth * 0.5f, FMath::Max(SkillData.AreaRadius, 1.0f), SweepHalfHeight);
		DrawDebugBox(GetWorld(), SweepRoot->GetComponentLocation(), HalfExtent, SweepRoot->GetComponentQuat(),
			NumHit > 0 ? FColor::Red : FColor::White, false, 0.2f, 0, 3.0f);
	}

	++SweepTicksDone;
	if (SweepTicksDone >= SweepTicksTotal)
	{
		GetWorldTimerManager().ClearTimer(SweepTimerHandle);
		StartFinalFlight();
	}
}

FVector AAPSkill_ThousandPlanes::PickFinalTargetLocation()
{
	// The swept enemy with the most living enemies around it (= the explosion hits the biggest group).
	AEnemyBase* Best = nullptr;
	int32 BestCount = 0;
	for (const TWeakObjectPtr<AEnemyBase>& Weak : SweptEnemies)
	{
		AEnemyBase* Enemy = Weak.Get();
		if (!Enemy || Enemy->IsDead())
		{
			continue;
		}
		const int32 Count = FindEnemiesInRadius(Enemy->GetActorLocation(), FinalStrikeRadius).Num();
		if (Count > BestCount)
		{
			Best = Enemy;
			BestCount = Count;
		}
	}

	FinalTargetEnemy = Best;
	FVector Location = Best ? Best->GetActorLocation() : TargetLocation;
	SnapToGround(Location);
	return Location;
}

void AAPSkill_ThousandPlanes::StartFinalFlight()
{
	Phase = EAPThousandPlanesPhase::FinalFlight;
	PhaseElapsed = 0.0f;

	FinalTo = PickFinalTargetLocation();
	FinalFrom = FinalTo - SweepDirection * FinalApproachDistance + FVector(0.0f, 0.0f, FinalApproachHeight);
	FinalPlaneRoot->SetWorldLocationAndRotation(FinalFrom, (FinalTo - FinalFrom).Rotation());
	if (FinalPlaneMeshComponent)
	{
		FinalPlaneMeshComponent->SetVisibility(true);
	}
	OnFinalPlaneLaunched(FinalFrom, FinalTo);
}

void AAPSkill_ThousandPlanes::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (SkillId.IsNone())
	{
		return;
	}

	PhaseElapsed += DeltaSeconds;

	switch (Phase)
	{
	case EAPThousandPlanesPhase::Intro:
		if (PhaseElapsed >= IntroDuration)
		{
			EndIntro();
		}
		break;

	case EAPThousandPlanesPhase::Sweep:
	{
		const float Alpha = SweepDuration > 0.0f ? FMath::Clamp(PhaseElapsed / SweepDuration, 0.0f, 1.0f) : 1.0f;
		SweepRoot->SetWorldLocation(FMath::Lerp(SweepStart, SweepEnd, Alpha));
		break;
	}

	case EAPThousandPlanesPhase::FinalFlight:
	{
		// Follow the target if it walks away during the dive.
		if (const AEnemyBase* Target = FinalTargetEnemy.Get(); Target && !Target->IsDead())
		{
			FVector Ground = Target->GetActorLocation();
			Ground.Z -= Target->GetSimpleCollisionHalfHeight();
			FinalTo = Ground;
		}

		const float Alpha = FMath::Clamp(PhaseElapsed / FinalFlightTime, 0.0f, 1.0f);
		const FVector Previous = FinalPlaneRoot->GetComponentLocation();
		const FVector Location = FMath::Lerp(FinalFrom, FinalTo, Alpha * Alpha); // accelerating dive
		const FVector Move = Location - Previous;
		FinalPlaneRoot->SetWorldLocationAndRotation(Location, Move.IsNearlyZero() ? FinalPlaneRoot->GetComponentRotation() : Move.Rotation());

		if (bDrawDebug)
		{
			DrawDebugSphere(GetWorld(), Location, 60.0f, 8, FColor::Orange, false, 0.0f, 0, 2.0f);
		}
		if (Alpha >= 1.0f)
		{
			Explode();
		}
		break;
	}

	default:
		break;
	}
}

void AAPSkill_ThousandPlanes::Explode()
{
	Phase = EAPThousandPlanesPhase::Done;
	SetActorTickEnabled(false);

	int32 NumHit = 0;
	for (AEnemyBase* Enemy : FindEnemiesInRadius(FinalTo, FinalStrikeRadius, SkillData.MaxTargets))
	{
		HitEnemy(Enemy, static_cast<float>(FinalStrikeHitWeight));
		++NumHit;
	}

	if (FinalPlaneMeshComponent)
	{
		FinalPlaneMeshComponent->SetVisibility(false);
	}
	OnFinalExplosion(FinalTo, NumHit);

	if (bDrawDebug)
	{
		DrawDebugCircle(GetWorld(), FinalTo + FVector(0.0f, 0.0f, 8.0f), FinalStrikeRadius, 48,
			NumHit > 0 ? FColor::Red : FColor::White, false, 0.8f, 0, 6.0f,
			FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
	}

	SetLifeSpan(LingerAfterExplosion);
}

void AAPSkill_ThousandPlanes::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Destroyed mid-intro (level change, caster died...): never leave the caster locked or the camera stuck.
	RestoreCasterState();
	GetWorldTimerManager().ClearTimer(SweepTimerHandle);
	Super::EndPlay(EndPlayReason);
}
