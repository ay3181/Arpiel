#include "Arpiel/MMO/Dungeon/APEnemySpawner.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

AAPEnemySpawner::AAPEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false; // server-only logic; the enemies themselves replicate
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void AAPEnemySpawner::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority()) return;
	TrySpawnMissing();
	GetWorldTimerManager().SetTimer(CheckTimer, this, &AAPEnemySpawner::TrySpawnMissing, 2.0f, true);
}

void AAPEnemySpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(CheckTimer);
	Super::EndPlay(EndPlayReason);
}

int32 AAPEnemySpawner::GetAliveCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AEnemyBase>& Enemy : Alive) if (Enemy.IsValid() && !Enemy->IsDead()) ++Count;
	return Count;
}

bool AAPEnemySpawner::IsActive() const
{
	if (ActivationRadius <= 0.0f) return true;
	for (const AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(this))
	{
		const APawn* Pawn = Player->GetPawn();
		if (Pawn && FVector::DistSquared(Pawn->GetActorLocation(), GetActorLocation()) <= FMath::Square(ActivationRadius)) return true;
	}
	return false;
}

void AAPEnemySpawner::TrySpawnMissing()
{
	Alive.RemoveAll([](const TWeakObjectPtr<AEnemyBase>& Enemy) { return !Enemy.IsValid(); });
	if (EnemyClasses.IsEmpty() || !IsActive()) return;
	const int32 Missing = MaxAlive - Alive.Num() - PendingRespawns;
	for (int32 Index = 0; Index < Missing; ++Index) SpawnOne();
}

AEnemyBase* AAPEnemySpawner::SpawnOne()
{
	UWorld* World = GetWorld();
	const TSubclassOf<AEnemyBase> EnemyClass = EnemyClasses[FMath::RandRange(0, EnemyClasses.Num() - 1)];
	if (!World || !EnemyClass) return nullptr;

	FVector Location = GetActorLocation();
	if (UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(World))
	{
		FNavLocation NavLocation;
		if (SpawnRadius > 0.0f && NavSystem->GetRandomReachablePointInRadius(GetActorLocation(), SpawnRadius, NavLocation)) Location = NavLocation.Location;
	}
	Location.Z += 100.0f; // spawn slightly above the floor; the capsule settles

	const FRotator Rotation(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f);
	AEnemyBase* Enemy = World->SpawnActorDeferred<AEnemyBase>(EnemyClass, FTransform(Rotation, Location), this, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Enemy) return nullptr;
	if (MinLevel > 0 && MaxLevel >= MinLevel) Enemy->SetInitialLevel(FMath::RandRange(MinLevel, MaxLevel));
	Enemy->FinishSpawning(FTransform(Rotation, Location));
	Enemy->OnDestroyed.AddDynamic(this, &AAPEnemySpawner::HandleEnemyDestroyed);
	Alive.Add(Enemy);
	return Enemy;
}

void AAPEnemySpawner::HandleEnemyDestroyed(AActor* DestroyedActor)
{
	Alive.RemoveAll([DestroyedActor](const TWeakObjectPtr<AEnemyBase>& Enemy) { return !Enemy.IsValid() || Enemy.Get() == DestroyedActor; });
	if (!HasAuthority() || !GetWorld() || GetWorld()->bIsTearingDown) return;
	++PendingRespawns;
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		PendingRespawns = FMath::Max(0, PendingRespawns - 1);
		if (IsActive() && Alive.Num() < MaxAlive) SpawnOne();
	}), FMath::Max(0.1f, RespawnDelay), false);
}
