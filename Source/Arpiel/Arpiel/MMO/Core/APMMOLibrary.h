// Small helpers shared by the MMO systems (player lookup, party queries).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "APMMOLibrary.generated.h"

class AAPPlayerState;
class APlayerController;

UCLASS()
class ARPIEL_API UAPMMOLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Every AAPPlayerState currently in the GameState (works on server and clients). */
	UFUNCTION(BlueprintPure, Category = "MMO", meta = (WorldContext = "WorldContextObject"))
	static TArray<AAPPlayerState*> GetAllPlayers(const UObject* WorldContextObject);

	/** Character names match ignoring case and spaces ("니지사키 치카야" == "니지사키치카야"). */
	UFUNCTION(BlueprintPure, Category = "MMO")
	static bool NamesMatch(const FString& A, const FString& B);

	/** Case-insensitive match on the character's full name (spaces optional), then on APlayerState::PlayerName. */
	UFUNCTION(BlueprintPure, Category = "MMO", meta = (WorldContext = "WorldContextObject"))
	static AAPPlayerState* FindPlayerByName(const UObject* WorldContextObject, const FString& Name);

	/** Members of a party (including offline-free / not loaded members only if they are in this world). */
	UFUNCTION(BlueprintPure, Category = "MMO|Party", meta = (WorldContext = "WorldContextObject"))
	static TArray<AAPPlayerState*> GetPartyMembers(const UObject* WorldContextObject, int32 PartyId);

	/** Party members of Player within Radius of Location (Player included when in range). Radius <= 0 = any distance. */
	static TArray<AAPPlayerState*> GetPartyMembersInRange(AAPPlayerState* Player, const FVector& Location, float Radius);

	/** Online guild members in this world. */
	UFUNCTION(BlueprintPure, Category = "MMO|Guild", meta = (WorldContext = "WorldContextObject"))
	static TArray<AAPPlayerState*> GetOnlineGuildMembers(const UObject* WorldContextObject, const FString& GuildName);

	/** True when a player with this name is in the current world. */
	UFUNCTION(BlueprintPure, Category = "MMO|Friends", meta = (WorldContext = "WorldContextObject"))
	static bool IsPlayerOnline(const UObject* WorldContextObject, const FString& Name);

	/** The PlayerController that owns PlayerState (server: any player, client: only the local one). */
	static APlayerController* GetController(const AAPPlayerState* PlayerState);

	/** URL-option safe encoding (names may contain spaces / Korean). */
	static FString EncodeOption(const FString& Value);
	static FString DecodeOption(const FString& Encoded);

	/** Server: System chat line to the player. */
	static void Notify(const AAPPlayerState* PlayerState, const FString& Text);
	static void Notify(APlayerController* Controller, const FString& Text);
};
