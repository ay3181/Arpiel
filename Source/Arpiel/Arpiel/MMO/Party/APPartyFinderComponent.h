// Player controller component: client side of the party finder board (requests + cached results).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "APPartyFinderComponent.generated.h"

class AAPPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnPartyListingsUpdated, const TArray<FAPPartyListing>&, Listings);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnPartyApplicantsUpdated, const TArray<FAPPartyApplicant>&, Applicants);

UCLASS(ClassGroup = (MMO), meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPPartyFinderComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAPPartyFinderComponent();

	UFUNCTION(BlueprintCallable, Category = "Party Finder") void RequestListings();
	/** Solo or party leader. DungeonId None = any content. Posting again updates your listing. */
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void CreateListing(const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel, int32 MaxMembers = 0);
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void CreatePrivateParty(const FString& Title, int32 MaxMembers);
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void RemoveMyListing();
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void Apply(int32 ListingId);
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void CancelApplication(int32 ListingId);
	/** Leader: accept (joins your party) or decline an applicant. */
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void RespondToApplicant(const FString& ApplicantName, bool bAccept);

	UFUNCTION(BlueprintPure, Category = "Party Finder") TArray<FAPPartyListing> GetListings() const { return Listings; }
	UFUNCTION(BlueprintPure, Category = "Party Finder") TArray<FAPPartyApplicant> GetApplicants() const { return Applicants; }

	UPROPERTY(BlueprintAssignable, Category = "Party Finder") FAPOnPartyListingsUpdated OnListingsUpdated;
	/** Leader: someone applied / an application was handled. */
	UPROPERTY(BlueprintAssignable, Category = "Party Finder") FAPOnPartyApplicantsUpdated OnApplicantsUpdated;

	UFUNCTION(Client, Reliable) void ClientReceiveListings(const TArray<FAPPartyListing>& InListings);
	UFUNCTION(Client, Reliable) void ClientReceiveApplicants(const TArray<FAPPartyApplicant>& InApplicants);

private:
	UFUNCTION(Server, Reliable) void ServerRequestListings();
	UFUNCTION(Server, Reliable) void ServerCreateListing(const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel, int32 MaxMembers);
	UFUNCTION(Server, Reliable) void ServerCreatePrivateParty(const FString& Title, int32 MaxMembers);
	UFUNCTION(Server, Reliable) void ServerRemoveMyListing();
	UFUNCTION(Server, Reliable) void ServerApply(int32 ListingId);
	UFUNCTION(Server, Reliable) void ServerCancelApplication(int32 ListingId);
	UFUNCTION(Server, Reliable) void ServerRespondToApplicant(const FString& ApplicantName, bool bAccept);

	AAPPlayerState* GetOwnerPlayerState() const;
	class UAPPartyFinderSubsystem* GetFinder() const;
	/** Server: sends the board (and, for leaders, their applicants) back to this client. */
	void SendBoard();

	TArray<FAPPartyListing> Listings;
	TArray<FAPPartyApplicant> Applicants;
};
