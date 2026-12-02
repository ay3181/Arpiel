// Portal / dungeon entrance. Server decides how the player travels (see AAPGameMode::TravelPlayerToZone).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "APZonePortal.generated.h"

class UBoxComponent;
class AAPPlayerState;
class UUserWidget;

UCLASS(Blueprintable)
class ARPIEL_API AAPZonePortal : public AActor
{
	GENERATED_BODY()

public:
	AAPZonePortal();

	/**
	 * Dungeon entrance: a row name of the dungeon table. When set, using the portal opens the dungeon entry
	 * window (difficulty / party check) and TargetMap is ignored.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Dungeon")
	FName DungeonId;

	/** Optional entry window for this portal (child of UAPDungeonEntryWidget). Empty = controller default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Dungeon")
	TSubclassOf<class UAPDungeonEntryWidget> DungeonEntryWidgetClass;

	/** Destination map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	TSoftObjectPtr<UWorld> TargetMap;

	/**
	 * Optional "ip:port" of another dedicated server that hosts TargetMap (zone servers).
	 * Empty: listen/single-server games move the whole server (party leader / host only).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	FString TargetServerAddress;

	/** Single-server mode: only the party leader (or a solo player) may start the travel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bRequirePartyLeader = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal", meta = (ClampMin = "1"))
	int32 RequiredLevel = 1;

	/** Optional legacy overlap travel. Interact is the default for new portals. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bTravelOnOverlap = false;

	/** Assign a Widget Blueprint for an interaction popup. When set, overlap never travels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Interaction")
	TSubclassOf<UUserWidget> PopupWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Interaction", meta = (ClampMin = "0.0"))
	float InteractionRange = 400.0f;

	UFUNCTION(BlueprintPure, Category = "Portal|Interaction")
	bool CanInteract(const APawn* Player) const;

	/** Server: validates and travels. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Portal")
	bool UsePortal(AAPPlayerState* Player);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal") TObjectPtr<UBoxComponent> TriggerBox;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
