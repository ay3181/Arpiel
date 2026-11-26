// Portal / dungeon entrance. Server decides how the player travels (see AAPGameMode::TravelPlayerToZone).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "APZonePortal.generated.h"

class UBoxComponent;
class AAPPlayerState;

UCLASS(Blueprintable)
class ARPIEL_API AAPZonePortal : public AActor
{
	GENERATED_BODY()

public:
	AAPZonePortal();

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

	/** Travel automatically when a player walks in (false = interact only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bTravelOnOverlap = true;

	/** Server: validates and travels. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Portal")
	bool UsePortal(AAPPlayerState* Player);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal") TObjectPtr<UBoxComponent> TriggerBox;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
