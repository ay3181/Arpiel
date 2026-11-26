#include "Arpiel/Gameplay/Skill/APSkill_Frog.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

AAPSkill_Frog::AAPSkill_Frog()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void AAPSkill_Frog::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AAPSkill_Frog, ReplicatedTotalJumps, COND_InitialOnly);
}

void AAPSkill_Frog::OnSkillStarted()
{
	const APawn* CasterPawn = GetCasterPawn();
	if (!CasterPawn)
	{
		Destroy();
		return;
	}

	// Start at the caster's feet.
	FVector Start = CasterPawn->GetActorLocation();
	Start.Z -= CasterPawn->GetSimpleCollisionHalfHeight();
	SnapToGround(Start);
	SetActorLocation(Start);

	SnapToGround(TargetLocation);

	if (FrogMesh)
	{
		FrogMeshComponent = NewObject<UStaticMeshComponent>(this);
		FrogMeshComponent->SetStaticMesh(FrogMesh);
		FrogMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FrogMeshComponent->SetGenerateOverlapEvents(false);
		FrogMeshComponent->SetupAttachment(GetRootComponent());
		FrogMeshComponent->RegisterComponent();
		FrogMeshComponent->SetRelativeScale3D(FrogMeshScale);
	}

	// Jumps = enemies in the area right now (capped). 0 enemies -> 1 jump, no extra mana.
	const int32 EnemiesInArea = FindEnemiesInRadius(TargetLocation, SkillData.AreaRadius).Num();
	const int32 WantedJumps = FMath::Clamp(EnemiesInArea, 1, FMath::Max(1, MaxJumps));
	// Only the server spends mana; clients use the result it replicated with the cast.
	if (HasAuthority())
	{
		TotalJumps = PayForJumps(WantedJumps);
		ReplicatedTotalJumps = TotalJumps;
	}
	else
	{
		TotalJumps = FMath::Max(1, ReplicatedTotalJumps);
	}

	if (bDrawDebug)
	{
		DrawDebugCircle(GetWorld(), TargetLocation + FVector(0.0f, 0.0f, 5.0f), SkillData.AreaRadius, 48, FColor::Green, false,
			TotalJumps * (JumpDuration + FMath::Max(0.0f, LandingPause >= 0.0f ? LandingPause : SkillData.HitInterval)) + 0.5f, 0, 2.0f,
			FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
	}

	JumpIndex = 0;
	StartJump(TargetLocation);
}

int32 AAPSkill_Frog::PayForJumps(int32 WantedJumps)
{
	if (WantedJumps <= 1 || !Caster.IsValid())
	{
		return 1;
	}

	// Base cost was already paid by TryCommitSkill. Each extra jump is paid one by one, so a player
	// short on mana still gets as many jumps as they can afford (design [미정] -> decided: partial jumps).
	const float ExtraCost = FMath::RoundToFloat(Caster->GetSkillManaCost(SkillId) * ExtraJumpManaRatio);
	int32 Paid = 1;
	for (; Paid < WantedJumps; ++Paid)
	{
		if (ExtraCost > 0.0f && !Caster->SpendMana(ExtraCost))
		{
			break;
		}
	}
	return Paid;
}

FVector AAPSkill_Frog::PickNextLanding()
{
	const float SearchRadius = ChainSearchRadius > 0.0f ? ChainSearchRadius : SkillData.AreaRadius * 2.0f;
	const FVector Current = GetActorLocation();

	// Living enemies near the mouse point, nearest to the frog first. Prefer ones not landed on yet.
	TArray<AEnemyBase*> Candidates = FindEnemiesInRadius(TargetLocation, SearchRadius);
	Candidates.Sort([&Current](const AEnemyBase& A, const AEnemyBase& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Current) < FVector::DistSquared2D(B.GetActorLocation(), Current);
	});

	AEnemyBase* Chosen = nullptr;
	for (AEnemyBase* Enemy : Candidates)
	{
		if (!LandedOn.Contains(Enemy))
		{
			Chosen = Enemy;
			break;
		}
	}
	if (!Chosen && Candidates.Num() > 0)
	{
		Chosen = Candidates[0];
	}
	if (!Chosen)
	{
		return TargetLocation;
	}

	LandedOn.Add(Chosen);
	FVector Landing = Chosen->GetActorLocation();
	Landing.Z -= Chosen->GetSimpleCollisionHalfHeight();
	SnapToGround(Landing);
	return Landing;
}

void AAPSkill_Frog::StartJump(const FVector& To)
{
	JumpFrom = GetActorLocation();
	JumpTo = To;
	bInAir = true;
	StateElapsed = 0.0f;

	const FVector Facing = (JumpTo - JumpFrom).GetSafeNormal2D();
	if (!Facing.IsNearlyZero())
	{
		SetActorRotation(Facing.Rotation());
	}
	OnFrogJump(JumpIndex, TotalJumps, JumpFrom, JumpTo);
}

void AAPSkill_Frog::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (SkillId.IsNone() || bFinished)
	{
		return;
	}

	StateElapsed += DeltaSeconds;

	if (bInAir)
	{
		// Parabolic hop: straight line in XY/Z + sin arc on top.
		const float Alpha = FMath::Clamp(StateElapsed / JumpDuration, 0.0f, 1.0f);
		FVector Location = FMath::Lerp(JumpFrom, JumpTo, Alpha);
		Location.Z += FMath::Sin(Alpha * PI) * JumpHeight;
		SetActorLocation(Location);

		if (Alpha >= 1.0f)
		{
			Land();
		}
		return;
	}

	// On the ground, waiting for the next hop.
	const float Pause = LandingPause >= 0.0f ? LandingPause : SkillData.HitInterval;
	if (StateElapsed >= Pause)
	{
		StartJump(PickNextLanding());
	}
}

void AAPSkill_Frog::Land()
{
	bInAir = false;
	StateElapsed = 0.0f;

	const FVector Location = GetActorLocation();
	const int32 NumHit = HitEnemiesInRadius(Location, SkillData.AreaRadius, SkillData.MaxTargets);
	OnFrogLanded(JumpIndex, Location, NumHit);

	if (bDrawDebug)
	{
		DrawDebugCircle(GetWorld(), Location + FVector(0.0f, 0.0f, 8.0f), SkillData.AreaRadius, 32,
			NumHit > 0 ? FColor::Red : FColor::White, false, 0.4f, 0, 4.0f,
			FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
	}

	++JumpIndex;
	if (JumpIndex >= TotalJumps)
	{
		Finish();
	}
}

void AAPSkill_Frog::Finish()
{
	bFinished = true;
	SetActorTickEnabled(false);
	OnFrogVanished();
	if (FrogMeshComponent)
	{
		FrogMeshComponent->SetVisibility(false);
	}
	SetLifeSpan(LingerAfterLastLanding);
}
