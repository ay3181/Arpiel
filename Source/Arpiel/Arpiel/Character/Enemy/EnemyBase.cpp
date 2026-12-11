#include "Arpiel/Character/Enemy/EnemyBase.h"

#include "AIController.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/Gameplay/APSkillDamageType.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Arpiel/UI/GameScreen/Enemy/APEnemyNameplateComponent.h"
#include "Arpiel/UI/GameScreen/Damage/APDamageNumberComponent.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/MMO/Dungeon/APInstanceSubsystem.h"
#include "Arpiel/MMO/Economy/APLootDrop.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Party/APPartySubsystem.h"
#include "Engine/GameInstance.h"
#include "Net/UnrealNetwork.h"

AEnemyBase::AEnemyBase()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 88.0f);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));

	HitCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("HitCapsule"));
	HitCapsule->SetupAttachment(GetCapsuleComponent());
	HitCapsule->InitCapsuleSize(60.0f, 95.0f);
	HitCapsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HitCapsule->SetCollisionObjectType(ECC_GameTraceChannel2);
	HitCapsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitCapsule->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	HitCapsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); // Cursor-over area (ActorBegin/EndCursorOver) uses the whole hitbox, not just the mesh
	HitCapsule->SetGenerateOverlapEvents(true);
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;

	EnemyNameplateComponent = CreateDefaultSubobject<UAPEnemyNameplateComponent>(TEXT("EnemyNameplate"));
	EnemyNameplateComponent->SetupAttachment(GetRootComponent());
	EnemyNameplateComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));

	DamageNumberComponent = CreateDefaultSubobject<UAPDamageNumberComponent>(TEXT("DamageNumber"));
	DamageNumberComponent->SetupAttachment(GetRootComponent());

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(20.0f);
	// Attack/hit notifies must fire on a dedicated server, which never renders the mesh.
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void AEnemyBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyBase, EnemyLevel);
	DOREPLIFETIME(AEnemyBase, MaxHealth);
	DOREPLIFETIME(AEnemyBase, CurrentHealth);
	DOREPLIFETIME(AEnemyBase, bIsAttacking);
	DOREPLIFETIME(AEnemyBase, bIsHitReacting);
	DOREPLIFETIME(AEnemyBase, bIsUsingSkill);
	DOREPLIFETIME(AEnemyBase, bIsDead);
	DOREPLIFETIME(AEnemyBase, CurrentTarget);
	DOREPLIFETIME(AEnemyBase, bIsReturningHome);
}

void AEnemyBase::OnRep_Health()
{
	OnHealthChanged(CurrentHealth, MaxHealth);
	EnemyHealthChangedDelegate.Broadcast(CurrentHealth, MaxHealth);
}

void AEnemyBase::OnRep_IsDead()
{
	if (bIsDead) ApplyDeathPresentation(nullptr);
}

void AEnemyBase::MulticastBasicAttack_Implementation(APawn* Target)
{
	OnBasicAttack(Target);
}

void AEnemyBase::MulticastSkillUsed_Implementation(APawn* Target)
{
	OnSkillUsed(Target);
}

void AEnemyBase::MulticastHitReaction_Implementation()
{
	PlayHitReactionMontage();
}

void AEnemyBase::PlayHitReactionMontage()
{
	// A state boolean that is already true cannot re-enter an Animation Blueprint
	// state. Restart the montage explicitly so every hit begins at frame zero.
	if (HitReactionMontage)
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.0f, HitReactionMontage);
			AnimInstance->Montage_Play(HitReactionMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, false);
		}
	}
}

void AEnemyBase::AddThreat(APawn* Attacker, float Amount)
{
	if (!Attacker || Amount <= 0.0f) return;
	ThreatTable.FindOrAdd(TWeakObjectPtr<APawn>(Attacker)) += Amount;
}

APawn* AEnemyBase::FindNearestPlayerPawn(float MaxDistance) const
{
	APawn* Best = nullptr;
	float BestDistance = FMath::Square(MaxDistance);
	for (const AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(this))
	{
		APawn* Pawn = Player->GetPawn();
		if (!Pawn || Player->IsDead()) continue;
		const float Distance = FVector::DistSquared2D(GetActorLocation(), Pawn->GetActorLocation());
		if (Distance <= BestDistance) { Best = Pawn; BestDistance = Distance; }
	}
	return Best;
}

APawn* AEnemyBase::SelectTarget()
{
	// Drop dead/invalid/leashed attackers, then pick the highest threat.
	const float Leash = LeashRange > 0.0f ? LeashRange : DetectionRange * 3.0f;
	APawn* Best = nullptr;
	float BestThreat = -1.0f;
	for (auto It = ThreatTable.CreateIterator(); It; ++It)
	{
		APawn* Pawn = It->Key.Get();
		const AAPPlayerState* TargetPlayerState = Pawn ? Pawn->GetPlayerState<AAPPlayerState>() : nullptr;
		const bool bLeashed = bReturnToHome && Pawn && FVector::DistSquared2D(HomeLocation, Pawn->GetActorLocation()) > FMath::Square(Leash);
		if (!Pawn || !TargetPlayerState || TargetPlayerState->IsDead() || bLeashed)
		{
			It.RemoveCurrent();
			continue;
		}
		if (It->Value > BestThreat) { Best = Pawn; BestThreat = It->Value; }
	}
	return Best;
}

TArray<AAPPlayerState*> AEnemyBase::GatherLootReceivers(AAPPlayerState* Killer) const
{
	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	const FVector Location = GetActorLocation();
	const double MaxDistanceSquared = FMath::Square(static_cast<double>(Settings->LootEligibleRadius));
	TArray<AAPPlayerState*> Receivers;
	auto AddIfEligible = [&Receivers, &Location, MaxDistanceSquared](AAPPlayerState* Player)
	{
		const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		if (!Pawn || Player->IsDead() || Receivers.Contains(Player)) return;
		if (FVector::DistSquared(Pawn->GetActorLocation(), Location) > MaxDistanceSquared) return;
		Receivers.Add(Player);
	};
	if (Killer)
	{
		AddIfEligible(Killer);
		for (AAPPlayerState* Member : UAPMMOLibrary::GetPartyMembersInRange(Killer, Location, Settings->PartyShareRadius)) AddIfEligible(Member);
	}
	for (const TPair<TWeakObjectPtr<APawn>, float>& Threat : ThreatTable)
	{
		if (const APawn* Pawn = Threat.Key.Get(); Pawn && Threat.Value > 0.0f) AddIfEligible(Pawn->GetPlayerState<AAPPlayerState>());
	}
	return Receivers;
}

void AEnemyBase::SpawnPersonalLoot(const TArray<AAPPlayerState*>& Receivers)
{
	if (!GetWorld() || Receivers.IsEmpty() || (LootTable.IsEmpty() && !(bDropGoldAsLoot && GoldReward > 0))) return;

	const int32 GoldEach = bDropGoldAsLoot && GoldReward > 0 ? FMath::Max(1, GoldReward / Receivers.Num()) : 0;

	for (AAPPlayerState* Receiver : Receivers)
	{
		// Separate rolls per player.
		TArray<FAPItemSlot> Rolled;
		for (const FAPLootEntry& Entry : LootTable)
		{
			if (FMath::FRand() >= Entry.DropChance) continue;
			UAPItemDataAsset* Item = Receiver->ResolveItemDataTableRow(Entry.ItemRow);
			if (!Item) continue;
			const int32 Count = FMath::RandRange(FMath::Max(1, Entry.MinCount), FMath::Max(Entry.MinCount, Entry.MaxCount));
			if (Item->IsEquipment())
			{
				for (int32 Index = 0; Index < Count; ++Index) { FAPItemSlot& Slot = Rolled.AddDefaulted_GetRef(); Slot.Item = Item; Slot.Quantity = 1; }
			}
			else
			{
				FAPItemSlot& Slot = Rolled.AddDefaulted_GetRef();
				Slot.Item = Item;
				Slot.Quantity = Count;
			}
		}
		if (MaxDropsPerPlayer > 0 && Rolled.Num() > MaxDropsPerPlayer)
		{
			for (int32 Index = Rolled.Num() - 1; Index > 0; --Index) Rolled.Swap(Index, FMath::RandRange(0, Index));
			Rolled.SetNum(MaxDropsPerPlayer);
		}
		// Same level as the enemy (a dungeon copy's drops vanish with it).
		for (const FAPItemSlot& Slot : Rolled) AAPLootDrop::SpawnPersonalDrop(GetWorld(), LootDropClass, Receiver, Slot, 0, GetActorLocation(), GetLevel(), this);
		if (GoldEach > 0) AAPLootDrop::SpawnPersonalDrop(GetWorld(), LootDropClass, Receiver, FAPItemSlot(), GoldEach, GetActorLocation(), GetLevel(), this);
	}
}

void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		// Stats come from the server; just show what replicated.
		OnHealthChanged(CurrentHealth, MaxHealth);
		EnemyHealthChangedDelegate.Broadcast(CurrentHealth, MaxHealth);
		return;
	}

	ApplyRankStats();
	CurrentHealth = MaxHealth;
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;
	HomeLocation = GetActorLocation();
	OnHealthChanged(CurrentHealth, MaxHealth);
	EnemyHealthChangedDelegate.Broadcast(CurrentHealth, MaxHealth);
}

void AEnemyBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// AI, timers and damage run on the server only.
	if (bIsDead || !HasAuthority())
	{
		return;
	}

	if (bIsHitReacting)
	{
		// The configured duration is a fallback for enemies without a hit montage.
		// A playing montage always keeps the enemy rooted until it actually ends.
		if (GetWorld()->GetTimeSeconds() >= HitReactionEndTime && !IsHitReactionMontagePlaying())
		{
			bIsHitReacting = false;
		}
		else
		{
			StopAIMovement();
		}
	}

	if (bIsUsingSkill && GetWorld()->GetTimeSeconds() >= SkillStateEndTime)
	{
		bIsUsingSkill = false;
	}

	DecisionElapsed += DeltaTime;
	if (DecisionElapsed >= DecisionInterval)
	{
		DecisionElapsed = 0.0f;
		UpdateAI();
	}
}

float AEnemyBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (!HasAuthority() || bIsDead || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	// Level gap: a lower-level player deals less damage to a higher-level enemy (hard content).
	const AAPPlayerState* AttackerState = EventInstigator ? EventInstigator->GetPlayerState<AAPPlayerState>() : nullptr;
	const float GapMultiplier = AttackerState ? UAPProgressionLibrary::GetLevelGapDamageMultiplier(AttackerState->GetCharacterLevel(), EnemyLevel) : 1.0f;
	const float FinalDamage = UAPProgressionLibrary::ApplyDefense(DamageAmount * GapMultiplier, Defense, EnemyLevel);
	if (AttackerState && FinalDamage > 0.0f) bWasDamagedByPlayer = true;
	CurrentHealth = FMath::Max(0.0f, CurrentHealth - FinalDamage);

	// Being attacked is a direct aggro event, even when the player struck from
	// outside this enemy's normal sight range. Nearby allies receive the same
	// target; no level-wide registry or Level Blueprint array is needed.
	if (APawn* AttackerPawn = EventInstigator ? EventInstigator->GetPawn() : nullptr)
	{
		// Threat = damage dealt; the first attacker is engaged immediately.
		AddThreat(AttackerPawn, FMath::Max(1.0f, FinalDamage));
		if (!CurrentTarget) EngageTarget(AttackerPawn);
		AlertNearbyEnemies(AttackerPawn);
	}

	// Death takes priority over hit reaction. In particular, a montage from a
	// preceding hit must not remain visible while the death event begins.
	if (CurrentHealth <= 0.0f)
	{
		Die(EventInstigator);
		OnHealthChanged(CurrentHealth, MaxHealth);
		EnemyHealthChangedDelegate.Broadcast(CurrentHealth, MaxHealth);
		return FinalDamage;
	}

	bIsHitReacting = true;
	HitReactionEndTime = GetWorld()->GetTimeSeconds() + HitReactionDuration;
	OnHealthChanged(CurrentHealth, MaxHealth);
	EnemyHealthChangedDelegate.Broadcast(CurrentHealth, MaxHealth);

	// Stop right away instead of waiting for the next AI decision.
	StopAIMovement();

	// Every client (and the server, for anim-driven timing) restarts the hit montage.
	MulticastHitReaction();

	return FinalDamage;
}

void AEnemyBase::ApplyRankStats()
{
	const UAPProgressionSettings* Settings = GetDefault<UAPProgressionSettings>();
	EnemyLevel = FMath::Clamp(EnemyLevel, 1, Settings->EnemyMaxLevel);
	if (!bUseRankStats)
	{
		return;
	}

	const FAPEnemyRankStats& RankStats = Settings->GetEnemyRankStats(EnemyRank);
	const float ToughnessMultiplier = Settings->GetToughnessHealthMultiplier(EnemyToughness);

	// Balanced against an on-pace same-level player (base stats + region-appropriate equipment).
	float PlayerAttack = 0.0f, PlayerMaxHealth = 0.0f, PlayerDefense = 0.0f;
	UAPProgressionLibrary::GetExpectedPlayerStats(EnemyLevel, PlayerAttack, PlayerMaxHealth, PlayerDefense);

	Defense = FMath::FloorToFloat(UAPProgressionLibrary::GetDefenseLevelFactor(EnemyLevel) * RankStats.DefenseRatio * DefenseMultiplier);

	// HP = hits * damage per player basic attack after this enemy's defense.
	const float PlayerHitDamage = UAPProgressionLibrary::ApplyDefense(PlayerAttack, UAPProgressionLibrary::GetDefenseLevelFactor(EnemyLevel) * RankStats.DefenseRatio, EnemyLevel)
		* UAPProgressionLibrary::GetPlayerDamageNumberMultiplier();
	MaxHealth = FMath::Max(1.0f, FMath::FloorToFloat(RankStats.BasicHitsToKill * PlayerHitDamage * ToughnessMultiplier * HealthMultiplier));

	// Attack is chosen so one basic hit removes HitPercentOfPlayerHealth % after the player's defense.
	const int32 PlayerLevel = FMath::Min(EnemyLevel, Settings->PlayerMaxLevel);
	const float PlayerTakenRatio = FMath::Max(0.01f, UAPProgressionLibrary::ApplyDefense(1.0f, PlayerDefense, PlayerLevel));
	AttackDamage = FMath::Max(0.0f, FMath::FloorToFloat(PlayerMaxHealth * RankStats.HitPercentOfPlayerHealth / 100.0f / PlayerTakenRatio * AttackMultiplier));
	SkillDamage = FMath::FloorToFloat(AttackDamage * RankStats.SkillDamageMultiplier);

	ExperienceReward = FMath::Max(1, FMath::RoundToInt(UAPProgressionLibrary::GetRequiredExperience(EnemyLevel) * RankStats.ExperienceRewardRatio * ExperienceMultiplier));
}

void AEnemyBase::SetEnemyLevel(int32 NewLevel)
{
	if (bIsDead || !HasAuthority())
	{
		return;
	}

	EnemyLevel = FMath::Clamp(NewLevel, 1, GetDefault<UAPProgressionSettings>()->EnemyMaxLevel);
	ApplyRankStats();
	CurrentHealth = MaxHealth;
	OnHealthChanged(CurrentHealth, MaxHealth);
	EnemyHealthChangedDelegate.Broadcast(CurrentHealth, MaxHealth);
}

void AEnemyBase::ApplyDifficulty(int32 LevelBonus, float InHealthMultiplier, float DamageMultiplier, float RewardMultiplier)
{
	if (!HasAuthority() || bIsDead || bDifficultyApplied) return;
	bDifficultyApplied = true;
	if (LevelBonus != 0) SetEnemyLevel(EnemyLevel + LevelBonus);
	MaxHealth = FMath::Max(1.0f, MaxHealth * FMath::Max(0.01f, InHealthMultiplier));
	CurrentHealth = MaxHealth;
	AttackDamage *= FMath::Max(0.0f, DamageMultiplier);
	SkillDamage *= FMath::Max(0.0f, DamageMultiplier);
	ExperienceReward = FMath::Max(0, FMath::RoundToInt(ExperienceReward * FMath::Max(0.0f, RewardMultiplier)));
	GoldReward = FMath::Max(0, FMath::RoundToInt(GoldReward * FMath::Max(0.0f, RewardMultiplier)));
	OnHealthChanged(CurrentHealth, MaxHealth);
	EnemyHealthChangedDelegate.Broadcast(CurrentHealth, MaxHealth);
	ForceNetUpdate();
}

void AEnemyBase::UpdateAI()
{
	if (bIsDead)
	{
		return;
	}

	// Stay in place while the skill or hit-reaction animation plays.
	if (bIsAttacking || bIsUsingSkill || bIsHitReacting)
	{
		StopAIMovement();
		return;
	}

	// Multiplayer target selection: highest threat first, otherwise the nearest player in sight.
	APawn* DesiredTarget = SelectTarget();
	if (!DesiredTarget)
	{
		// Without threat, keep the current target only while it stays in sight (or forever with return-home disabled).
		const bool bCurrentValid = CurrentTarget && !(CurrentTarget->GetPlayerState<AAPPlayerState>() && CurrentTarget->GetPlayerState<AAPPlayerState>()->IsDead());
		const bool bCurrentInSight = bCurrentValid && FVector::DistSquared2D(GetActorLocation(), CurrentTarget->GetActorLocation()) <= FMath::Square(DetectionRange);
		DesiredTarget = bCurrentValid && (bCurrentInSight || !bReturnToHome) ? CurrentTarget.Get() : FindNearestPlayerPawn(DetectionRange);
	}
	if (!DesiredTarget)
	{
		SetTarget(nullptr);
		ReturnHome();
		return;
	}

	if (CurrentTarget != DesiredTarget)
	{
		SetTarget(DesiredTarget);
	}
	FaceTarget();

	const float DistanceToTarget = FVector::Dist2D(GetActorLocation(), CurrentTarget->GetActorLocation());
	const bool bShouldUseSkill = bCanUseSkill && BasicAttacksSinceLastSkill >= BasicAttacksPerSkill;
	if (bShouldUseSkill)
	{
		if (DistanceToTarget <= SkillRange)
		{
			StopAIMovement();
			UseSkill();
		}
		else if (bCanChaseTarget)
		{
			ChaseTarget();
		}
		else
		{
			StopAIMovement();
		}
		return;
	}

	if (DistanceToTarget <= AttackRange)
	{
		StopAIMovement();
		AttackTarget();
	}
	else if (bCanChaseTarget)
	{
		// Close the distance until a basic attack can begin.
		ChaseTarget();
	}
	else
	{
		StopAIMovement();
	}
}

void AEnemyBase::EngageTarget(APawn* Target)
{
	if (HasAuthority() && !bIsDead && IsValid(Target))
	{
		AddThreat(Target, 1.0f);
		SetTarget(Target);
	}
}

void AEnemyBase::AlertNearbyEnemies(APawn* Target)
{
	if (!Target || PackAggroRadius <= 0.0f)
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyPackAggro), false, this);
	GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		GetActorLocation() + FVector(0.0f, 0.0f, 100.0f),
		FQuat::Identity,
		FCollisionObjectQueryParams(ECC_GameTraceChannel2),
		FCollisionShape::MakeCapsule(PackAggroRadius, PackAggroRadius + 200.0f),
		Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (AEnemyBase* NearbyEnemy = Cast<AEnemyBase>(Overlap.GetActor()))
		{
			NearbyEnemy->EngageTarget(Target);
		}
	}
}

void AEnemyBase::SetTarget(APawn* NewTarget)
{
	if (CurrentTarget == NewTarget)
	{
		return;
	}

	APawn* PreviousTarget = CurrentTarget;
	const bool bHadTarget = PreviousTarget != nullptr;
	CurrentTarget = NewTarget;
	if (!CurrentTarget)
	{
		// An old animation notify cannot damage after combat has ended.
		bBasicAttackDamagePending = false;
	}

	if (CurrentTarget)
	{
		bIsReturningHome = false;

		if (AAPPlayerState* APPlayerState = CurrentTarget->GetPlayerState<AAPPlayerState>())
		{
			APPlayerState->EnterCombat(this);
		}
		OnTargetDetected(CurrentTarget);
	}
	else if (bHadTarget)
	{
		if (AAPPlayerState* APPlayerState = PreviousTarget->GetPlayerState<AAPPlayerState>())
		{
			APPlayerState->ExitCombat(this);
		}
		StopAIMovement();
		OnTargetLost();
	}
}

void AEnemyBase::ChaseTarget()
{
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->MoveToActor(CurrentTarget, AttackRange * 0.8f, true);
	}
}

void AEnemyBase::ReturnHome()
{
	if (!bReturnToHome)
	{
		bIsReturningHome = false;
		return;
	}

	// A little slack because path following stops slightly before the exact point.
	const float ArrivalRadius = HomeAcceptanceRadius + 25.0f;
	if (FVector::DistSquared2D(GetActorLocation(), HomeLocation) <= FMath::Square(ArrivalRadius))
	{
		if (bIsReturningHome)
		{
			bIsReturningHome = false;
			StopAIMovement();
		}
		return;
	}

	bIsReturningHome = true;
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->MoveToLocation(HomeLocation, HomeAcceptanceRadius, /*bStopOnOverlap=*/false);
	}
}

void AEnemyBase::StopAIMovement()
{
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}

	// StopMovement cancels the path request, but does not necessarily clear an
	// already-applied movement velocity until the next movement update.
	GetCharacterMovement()->StopMovementImmediately();
}

bool AEnemyBase::IsHitReactionMontagePlaying() const
{
	if (!HitReactionMontage)
	{
		return false;
	}

	if (const UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		return AnimInstance->Montage_IsPlaying(HitReactionMontage);
	}

	return false;
}

void AEnemyBase::AttackTarget()
{
	const float CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime < NextAttackTime || !CurrentTarget)
	{
		return;
	}

	bIsAttacking = true;
	bBasicAttackDamageApplied = false;
	bBasicAttackDamagePending = true;
	++BasicAttacksSinceLastSkill;
	MulticastBasicAttack(CurrentTarget);
}

void AEnemyBase::ApplyBasicAttackDamage()
{
	// Damage timing belongs to the animation notify, not to attack start. Notifies fire on every machine; only the server applies damage.
	if (!HasAuthority() || bIsDead || !bBasicAttackDamagePending || bBasicAttackDamageApplied || !CurrentTarget)
	{
		return;
	}

	// One basic attack gets exactly one hit opportunity: this Notify.
	bBasicAttackDamagePending = false;

	if (!CanDamageCurrentTarget())
	{
		return;
	}

	bBasicAttackDamageApplied = true;
	UGameplayStatics::ApplyDamage(CurrentTarget, AttackDamage, GetController(), this, nullptr);
}

void AEnemyBase::ApplyMultiHitAttackDamage(float DamageMultiplier)
{
	// Unlike ApplyBasicAttackDamage, each MultiHit notify is a separate hit.
	if (!HasAuthority() || bIsDead || !bIsAttacking || !bBasicAttackDamagePending || !CurrentTarget || DamageMultiplier <= 0.0f)
	{
		return;
	}

	if (!CanDamageCurrentTarget())
	{
		return;
	}

	UGameplayStatics::ApplyDamage(CurrentTarget, AttackDamage * DamageMultiplier, GetController(), this, nullptr);
}

bool AEnemyBase::CanDamageCurrentTarget() const
{
	// The player may have moved away before the weapon reaches its impact frame.
	const FVector ToTarget2D = (CurrentTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (ToTarget2D.IsNearlyZero()
		|| FVector::DistSquared2D(GetActorLocation(), CurrentTarget->GetActorLocation()) > FMath::Square(AttackRange))
	{
		return false;
	}

	// Melee attacks hit only in front of the enemy, inside the configurable cone.
	const float MinForwardDot = FMath::Cos(FMath::DegreesToRadians(AttackHalfAngleDegrees));
	if (FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), ToTarget2D) < MinForwardDot)
	{
		return false;
	}

	return true;
}

void AEnemyBase::FinishBasicAttack()
{
	if (!HasAuthority() || !bIsAttacking)
	{
		return;
	}

	bIsAttacking = false;
	bBasicAttackDamagePending = false;
	NextAttackTime = GetWorld()->GetTimeSeconds() + AttackCooldown;
}

void AEnemyBase::Die(AController* Killer)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	if (AAPGameState* GameState = GetWorld()->GetGameState<AAPGameState>())
	{
		// One shared, code-level notification for tutorial progression and
		// dungeon result UI. bIsDead above guarantees this cannot double count.
		GameState->RegisterEnemyDefeat(this, Killer);
	}

	if (HasAuthority())
	{
		if (AAPPlayerState* KillerPlayerState = Killer ? Killer->GetPlayerState<AAPPlayerState>() : nullptr)
		{
			// EXP / gold are shared with nearby party members; the killer also gets the ultimate gauge.
			UAPPartySubsystem* Parties = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPPartySubsystem>() : nullptr;
			const int32 DirectGold = bDropGoldAsLoot ? 0 : GoldReward;
			if (Parties)
			{
				Parties->DistributeKillRewards(KillerPlayerState, this, GetActorLocation(), ExperienceReward, DirectGold, UltimateGaugeReward);
			}
			else
			{
				if (ExperienceReward > 0) KillerPlayerState->GainExperience(ExperienceReward);
				if (DirectGold > 0) KillerPlayerState->AddGold(DirectGold);
				KillerPlayerState->AddUltimateGauge(UltimateGaugeReward);
			}
			SpawnPersonalLoot(GatherLootReceivers(KillerPlayerState));
		}
		UAPInstanceSubsystem::NotifyEnemyDefeated(this, Killer);
		ThreatTable.Reset();
	}

	bIsAttacking = false;
	bBasicAttackDamageApplied = true;
	bBasicAttackDamagePending = false;
	bIsHitReacting = false;
	bIsUsingSkill = false;
	bIsReturningHome = false;
	SetTarget(nullptr);
	StopAIMovement();
	ApplyDeathPresentation(Killer);
	ForceNetUpdate();

	if (DeathDestroyDelay > 0.0f)
	{
		SetLifeSpan(DeathDestroyDelay);
	}
}

void AEnemyBase::ApplyDeathPresentation(AController* Killer)
{
	// A prior non-lethal hit may still have its montage playing. End it before
	// Blueprints receive OnEnemyDied and start the death animation.
	if (HitReactionMontage)
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.0f, HitReactionMontage);
		}
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HitCapsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanBeDamaged(false);
	OnEnemyDied(Killer);
}

void AEnemyBase::UseSkill()
{
	if (!CurrentTarget)
	{
		return;
	}

	bIsAttacking = false;
	bBasicAttackDamagePending = false;
	bIsUsingSkill = true;
	SkillStateEndTime = GetWorld()->GetTimeSeconds() + SkillStateDuration;
	BasicAttacksSinceLastSkill = 0;
	UGameplayStatics::ApplyDamage(CurrentTarget, SkillDamage, GetController(), this, UAPSkillDamageType::StaticClass());
	MulticastSkillUsed(CurrentTarget);
}

void AEnemyBase::FaceTarget()
{
	if (!CurrentTarget)
	{
		return;
	}

	FVector Direction = CurrentTarget->GetActorLocation() - GetActorLocation();
	Direction.Z = 0.0f;
	if (!Direction.IsNearlyZero())
	{
		const FRotator TargetRotation = Direction.Rotation();
		SetActorRotation(FRotator(0.0f, TargetRotation.Yaw, 0.0f));
	}
}
