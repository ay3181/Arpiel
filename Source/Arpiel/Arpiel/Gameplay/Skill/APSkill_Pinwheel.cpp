#include "Arpiel/Gameplay/Skill/APSkill_Pinwheel.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "TimerManager.h"

AAPSkill_Pinwheel::AAPSkill_Pinwheel()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

float AAPSkill_Pinwheel::GetSpinDuration() const
{
	return FirstHitDelay + FMath::Max(0.0f, SkillData.HitInterval) * FMath::Max(0, SkillData.HitCount - 1);
}

void AAPSkill_Pinwheel::OnSkillStarted()
{
	// Planted at the mouse point (design [미정] -> decided: mouse point, same as every other ground skill).
	FVector Center = TargetLocation;
	SnapToGround(Center);
	SetActorLocation(Center);

	if (PinwheelMesh)
	{
		PinwheelMeshComponent = NewObject<UStaticMeshComponent>(this);
		PinwheelMeshComponent->SetStaticMesh(PinwheelMesh);
		PinwheelMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PinwheelMeshComponent->SetGenerateOverlapEvents(false);
		PinwheelMeshComponent->SetupAttachment(GetRootComponent());
		PinwheelMeshComponent->RegisterComponent();
		PinwheelMeshComponent->SetRelativeScale3D(PinwheelMeshScale);
	}

	bSpinning = true;
	TicksDone = 0;

	const float Interval = FMath::Max(0.05f, SkillData.HitInterval);
	if (FirstHitDelay <= 0.0f)
	{
		DamageTick();
		if (bSpinning)
		{
			GetWorldTimerManager().SetTimer(DamageTimerHandle, this, &AAPSkill_Pinwheel::DamageTick, Interval, true);
		}
	}
	else
	{
		GetWorldTimerManager().SetTimer(DamageTimerHandle, this, &AAPSkill_Pinwheel::DamageTick, Interval, true, FirstHitDelay);
	}

	if (bDrawDebug)
	{
		DrawDebugCircle(GetWorld(), Center + FVector(0.0f, 0.0f, 5.0f), SkillData.AreaRadius, 48, FColor::Emerald, false,
			GetSpinDuration() + 0.2f, 0, 2.0f, FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
	}
}

void AAPSkill_Pinwheel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (SkillId.IsNone() || !bSpinning)
	{
		return;
	}

	PullEnemies(DeltaSeconds);

	if (PinwheelMeshComponent)
	{
		PinwheelMeshComponent->AddLocalRotation(FRotator(0.0f, SpinDegreesPerSecond * DeltaSeconds, 0.0f));
	}
}

void AAPSkill_Pinwheel::PullEnemies(float DeltaSeconds)
{
	// Enemy positions are server authoritative (replicated to clients).
	if (PullSpeed <= 0.0f || !HasAuthority())
	{
		return;
	}

	const FVector Center = GetActorLocation();
	for (AEnemyBase* Enemy : FindEnemiesInRadius(Center, SkillData.AreaRadius))
	{
		if (IsGiantEnemy(Enemy))
		{
			continue; // giant bosses: damage only
		}

		const FVector ToCenter = (Center - Enemy->GetActorLocation()) * FVector(1.0f, 1.0f, 0.0f);
		const float Distance = ToCenter.Size();
		if (Distance <= PullStopDistance)
		{
			continue;
		}

		// Never overshoot the stop distance in one frame.
		const float Step = FMath::Min(PullSpeed * DeltaSeconds, Distance - PullStopDistance);
		// Sweep so walls/other blocking geometry stop the pull instead of pushing enemies through.
		Enemy->AddActorWorldOffset(ToCenter / Distance * Step, true);
	}
}

void AAPSkill_Pinwheel::DamageTick()
{
	if (!bSpinning)
	{
		return;
	}

	const FVector Center = GetActorLocation();
	const int32 NumHit = HitEnemiesInRadius(Center, SkillData.AreaRadius, SkillData.MaxTargets);
	OnPinwheelTick(TicksDone, NumHit);

	if (bDrawDebug)
	{
		DrawDebugCircle(GetWorld(), Center + FVector(0.0f, 0.0f, 8.0f), SkillData.AreaRadius, 48,
			NumHit > 0 ? FColor::Red : FColor::White, false, 0.15f, 0, 4.0f,
			FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
	}

	++TicksDone;
	if (TicksDone >= FMath::Max(1, SkillData.HitCount))
	{
		EndSpin();
	}
}

void AAPSkill_Pinwheel::EndSpin()
{
	bSpinning = false;
	GetWorldTimerManager().ClearTimer(DamageTimerHandle);
	SetActorTickEnabled(false);
	OnPinwheelEnded();
	if (PinwheelMeshComponent)
	{
		PinwheelMeshComponent->SetVisibility(false);
	}
	SetLifeSpan(LingerAfterEnd);
}
