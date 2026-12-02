#pragma once

#include "Arpiel/MMO/World/APZonePortal.h"
#include "APTownBus.generated.h"

class UAPTownMapWidget;

/**
 * A bus stop. Interacting with it (Z / right click) unlocks the stop for this account - the first visit has to be
 * on foot - and opens the town map, which warps to any other unlocked stop.
 * StopId must be a row name of Project Settings > Arpiel MMO > Town Stop Table.
 */
UCLASS(Blueprintable)
class ARPIEL_API AAPTownBus : public AAPZonePortal
{
	GENERATED_BODY()

public:
	AAPTownBus();

	/** Row name in the town stop table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town Bus")
	FName StopId;

	/** Optional map window for this bus (child of UAPTownMapWidget). Empty = BP_PlayerController's Town Map Widget Class. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town Bus")
	TSubclassOf<UAPTownMapWidget> TownMapWidgetClass;

	/** Where arriving players are placed, relative to the bus (local space). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town Bus", meta = (MakeEditWidget = "true"))
	FVector ArrivalOffset = FVector(200.0f, 0.0f, 0.0f);

	/** Maximum distance from this stop that still counts as its region for following a friend. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town Bus", meta = (ClampMin = "0.0"))
	float RegionRadius = 5000.0f;

	UFUNCTION(BlueprintPure, Category = "Town Bus")
	FTransform GetArrivalTransform() const;

	/** Bus with StopId in the current world (null when that stop lives on another map). */
	static AAPTownBus* FindBusInWorld(const UObject* WorldContextObject, FName InStopId);
};
