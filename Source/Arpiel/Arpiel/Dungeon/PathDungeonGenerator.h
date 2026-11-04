#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PathDungeonGenerator.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;
class USplineComponent;
class UStaticMesh;
class APawn;

/** The purpose of a generated stop along the one-way dungeon path. */
UENUM(BlueprintType)
enum class EDungeonPathStopType : uint8
{
	Start,
	Combat,
	MidBoss,
	FinalBoss
};

/** Read-only result of the generator. Use it to draw a minimap or drive UI. */
USTRUCT(BlueprintType)
struct FGeneratedDungeonPathStop
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dungeon")
	EDungeonPathStopType Type = EDungeonPathStopType::Combat;

	UPROPERTY(BlueprintReadOnly, Category = "Dungeon")
	FTransform Transform = FTransform::Identity;

	/** Normal packs contain 4-8 enemies. Boss stops always contain one enemy. */
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon")
	int32 EnemyCount = 0;
};

/**
 * Builds an Elsword-style, walkable, single-route dungeon from S to E.
 *
 * Place a Blueprint child in an otherwise empty level and tune the exposed
 * values. It previews with Engine basic shapes, so art is optional during
 * greyboxing. The final dungeon of a region can insert one M stop before E.
 */
UCLASS(Blueprintable)
class ARPIEL_API APathDungeonGenerator : public AActor
{
	GENERATED_BODY()

public:
	APathDungeonGenerator();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Re-rolls the shape, preview meshes, and stop list with a new seed. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Dungeon|Generation")
	void GenerateNewDungeon();

	/** Rebuilds using the current seed; useful after editing any layout values. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Dungeon|Generation")
	void RebuildDungeon();

	UFUNCTION(BlueprintPure, Category = "Dungeon|Generated")
	const TArray<FGeneratedDungeonPathStop>& GetGeneratedStops() const { return GeneratedStops; }

	UFUNCTION(BlueprintPure, Category = "Dungeon|Generated")
	FTransform GetPlayerStartTransform() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon|Components")
	TObjectPtr<USplineComponent> PathSpline;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon|Preview")
	TObjectPtr<UInstancedStaticMeshComponent> PathPreview;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon|Preview")
	TObjectPtr<UInstancedStaticMeshComponent> BorderPreview;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon|Preview")
	TObjectPtr<UInstancedStaticMeshComponent> StopPreview;

	/** A fixed seed makes a dungeon reproducible for testing and live service. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation")
	int32 Seed = 1027;

	/** Used by normal dungeons (no M): a random count in this inclusive range. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Encounter Flow", meta = (ClampMin = "1", ClampMax = "12"))
	int32 MinimumCombatStopsWithoutMidBoss = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Encounter Flow", meta = (ClampMin = "1", ClampMax = "12"))
	int32 MaximumCombatStopsWithoutMidBoss = 5;

	/** The final regional dungeon's fixed flow is S → Combat x3 → M → Combat x3 → E. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Encounter Flow", meta = (ClampMin = "0", ClampMax = "12"))
	int32 CombatStopsBeforeMidBoss = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Encounter Flow", meta = (ClampMin = "0", ClampMax = "12"))
	int32 CombatStopsAfterMidBoss = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "800.0"))
	float SegmentLength = 2200.0f;

	/** Each pair of stops receives a small, deterministic distance variation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "0.0"))
	float SegmentLengthVariance = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "0.0"))
	float MaximumSideOffset = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation")
	bool bIsFinalDungeonInRegion = false;

	/** Adds a small number of organic direction changes along the route. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation")
	bool bIncludeBends = true;

	/** Two turns give the path shape without losing its overall forward feeling. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "0", ClampMax = "2"))
	int32 BendCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "1.0", ClampMax = "180.0"))
	float MinimumBendAngle = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "1.0", ClampMax = "180.0"))
	float MaximumBendAngle = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation")
	bool bSpawnEncountersOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Geometry", meta = (ClampMin = "200.0"))
	float PathWidth = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Geometry", meta = (ClampMin = "300.0"))
	float CombatAreaRadius = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Geometry", meta = (ClampMin = "20.0"))
	float BorderHeight = 180.0f;

	/** Override these three meshes in a Blueprint child with the biome's art. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Art")
	TObjectPtr<UStaticMesh> PathMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Art")
	TObjectPtr<UStaticMesh> BorderMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Art")
	TObjectPtr<UStaticMesh> StopMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Encounters")
	TSubclassOf<APawn> NormalEnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Encounters")
	TSubclassOf<APawn> MidBossClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Encounters")
	TSubclassOf<APawn> FinalBossClass;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dungeon|Generated")
	TArray<FGeneratedDungeonPathStop> GeneratedStops;

	/** Blueprint hook for gates, quest updates, minimaps, and encounter UI. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon|Encounters")
	void OnEncounterSpawned(APawn* SpawnedEnemy, EDungeonPathStopType StopType, int32 StopIndex);

private:
	void BuildLayout();
	void BuildPreview();
	void SpawnEncounters();
	void AddPathSegmentPreview(const FVector& Start, const FVector& End);
};
