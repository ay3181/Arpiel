// Dropped loot bag. Server authoritative; owner (killer's party) priority for a while, then free for all.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APLootDrop.generated.h"

class AAPPlayerState;
class USphereComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ARPIEL_API AAPLootDrop : public AActor
{
	GENERATED_BODY()

public:
	AAPLootDrop();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: fills the bag right after spawning. */
	void InitLoot(const TArray<FAPItemSlot>& InItems, int32 InGold, AAPPlayerState* InOwner);

	/** Server: gives everything that fits to Player. Returns true when the bag became empty (and was destroyed). */
	bool TryPickup(AAPPlayerState* Player);

	UFUNCTION(BlueprintPure, Category = "Loot") bool CanBePickedUpBy(const AAPPlayerState* Player) const;
	UFUNCTION(BlueprintPure, Category = "Loot") TArray<FAPItemSlot> GetItems() const { return Items; }
	UFUNCTION(BlueprintPure, Category = "Loot") int32 GetGold() const { return Gold; }
	/** Name shown on the drop's label (owner priority). */
	UFUNCTION(BlueprintPure, Category = "Loot") FString GetOwnerName() const { return OwnerName; }

	/** Blueprint hook (all machines): items/gold changed or the drop appeared. Use it for the label / rarity VFX. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Loot") void OnLootUpdated();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot") TObjectPtr<USphereComponent> ClickVolume;
	/** Assign a bag/chest mesh in the Blueprint child. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot") TObjectPtr<UStaticMeshComponent> Mesh;

private:
	UFUNCTION() void OnRep_Loot();

	UPROPERTY(ReplicatedUsing = OnRep_Loot) TArray<FAPItemSlot> Items;
	UPROPERTY(ReplicatedUsing = OnRep_Loot) int32 Gold = 0;
	UPROPERTY(Replicated) FString OwnerName;

	/** Server: party id / player allowed during the ownership window. */
	int32 OwnerPartyId = 0;
	TWeakObjectPtr<AAPPlayerState> OwnerPlayer;
	float OwnershipEndTime = 0.0f;
};
