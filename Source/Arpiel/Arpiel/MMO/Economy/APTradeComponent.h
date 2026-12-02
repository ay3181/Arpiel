// Player-to-player trade window (items + gold, lock, confirm, atomic exchange). Lives on AAPPlayerController.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APTradeComponent.generated.h"

class AAPPlayerState;
class APlayerController;

USTRUCT(BlueprintType)
struct ARPIEL_API FAPTradeOfferEntry
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category = "Trade") EAPItemCategory Category = EAPItemCategory::Miscellaneous;
	UPROPERTY(BlueprintReadOnly, Category = "Trade") int32 SlotIndex = INDEX_NONE;
	/** Snapshot of what is offered (Quantity = offered amount). Item is rebuilt from ItemRef on clients. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade") FAPItemSlot Item;
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPTradeOffer
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category = "Trade") TArray<FAPTradeOfferEntry> Entries;
	UPROPERTY(BlueprintReadOnly, Category = "Trade") int32 Gold = 0;
	/** Offer frozen; the other side can now review it. Any change unlocks both sides. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade") bool bLocked = false;
	/** Pressed the final trade button (only possible when both are locked). */
	UPROPERTY(BlueprintReadOnly, Category = "Trade") bool bConfirmed = false;
};

/** What one player's trade window shows. Replicated to that player only. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPTradeView
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category = "Trade") bool bActive = false;
	UPROPERTY(BlueprintReadOnly, Category = "Trade") FString PartnerName;
	UPROPERTY(BlueprintReadOnly, Category = "Trade") FAPTradeOffer MyOffer;
	UPROPERTY(BlueprintReadOnly, Category = "Trade") FAPTradeOffer PartnerOffer;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnTradeUpdated, const FAPTradeView&, View);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnTradeFinished, bool, bCompleted);

UCLASS(ClassGroup = (MMO), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPTradeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAPTradeComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Sends a trade request (the target gets an invite popup). */
	UFUNCTION(BlueprintCallable, Category = "Trade") void RequestTrade(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Trade") void AddItemToTrade(EAPItemCategory Category, int32 SlotIndex, int32 Quantity = 1);
	UFUNCTION(BlueprintCallable, Category = "Trade") void RemoveItemFromTrade(int32 EntryIndex);
	UFUNCTION(BlueprintCallable, Category = "Trade") void SetTradeGold(int32 Gold);
	/** Toggles the lock of my offer. */
	UFUNCTION(BlueprintCallable, Category = "Trade") void SetTradeLocked(bool bLocked);
	/** Final confirmation. The exchange runs when both sides confirmed. */
	UFUNCTION(BlueprintCallable, Category = "Trade") void ConfirmTrade();
	UFUNCTION(BlueprintCallable, Category = "Trade") void CancelTrade();

	UFUNCTION(BlueprintPure, Category = "Trade") FAPTradeView GetTradeView() const { return View; }
	UFUNCTION(BlueprintPure, Category = "Trade") bool IsTrading() const { return View.bActive; }

	UPROPERTY(BlueprintAssignable, Category = "Trade") FAPOnTradeUpdated OnTradeUpdated;
	UPROPERTY(BlueprintAssignable, Category = "Trade") FAPOnTradeFinished OnTradeFinished;

	/** Server: opens a session between this player and Other (called when a trade invite is accepted). */
	bool BeginTradeWith(UAPTradeComponent* Other, FString& OutError);

protected:
	UFUNCTION(Server, Reliable) void ServerRequestTrade(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerAddItemToTrade(EAPItemCategory Category, int32 SlotIndex, int32 Quantity);
	UFUNCTION(Server, Reliable) void ServerRemoveItemFromTrade(int32 EntryIndex);
	UFUNCTION(Server, Reliable) void ServerSetTradeGold(int32 Gold);
	UFUNCTION(Server, Reliable) void ServerSetTradeLocked(bool bLocked);
	UFUNCTION(Server, Reliable) void ServerConfirmTrade();
	UFUNCTION(Server, Reliable) void ServerCancelTrade();
	UFUNCTION(Client, Reliable) void ClientTradeFinished(bool bCompleted);

private:
	UFUNCTION() void OnRep_View();
	APlayerController* GetOwningController() const;
	AAPPlayerState* GetOwningPlayerState() const;
	bool HasOwnerAuthority() const;
	/** Server: pushes both offers into both replicated views. */
	void SyncViews();
	/** Server: any offer change resets every lock/confirmation. */
	void ResetLocks();
	void EndSession(bool bCompleted, const FString& Reason);
	bool ValidateOffer(const FAPTradeOffer& Offer, const AAPPlayerState* Owner) const;
	bool ExecuteTrade(FString& OutError);

	UPROPERTY(ReplicatedUsing = OnRep_View) FAPTradeView View;

	/** Server: the other side of the session. */
	TWeakObjectPtr<UAPTradeComponent> Partner;
	/** Server: my authoritative offer. */
	FAPTradeOffer Offer;
};
