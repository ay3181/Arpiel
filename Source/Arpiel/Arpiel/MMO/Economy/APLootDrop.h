// Personal loot. When an enemy dies, every eligible player (damaged it, or is in the killer's nearby party)
// rolls the enemy's LootTable separately, so two players can get different items from the same kill.
// Each item is its own drop that only its owner can see and pick up (other players never receive it).
//
// Pickup: walk over it. The item jumps into the character and disappears; when the bag is full it only
// hops up and stays (walk over it again after making room).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APLootDrop.generated.h"

class AAPPlayerState;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;
class UTexture2D;
class ULevel;

UCLASS(Blueprintable)
class ARPIEL_API AAPLootDrop : public AActor
{
	GENERATED_BODY()

public:
	AAPLootDrop();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * Server: call right after spawning (spawn with Owner = the receiver's PlayerController).
	 * Item may be empty when this drop carries only gold. LaunchOrigin = where the item flies out from.
	 */
	void InitPersonalLoot(const FAPItemSlot& InItem, int32 InGold, AAPPlayerState* InReceiver, const FVector& LaunchOrigin);

	/**
	 * Server: spawns a personal drop for Receiver at a random spot (LootScatterRadius) around Origin,
	 * in Level (nullptr = persistent level). DropClass empty = Project Settings default.
	 */
	static AAPLootDrop* SpawnPersonalDrop(UWorld* World, TSubclassOf<AAPLootDrop> DropClass, AAPPlayerState* Receiver,
		const FAPItemSlot& Item, int32 Gold, const FVector& Origin, ULevel* Level, const AActor* IgnoreActor = nullptr);

	/** Server: right-click pickup (walking over it does the same automatically). True when collected. */
	bool TryPickup(AAPPlayerState* Player);

	UFUNCTION(BlueprintPure, Category = "Loot") bool CanBePickedUpBy(const AAPPlayerState* Player) const;
	/** The item in this drop (empty for a gold-only drop). */
	UFUNCTION(BlueprintPure, Category = "Loot") FAPItemSlot GetItem() const;
	/** Kept for older Blueprints: the item as a one-element array. */
	UFUNCTION(BlueprintPure, Category = "Loot") TArray<FAPItemSlot> GetItems() const { return Items; }
	UFUNCTION(BlueprintPure, Category = "Loot") int32 GetGold() const { return Gold; }
	/** Item icon (nullptr for gold) - e.g. feed it to a billboard material / widget in the Blueprint. */
	UFUNCTION(BlueprintPure, Category = "Loot") UTexture2D* GetItemIcon() const;

	/** Owner's machine: the drop appeared / its content changed. Set the mesh, rarity VFX, icon here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Loot") void OnLootUpdated();
	/** Owner's machine: started flying into Collector (sound / sparkle). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Loot") void OnLootCollected(AActor* Collector);
	/** Owner's machine: bag full, the drop only hopped. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Loot") void OnLootBounced();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot") TObjectPtr<USphereComponent> ClickVolume;
	/** Animated part (pop-out / idle bob / fly-in / hop). Attach extra visuals (VFX, widgets) to it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot") TObjectPtr<USceneComponent> Visual;
	/** Assign an item / pouch mesh in the Blueprint child. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot") TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, Category = "Loot|Animation", meta = (ClampMin = "0.05")) float PopDuration = 0.45f;
	UPROPERTY(EditDefaultsOnly, Category = "Loot|Animation", meta = (ClampMin = "0.0")) float PopHeight = 140.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Loot|Animation", meta = (ClampMin = "0.0")) float IdleBobHeight = 8.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Loot|Animation") float IdleSpinDegreesPerSecond = 90.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Loot|Animation", meta = (ClampMin = "0.05")) float CollectDuration = 0.35f;
	/** How high the item jumps on its way into the character. */
	UPROPERTY(EditDefaultsOnly, Category = "Loot|Animation", meta = (ClampMin = "0.0")) float CollectArcHeight = 120.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Loot|Animation", meta = (ClampMin = "0.05")) float BounceDuration = 0.45f;
	UPROPERTY(EditDefaultsOnly, Category = "Loot|Animation", meta = (ClampMin = "0.0")) float BounceHeight = 90.0f;

private:
	enum class EVisualPhase : uint8 { Pop, Idle, Bounce, Collect, Done };

	UFUNCTION() void OnRep_Loot();
	UFUNCTION(NetMulticast, Reliable) void MulticastCollected(AActor* Collector);
	UFUNCTION(NetMulticast, Unreliable) void MulticastBounced();

	/** Server: puts the content into the receiver's bag. True when nothing is left. */
	bool GiveToReceiver(AAPPlayerState* Player);
	void CollectBy(AAPPlayerState* Player);
	void UpdateAutoPickup(float DeltaSeconds);
	void UpdateVisual(float DeltaSeconds);
	bool IsVisibleLocally() const;

	UPROPERTY(ReplicatedUsing = OnRep_Loot) TArray<FAPItemSlot> Items;
	UPROPERTY(ReplicatedUsing = OnRep_Loot) int32 Gold = 0;
	/** Where the pop-out animation starts (the enemy). Sent once. */
	UPROPERTY(Replicated) FVector_NetQuantize LaunchOrigin;

	// Server
	TWeakObjectPtr<AAPPlayerState> Receiver;
	bool bReceiverInside = false;
	bool bCollected = false;
	float RetryElapsed = 0.0f;
	double SpawnTime = 0.0;

	// Visual (owner's machine)
	EVisualPhase Phase = EVisualPhase::Pop;
	float PhaseTime = 0.0f;
	float IdleTime = 0.0f;
	FVector CollectStart = FVector::ZeroVector;
	TWeakObjectPtr<AActor> CollectTarget;
};
