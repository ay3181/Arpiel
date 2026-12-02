// Server-side character save/load (SaveGame slots on the server machine).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/MMO/Persistence/APSaveTypes.h"
#include "APPersistenceLibrary.generated.h"

class AAPPlayerState;

UCLASS()
class ARPIEL_API UAPPersistenceLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Safe SaveGame slot name for an account id. */
	static FString MakeSlotName(const FString& AccountId);

	/** Server: writes the player's character to disk. No-op for players without an account id. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "MMO|Persistence")
	static bool SavePlayer(AAPPlayerState* PlayerState);

	/** Server: reads the saved character for AccountId. False when none exists. */
	static bool LoadPlayerData(const FString& AccountId, FAPPlayerSaveData& OutData);

	/** Server: true when a save exists for the account. */
	UFUNCTION(BlueprintPure, Category = "MMO|Persistence")
	static bool HasSave(const FString& AccountId);
};
