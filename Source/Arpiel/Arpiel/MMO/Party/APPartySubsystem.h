// Server-side party registry. Lives on the GameInstance so parties survive server travel (town <-> dungeon);
// membership is keyed by account id and mirrored into AAPPlayerState::PartyId for replication.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "APPartySubsystem.generated.h"

class AAPPlayerState;
class AEnemyBase;

USTRUCT()
struct FAPPartyMemberRecord
{
	GENERATED_BODY()
	UPROPERTY() FString AccountId;
	UPROPERTY() FString DisplayName;
	double OfflineSince = 0.0; // 0 = online
};

USTRUCT()
struct FAPPartyRecord
{
	GENERATED_BODY()
	UPROPERTY() int32 PartyId = 0;
	UPROPERTY() FString LeaderAccountId;
	UPROPERTY() FString Title;
	UPROPERTY() int32 MaxMembers = 0;
	UPROPERTY() TArray<FAPPartyMemberRecord> Members;
};

UCLASS()
class ARPIEL_API UAPPartySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Creates a party with its leader as the first member, or updates a party already led by them. */
	bool CreateParty(AAPPlayerState* Leader, const FString& Title, int32 MaxMembers, FString& OutError);
	/** Leader invites Invitee: creates the party on first accept. Returns false with a reason. */
	bool AddToParty(AAPPlayerState* Leader, AAPPlayerState* Invitee, FString& OutError);
	void LeaveParty(AAPPlayerState* Player);
	bool KickFromParty(AAPPlayerState* Leader, const FString& TargetName, FString& OutError);
	bool PromoteLeader(AAPPlayerState* Leader, const FString& TargetName, FString& OutError);

	/** Login: re-attaches the player to the party they were in (server travel, short disconnects). */
	void HandlePlayerLogin(AAPPlayerState* Player);
	/** Logout: member stays for a grace period so a reconnect / map change keeps the party. */
	void HandlePlayerLogout(AAPPlayerState* Player);

	const FAPPartyRecord* FindParty(int32 PartyId) const;

	/**
	 * Splits a kill's EXP (with the party bonus) and gold between the killer's party members near Location.
	 * Solo players simply receive everything. Also forwards the kill to every rewarded member's quest log.
	 */
	void DistributeKillRewards(AAPPlayerState* Killer, AEnemyBase* Enemy, const FVector& Location, int32 Experience, int32 Gold, float UltimateGauge);

	/** Seconds an offline member keeps their party slot. */
	static constexpr double OfflineGraceSeconds = 300.0;

private:
	FAPPartyRecord* FindPartyMutable(int32 PartyId);
	FAPPartyRecord* FindPartyOfAccount(const FString& AccountId);
	void PurgeOfflineMembers();
	void RemoveAccount(const FString& AccountId, bool bNotify);
	/** Pushes PartyId / leader flags to every online member's PlayerState. */
	void SyncPartyToPlayers(const FAPPartyRecord& Party);
	void DisbandIfTooSmall(int32 PartyId);
	void NotifyParty(const FAPPartyRecord& Party, const FString& Text);
	AAPPlayerState* FindOnlinePlayer(const FString& AccountId) const;
	UWorld* GetCurrentWorld() const;

	UPROPERTY() TArray<FAPPartyRecord> Parties;
	int32 NextPartyId = 1;
};
