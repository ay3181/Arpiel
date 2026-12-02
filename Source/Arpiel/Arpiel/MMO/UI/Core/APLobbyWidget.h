// Title/lobby screen base: login id, host a listen server or join an address.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APLobbyWidget.generated.h"

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPLobbyWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Account id used as the server-side save key. */
	UFUNCTION(BlueprintCallable, Category = "Lobby") void SetAccountId(const FString& AccountId);
	UFUNCTION(BlueprintPure, Category = "Lobby") FString GetAccountId() const;
	UFUNCTION(BlueprintCallable, Category = "Lobby") void SetCharacterName(const FString& FamilyName, const FString& GivenName);
	/** Hosts MapName (town) as a listen server. */
	UFUNCTION(BlueprintCallable, Category = "Lobby") void HostGame(FName MapName);
	/** Joins "ip" or "ip:port". */
	UFUNCTION(BlueprintCallable, Category = "Lobby") void JoinGame(const FString& Address);
	/** Single-player (offline) start. */
	UFUNCTION(BlueprintCallable, Category = "Lobby") void PlayOffline(FName MapName);
};
