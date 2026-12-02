#include "Arpiel/MMO/World/APTownBus.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AAPTownBus::AAPTownBus()
{
	bTravelOnOverlap = false;
}

FTransform AAPTownBus::GetArrivalTransform() const
{
	const FVector Location = GetActorTransform().TransformPosition(ArrivalOffset);
	return FTransform(GetActorRotation(), Location);
}

AAPTownBus* AAPTownBus::FindBusInWorld(const UObject* WorldContextObject, FName InStopId)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World || InStopId.IsNone()) return nullptr;
	for (TActorIterator<AAPTownBus> It(World); It; ++It)
	{
		if (It->StopId == InStopId) return *It;
	}
	return nullptr;
}
