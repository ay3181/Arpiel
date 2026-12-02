// Server-side account directory: last known profile of every character, friend requests, block lists and
// unlocked bus stops. Saved to the "APSocial" SaveGame slot (Project Settings > Arpiel MMO > Social Save Slot Name)
// on every change - replace Load/Save with a database for a real deployment, the records stay the same.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Arpiel/MMO/Social/APSocialTypes.h"
#include "APSocialDirectorySubsystem.generated.h"

class AAPPlayerState;

USTRUCT()
struct ARPIEL_API FAPAccountSocialRecord
{
	GENERATED_BODY()

	UPROPERTY() FString AccountId;
	/** Last known character name / level / class (for offline friends and requests). */
	UPROPERTY() FString CharacterName;
	UPROPERTY() int32 Level = 0;
	UPROPERTY() FDataTableRowHandle CharacterRow;
	UPROPERTY() int32 CombatPower = 0;
	UPROPERTY() int32 FriendCount = 0;
	UPROPERTY() FDateTime LastSeen;
	/** Character names this account blocked. */
	UPROPERTY() TArray<FString> Blocked;
	UPROPERTY() TArray<FName> UnlockedTownStops;
	/** Friend changes made while this account was offline, applied on the next login. */
	UPROPERTY() TArray<FString> PendingFriendAdds;
	UPROPERTY() TArray<FString> PendingFriendRemovals;
};

USTRUCT()
struct ARPIEL_API FAPFriendRequestRecord
{
	GENERATED_BODY()

	UPROPERTY() FString FromAccountId;
	UPROPERTY() FString FromName;
	UPROPERTY() FString ToAccountId;
	UPROPERTY() FString ToName;
	UPROPERTY() FString Message;
	UPROPERTY() FDateTime CreatedAt;
};

UCLASS()
class ARPIEL_API UAPSocialSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() TArray<FAPAccountSocialRecord> Accounts;
	UPROPERTY() TArray<FAPFriendRequestRecord> FriendRequests;
};

UCLASS()
class ARPIEL_API UAPSocialDirectorySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UAPSocialDirectorySubsystem* Get(const UObject* WorldContextObject);

	/** Server: login / logout hooks (AAPGameMode). Login applies offline friend changes and sends the snapshot. */
	void HandlePlayerLogin(AAPPlayerState* Player);
	void HandlePlayerLogout(AAPPlayerState* Player);

	/** Live data for online characters, cached data for offline ones. False when the name is unknown. */
	bool MakeRowData(const FString& CharacterName, FAPPlayerRowData& OutRow) const;
	FAPSocialSnapshot BuildSnapshot(const AAPPlayerState* Player) const;
	/** Sends the snapshot to the player's client (UAPSocialComponent::OnSocialStateUpdated). */
	void PushSnapshot(AAPPlayerState* Player) const;

	// ---------------------------------------------------------------- Friends
	bool SendFriendRequest(AAPPlayerState* From, const FString& TargetName, const FString& Message, FString& OutError);
	bool CancelFriendRequest(AAPPlayerState* From, const FString& TargetName, FString& OutError);
	bool RespondToFriendRequest(AAPPlayerState* To, const FString& FromName, bool bAccept, FString& OutError);
	/** Removes the friendship on both sides (the other side is updated on their next login when offline). */
	bool RemoveFriend(AAPPlayerState* Player, const FString& FriendName, FString& OutError);

	// ---------------------------------------------------------------- Block
	bool SetBlocked(AAPPlayerState* Player, const FString& TargetName, bool bBlock, FString& OutError);
	/** True when AccountId has blocked the character OtherName. */
	bool IsBlocking(const FString& AccountId, const FString& OtherName);

	// ---------------------------------------------------------------- Town bus stops
	/** Returns true when the stop was newly unlocked. */
	bool UnlockTownStop(AAPPlayerState* Player, FName StopId);
	bool IsTownStopUnlocked(const AAPPlayerState* Player, FName StopId);

private:
	void Load();
	void Save();
	UWorld* GetCurrentWorld() const;
	FAPAccountSocialRecord* FindAccount(const FString& AccountId);
	const FAPAccountSocialRecord* FindAccount(const FString& AccountId) const;
	FAPAccountSocialRecord& FindOrAddAccount(const FString& AccountId);
	const FAPAccountSocialRecord* FindAccountByName(const FString& CharacterName) const;
	AAPPlayerState* FindOnlinePlayerByAccount(const FString& AccountId) const;
	void UpdateProfile(AAPPlayerState* Player);
	static bool ContainsName(const TArray<FString>& Names, const FString& Name);
	static void RemoveName(TArray<FString>& Names, const FString& Name);
	/** Friend list helpers that work for online (PlayerState) players. */
	static void AddFriendName(AAPPlayerState* Player, const FString& FriendName);
	static void RemoveFriendName(AAPPlayerState* Player, const FString& FriendName);

	UPROPERTY() TArray<FAPAccountSocialRecord> Accounts;
	UPROPERTY() TArray<FAPFriendRequestRecord> FriendRequests;
	bool bLoaded = false;
};
