// Party finder board (server). A solo player or a party leader posts a listing (title, dungeon, difficulty,
// minimum level); other players apply; the leader accepts (-> joins the party) or declines.
// Listings disappear when the leader logs out, stops being leader, the party is full, or it is removed.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "APPartyFinderSubsystem.generated.h"

class AAPPlayerState;

struct FAPPartyFinderEntry
{
	int32 ListingId = 0;
	FString LeaderAccountId;
	FName DungeonId;
	int32 Difficulty = 0;
	FString Title;
	int32 MinLevel = 1;
	/** Leader's chosen party size (0 = Project Settings MaxPartySize). */
	int32 MaxMembers = 0;
	TArray<FString> ApplicantAccountIds;
};

UCLASS()
class ARPIEL_API UAPPartyFinderSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** MaxMembers 0 = Project Settings MaxPartySize (always clamped to it). */
	bool CreateListing(AAPPlayerState* Leader, const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel, FString& OutError, int32 MaxMembers = 0);
	void RemoveListingOf(AAPPlayerState* Leader, bool bNotify);
	TArray<FAPPartyListing> GetListingsFor(const AAPPlayerState* Viewer);
	bool Apply(AAPPlayerState* Applicant, int32 ListingId, FString& OutError);
	void CancelApplication(AAPPlayerState* Applicant, int32 ListingId);
	TArray<FAPPartyApplicant> GetApplicantsOf(const AAPPlayerState* Leader);
	bool RespondToApplicant(AAPPlayerState* Leader, const FString& ApplicantName, bool bAccept, FString& OutError);
	void HandleLogout(AAPPlayerState* Player);

private:
	/** Drops listings that are no longer valid (leader gone / not leader / party full) and stale applicants. */
	void Cleanup();
	FAPPartyFinderEntry* FindListingOf(const AAPPlayerState* Leader);
	AAPPlayerState* FindPlayerByAccount(const FString& AccountId) const;
	int32 GetMaxMembers(const FAPPartyFinderEntry& Entry) const;
	int32 GetMemberCount(const AAPPlayerState* Leader) const;
	/** Sends the leader's current applicant list to their client. */
	void PushApplicants(AAPPlayerState* Leader);

	TArray<FAPPartyFinderEntry> Listings;
	int32 NextListingId = 1;
};
