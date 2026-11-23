#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "APTreasureChest.generated.h"

class APawn;
class UAPItemDataAsset;
class USceneComponent;
class UStaticMeshComponent;

/**
 * A locally opened chest. It deliberately does not replicate: every player
 * gets an independent chest state and can claim its own randomized reward.
 */
UCLASS(Blueprintable)
class ARPIEL_API AAPTreasureChest : public AActor
{
	GENERATED_BODY()

public:
	AAPTreasureChest();

	/** Attempts to give the clicking player a random reward and hide this local chest. */
	UFUNCTION(BlueprintCallable, Category = "Chest|Interaction")
	bool Interact(APawn* Player);

	UFUNCTION(BlueprintPure, Category = "Chest|Interaction")
	bool CanInteract(const APawn* Player) const;

	UFUNCTION(BlueprintPure, Category = "Chest|Interaction")
	bool IsOpened() const { return bOpened; }

	/** Called after all rolled items have been placed in the player's inventory. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chest|Interaction")
	void OnChestOpened(APawn* Player, const TArray<FDataTableRowHandle>& GrantedItems);

protected:
	/** Select this component in a Blueprint or placed actor to set its Static Mesh in Details. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> ChestMesh;

	/** Horizontal distance required to open the chest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Interaction", meta = (ClampMin = "0.0"))
	float InteractionRange = 250.0f;

	/**
	 * Item rows from which this chest rolls. Add a table and then select its Row
	 * Name in each entry; no UAPItemDataAsset needs to be created manually.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Rewards")
	TArray<FDataTableRowHandle> ItemPool;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Rewards", meta = (ClampMin = "1"))
	int32 MinRewardCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Rewards", meta = (ClampMin = "1"))
	int32 MaxRewardCount = 4;

	/** False means an asset can be drawn at most once per opening. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Rewards")
	bool bAllowDuplicateItems = false;

private:
	/** Runtime-only and intentionally local to this world/player. */
	bool bOpened = false;

	bool RollRewards(TArray<FDataTableRowHandle>& OutItems) const;
};
