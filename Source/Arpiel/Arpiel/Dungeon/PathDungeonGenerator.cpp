#include "Arpiel/Dungeon/PathDungeonGenerator.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

APathDungeonGenerator::APathDungeonGenerator()
{
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	PathSpline = CreateDefaultSubobject<USplineComponent>(TEXT("PathSpline"));
	PathSpline->SetupAttachment(SceneRoot);
	PathSpline->SetClosedLoop(false);

	PathPreview = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("PathPreview"));
	PathPreview->SetupAttachment(SceneRoot);
	PathPreview->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	BorderPreview = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("BorderPreview"));
	BorderPreview->SetupAttachment(SceneRoot);
	BorderPreview->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	StopPreview = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("StopPreview"));
	StopPreview->SetupAttachment(SceneRoot);
	StopPreview->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	PathMesh = CubeMesh.Object;
	BorderMesh = CubeMesh.Object;
	StopMesh = CylinderMesh.Object;
}

void APathDungeonGenerator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildDungeon();
}

void APathDungeonGenerator::BeginPlay()
{
	Super::BeginPlay();
	if (bSpawnEncountersOnBeginPlay)
	{
		SpawnEncounters();
	}
}

void APathDungeonGenerator::GenerateNewDungeon()
{
	Seed = FMath::Rand();
	RebuildDungeon();
}

void APathDungeonGenerator::RebuildDungeon()
{
	BuildLayout();
	BuildPreview();
}

FTransform APathDungeonGenerator::GetPlayerStartTransform() const
{
	return GeneratedStops.IsEmpty() ? GetActorTransform() : GeneratedStops[0].Transform * GetActorTransform();
}

void APathDungeonGenerator::BuildLayout()
{
	FRandomStream Random(Seed);
	GeneratedStops.Reset();
	PathSpline->ClearSplinePoints(false);

	// Start and finish point north (+Y). The route may wander sharply in-between,
	// but always reaches E with the sense that the player made forward progress.
	FVector CurrentPosition = FVector::ZeroVector;
	PathSpline->AddSplinePoint(CurrentPosition, ESplineCoordinateSpace::Local, false);
	GeneratedStops.Add({ EDungeonPathStopType::Start, FTransform(FRotator::ZeroRotator, CurrentPosition), 0 });

	TArray<EDungeonPathStopType> StopTypes;
	if (bIsFinalDungeonInRegion)
	{
		for (int32 CombatIndex = 0; CombatIndex < CombatStopsBeforeMidBoss; ++CombatIndex)
		{
			StopTypes.Add(EDungeonPathStopType::Combat);
		}
		StopTypes.Add(EDungeonPathStopType::MidBoss);
		for (int32 CombatIndex = 0; CombatIndex < CombatStopsAfterMidBoss; ++CombatIndex)
		{
			StopTypes.Add(EDungeonPathStopType::Combat);
		}
	}
	else
	{
		const int32 Minimum = FMath::Min(MinimumCombatStopsWithoutMidBoss, MaximumCombatStopsWithoutMidBoss);
		const int32 Maximum = FMath::Max(MinimumCombatStopsWithoutMidBoss, MaximumCombatStopsWithoutMidBoss);
		for (int32 CombatIndex = 0; CombatIndex < Random.RandRange(Minimum, Maximum); ++CombatIndex)
		{
			StopTypes.Add(EDungeonPathStopType::Combat);
		}
	}
	StopTypes.Add(EDungeonPathStopType::FinalBoss);

	TArray<int32> BendBeforeStopIndices;
	const int32 AvailableBendLocations = FMath::Max(0, StopTypes.Num() - 2);
	const int32 BendsToAdd = bIncludeBends ? FMath::Min(BendCount, AvailableBendLocations) : 0;
	while (BendBeforeStopIndices.Num() < BendsToAdd)
	{
		// Never bend before the first stop or immediately before E.
		const int32 Candidate = Random.RandRange(1, StopTypes.Num() - 2);
		BendBeforeStopIndices.AddUnique(Candidate);
	}
	BendBeforeStopIndices.Sort();

	const float MinimumAngle = FMath::Min(MinimumBendAngle, MaximumBendAngle);
	const float MaximumAngle = FMath::Max(MinimumBendAngle, MaximumBendAngle);
	float HeadingAngle = 90.0f; // +Y: the reference image's bottom-to-top progress.
	TArray<float> HeadingAfterBend;
	for (int32 BendIndex = 0; BendIndex < BendsToAdd; ++BendIndex)
	{
		if (BendIndex == BendsToAdd - 1)
		{
			// The last bend recovers an upward final approach. Try a randomized
			// upward angle first; 90 degrees is a guaranteed valid fallback.
			float RecoveryAngle = 90.0f;
			for (int32 Attempt = 0; Attempt < 24; ++Attempt)
			{
				const float Candidate = Random.FRandRange(35.0f, 145.0f);
				const float Delta = FMath::Abs(FMath::FindDeltaAngleDegrees(HeadingAngle, Candidate));
				if (Delta >= MinimumAngle && Delta <= MaximumAngle)
				{
					RecoveryAngle = Candidate;
					break;
				}
			}
			HeadingAngle = RecoveryAngle;
		}
		else
		{
			const float TurnAmount = Random.FRandRange(MinimumAngle, MaximumAngle);
			HeadingAngle += Random.RandBool() ? TurnAmount : -TurnAmount;
		}
		HeadingAfterBend.Add(HeadingAngle);
	}

	auto AddStop = [this, &Random, &CurrentPosition, &HeadingAngle](EDungeonPathStopType Type)
	{
		float DistanceToPreviousStop = FMath::Max(PathWidth * 1.8f, SegmentLength + Random.FRandRange(-SegmentLengthVariance, SegmentLengthVariance));
		const float HeadingRadians = FMath::DegreesToRadians(HeadingAngle);
		// E is always above S in the generator's local coordinates, in addition
		// to its final approach already facing into the positive Y half-plane.
		if (Type == EDungeonPathStopType::FinalBoss)
		{
			const float ForwardY = FMath::Sin(HeadingRadians);
			if (ForwardY > KINDA_SMALL_NUMBER)
			{
				DistanceToPreviousStop = FMath::Max(DistanceToPreviousStop, (SegmentLength - CurrentPosition.Y) / ForwardY);
			}
		}
		CurrentPosition += FVector(FMath::Cos(HeadingRadians), FMath::Sin(HeadingRadians), 0.0f) * DistanceToPreviousStop;
		PathSpline->AddSplinePoint(CurrentPosition, ESplineCoordinateSpace::Local, false);
		const int32 EnemyCount = Type == EDungeonPathStopType::Combat ? Random.RandRange(4, 8) : 1;
		GeneratedStops.Add({ Type, FTransform(FRotator::ZeroRotator, CurrentPosition), EnemyCount });
	};

	for (int32 StopIndex = 0; StopIndex < StopTypes.Num(); ++StopIndex)
	{
		const int32 BendIndex = BendBeforeStopIndices.Find(StopIndex);
		if (BendIndex != INDEX_NONE)
		{
			// Keep a little straight path before the corner, then apply one random
			// 60~180 degree change. This is a bend, not a rectangular U-turn.
			const float LeadInDistance = FMath::Max(PathWidth * 1.5f, SegmentLength * Random.FRandRange(0.30f, 0.50f));
			const float HeadingRadians = FMath::DegreesToRadians(HeadingAngle);
			CurrentPosition += FVector(FMath::Cos(HeadingRadians), FMath::Sin(HeadingRadians), 0.0f) * LeadInDistance;
			PathSpline->AddSplinePoint(CurrentPosition, ESplineCoordinateSpace::Local, false);
			HeadingAngle = HeadingAfterBend[BendIndex];
		}
		AddStop(StopTypes[StopIndex]);
	}
	PathSpline->UpdateSpline();
}

void APathDungeonGenerator::BuildPreview()
{
	PathPreview->ClearInstances();
	BorderPreview->ClearInstances();
	StopPreview->ClearInstances();
	PathPreview->SetStaticMesh(PathMesh);
	BorderPreview->SetStaticMesh(BorderMesh);
	StopPreview->SetStaticMesh(StopMesh);

	for (int32 PointIndex = 0; PointIndex + 1 < PathSpline->GetNumberOfSplinePoints(); ++PointIndex)
	{
		AddPathSegmentPreview(PathSpline->GetLocationAtSplinePoint(PointIndex, ESplineCoordinateSpace::Local), PathSpline->GetLocationAtSplinePoint(PointIndex + 1, ESplineCoordinateSpace::Local));
	}

	for (const FGeneratedDungeonPathStop& Stop : GeneratedStops)
	{
		const float Radius = Stop.Type == EDungeonPathStopType::FinalBoss ? CombatAreaRadius * 1.35f : CombatAreaRadius;
		StopPreview->AddInstance(FTransform(FRotator::ZeroRotator, Stop.Transform.GetLocation() - FVector(0.0f, 0.0f, 40.0f), FVector(Radius / 50.0f, Radius / 50.0f, 0.15f)));
	}
}

void APathDungeonGenerator::AddPathSegmentPreview(const FVector& Start, const FVector& End)
{
	const FVector Delta = End - Start;
	const float Length = Delta.Size2D();
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const FRotator Rotation = Delta.Rotation();
	const FVector Midpoint = (Start + End) * 0.5f;
	PathPreview->AddInstance(FTransform(Rotation, Midpoint - FVector(0.0f, 0.0f, 55.0f), FVector(Length / 100.0f, PathWidth / 100.0f, 0.10f)));

	const FVector Right = Rotation.RotateVector(FVector::RightVector);
	const FVector BorderScale(Length / 100.0f, 0.35f, BorderHeight / 100.0f);
	BorderPreview->AddInstance(FTransform(Rotation, Midpoint + Right * (PathWidth * 0.5f + 18.0f) + FVector(0.0f, 0.0f, BorderHeight * 0.5f), BorderScale));
	BorderPreview->AddInstance(FTransform(Rotation, Midpoint - Right * (PathWidth * 0.5f + 18.0f) + FVector(0.0f, 0.0f, BorderHeight * 0.5f), BorderScale));
}

void APathDungeonGenerator::SpawnEncounters()
{
	FRandomStream Random(Seed);
	for (int32 StopIndex = 1; StopIndex < GeneratedStops.Num(); ++StopIndex)
	{
		const FGeneratedDungeonPathStop& Stop = GeneratedStops[StopIndex];
		TSubclassOf<APawn> SpawnClass = NormalEnemyClass;
		if (Stop.Type == EDungeonPathStopType::MidBoss)
		{
			SpawnClass = MidBossClass;
		}
		else if (Stop.Type == EDungeonPathStopType::FinalBoss)
		{
			SpawnClass = FinalBossClass;
		}

		if (!SpawnClass)
		{
			continue;
		}

		for (int32 EnemyIndex = 0; EnemyIndex < Stop.EnemyCount; ++EnemyIndex)
		{
			const float Angle = Random.FRandRange(0.0f, UE_TWO_PI);
			const float Radius = Stop.EnemyCount == 1 ? 0.0f : Random.FRandRange(PathWidth * 0.18f, CombatAreaRadius * 0.58f);
			FTransform SpawnTransform = Stop.Transform * GetActorTransform();
			SpawnTransform.AddToTranslation(FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 100.0f));
			SpawnTransform.SetRotation((GetActorLocation() - SpawnTransform.GetLocation()).Rotation().Quaternion());

			if (APawn* SpawnedEnemy = GetWorld()->SpawnActor<APawn>(SpawnClass, SpawnTransform))
			{
				SpawnedEnemy->Tags.AddUnique(FName(*FString::Printf(TEXT("DungeonStop_%d"), StopIndex)));
				OnEncounterSpawned(SpawnedEnemy, Stop.Type, StopIndex);
			}
		}
	}
}
