#include "Arpiel/Gameplay/Skill/APSkill_FlowerField.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

void AAPSkill_FlowerField::ComputeArea(const APawn* CasterPawn, const FVector& InTargetLocation, FVector& OutForward, FVector& OutRight, FVector& OutStart) const
{
	const FVector Origin = CasterPawn->GetActorLocation();
	OutForward = (InTargetLocation - Origin).GetSafeNormal2D();
	if (OutForward.IsNearlyZero())
	{
		OutForward = CasterPawn->GetActorForwardVector().GetSafeNormal2D();
	}
	OutRight = FVector::CrossProduct(FVector::UpVector, OutForward);
	OutStart = Origin + OutForward * ForwardOffset;
}

void AAPSkill_FlowerField::DrawAimPreview(UWorld* World, const APawn* CasterPawn, const FVector& InTargetLocation, const FAPSkillDataRow& InSkillData) const
{
	if (!World || !CasterPawn)
	{
		return;
	}

	FVector Forward, Right, Start;
	ComputeArea(CasterPawn, InTargetLocation, Forward, Right, Start);
	const float FeetZ = CasterPawn->GetActorLocation().Z - CasterPawn->GetSimpleCollisionHalfHeight();
	FVector BoxCenter = Start + Forward * (AreaLength * 0.5f);
	BoxCenter.Z = FeetZ;
	DrawDebugBox(World, BoxCenter, FVector(AreaLength * 0.5f, AreaWidth * 0.5f, 10.0f),
		Forward.ToOrientationQuat(), FColor::Magenta, false, -1.0f, 0, 3.0f);
}

void AAPSkill_FlowerField::OnSkillStarted()
{
	const APawn* Pawn = GetCasterPawn();
	if (!Pawn)
	{
		Destroy();
		return;
	}

	// 1) Rectangle: caster -> mouse point.
	FVector Forward, Right, Start;
	ComputeArea(Pawn, TargetLocation, Forward, Right, Start);

	// 2) Random points inside the rectangle, rerolling points that are too close. Attempts are capped.
	// Spacing tied to the explosion radius so neighbouring explosions barely overlap
	// (one enemy is normally caught by one flower, not two).
	const float Spacing = FMath::Max(MinSpacing, SkillData.AreaRadius * SpacingRadiusRatio);
	const int32 MaxAttempts = FlowerCount * 30;
	for (int32 Attempt = 0; Attempt < MaxAttempts && FlowerLocations.Num() < FlowerCount; ++Attempt)
	{
		FVector Point = Start
			+ Forward * RandomStream.FRandRange(0.0f, AreaLength)
			+ Right * RandomStream.FRandRange(-AreaWidth * 0.5f, AreaWidth * 0.5f);

		const bool bTooClose = FlowerLocations.ContainsByPredicate([&Point, Spacing](const FVector& Existing)
		{
			return FVector::Dist2D(Existing, Point) < Spacing;
		});

		if (!bTooClose && SnapToGround(Point))
		{
			FlowerLocations.Add(Point);
		}
	}

	// 3) Buds.
	for (int32 Index = 0; Index < FlowerLocations.Num(); ++Index)
	{
		if (BudMesh)
		{
			UStaticMeshComponent* Bud = NewObject<UStaticMeshComponent>(this);
			Bud->SetStaticMesh(BudMesh);
			Bud->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Bud->SetGenerateOverlapEvents(false);
			Bud->SetupAttachment(GetRootComponent());
			Bud->RegisterComponent();
			Bud->SetWorldLocationAndRotation(FlowerLocations[Index], FRotator(0.0f, RandomStream.FRandRange(0.0f, 360.0f), 0.0f));
			Bud->SetWorldScale3D(BudMeshScale);
			BudComponents.Add(Bud);
		}
		OnBudSpawned(Index, FlowerLocations[Index]);
	}

	if (bDrawDebug)
	{
		const FVector BoxCenter = Start + Forward * (AreaLength * 0.5f) + FVector(0.0f, 0.0f, -Pawn->GetSimpleCollisionHalfHeight());
		DrawDebugBox(GetWorld(), BoxCenter, FVector(AreaLength * 0.5f, AreaWidth * 0.5f, 20.0f),
			Forward.ToOrientationQuat(), FColor::Magenta, false, BloomDelay + 0.5f, 0, 3.0f);
		for (const FVector& Location : FlowerLocations)
		{
			DrawDebugSphere(GetWorld(), Location, 20.0f, 8, FColor::Yellow, false, BloomDelay, 0, 2.0f);
		}
	}

	// 4) Bloom later.
	if (BloomDelay <= 0.0f)
	{
		Bloom();
		return;
	}
	FTimerHandle BloomHandle;
	GetWorldTimerManager().SetTimer(BloomHandle, this, &AAPSkill_FlowerField::Bloom, BloomDelay, false);
}

void AAPSkill_FlowerField::Bloom()
{
	// Damage rule: one flower hit = DamageMultiplierPercent / HitCount, and one enemy takes at most HitCount
	// flower hits. So HitCount = "flowers needed for full damage". (e.g. 600% / 2 = 300% per flower, max 600%.)
	// Previously HitCount = flower count (6), so one flower was only 100% = a basic attack, and nobody stood in all 6.
	const int32 MaxHitsPerEnemy = FMath::Max(1, SkillData.HitCount);
	TMap<AEnemyBase*, int32> HitsTaken;

	for (int32 Index = 0; Index < FlowerLocations.Num(); ++Index)
	{
		const FVector& Location = FlowerLocations[Index];
		int32 NumHit = 0;
		for (AEnemyBase* Enemy : FindEnemiesInRadius(Location, SkillData.AreaRadius, SkillData.MaxTargets))
		{
			int32& Taken = HitsTaken.FindOrAdd(Enemy);
			if (Taken >= MaxHitsPerEnemy)
			{
				continue;
			}
			++Taken;
			HitEnemy(Enemy);
			++NumHit;
		}

		if (BudComponents.IsValidIndex(Index) && BudComponents[Index])
		{
			BudComponents[Index]->SetVisibility(false);
		}
		OnBloom(Index, Location, NumHit);

		if (bDrawDebug)
		{
			DrawDebugCircle(GetWorld(), Location + FVector(0.0f, 0.0f, 5.0f), SkillData.AreaRadius, 32,
				NumHit > 0 ? FColor::Red : FColor::White, false, 0.6f, 0, 4.0f,
				FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
		}
	}

	SetLifeSpan(LingerAfterBloom);
}
