// Server-side persistent guild registry (saved to the guild SaveGame slot on every change).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Arpiel/MMO/Persistence/APSaveTypes.h"
#include "Arpiel/MMO/Social/APSocialTypes.h"
#include "APGuildSubsystem.generated.h"

class AAPPlayerState;

UCLASS()
class ARPIEL_API UAPGuildSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	bool CreateGuild(AAPPlayerState* Founder, const FString& GuildName, FString& OutError, EAPGuildJoinPolicy JoinPolicy = EAPGuildJoinPolicy::Instant);
	bool AddMember(AAPPlayerState* Inviter, AAPPlayerState* Invitee, FString& OutError);
	bool CanInvite(const AAPPlayerState* Inviter, FString& OutError) const;
	void LeaveGuild(AAPPlayerState* Player);
	bool KickMember(AAPPlayerState* Officer, const FString& TargetName, FString& OutError);
	bool ChangeRank(AAPPlayerState* Master, const FString& TargetName, bool bPromote, FString& OutError);
	bool SetNotice(AAPPlayerState* Officer, const FString& Notice, FString& OutError);

	/** Login: applies the stored guild/rank to the PlayerState. */
	void HandlePlayerLogin(AAPPlayerState* Player);

	/** Logout: remembers level / character for the offline roster. */
	void HandlePlayerLogout(AAPPlayerState* Player);

	const FAPGuildRecord* FindGuild(const FString& GuildName) const;
	const FAPGuildRecord* FindGuildOfAccount(const FString& AccountId) const;

	// ---------------------------------------------------------------- Guild list / creation
	/** "중복 확인": true when the name can be used. OutMessage explains the result either way. */
	bool CheckGuildName(const FString& GuildName, FString& OutMessage);
	TArray<FAPGuildListEntry> GetGuildList(const AAPPlayerState* Viewer);
	FAPGuildInfo GetGuildInfo(const AAPPlayerState* Viewer);
	bool SetJoinPolicy(AAPPlayerState* Master, EAPGuildJoinPolicy JoinPolicy, FString& OutError);
	int32 GetMaxMembers(const FAPGuildRecord& Guild) const;

	// ---------------------------------------------------------------- Applications (approval-only guilds)
	/** Instant-join guilds add the player right away (bOutJoined); approval guilds store the application. */
	bool ApplyToGuild(AAPPlayerState* Applicant, const FString& GuildName, bool& bOutJoined, FString& OutError);
	/** Oldest waiting application of the officer's guild (master / officers only). */
	bool GetNextApplication(const AAPPlayerState* Officer, FAPGuildApplicationRecord& OutApplication);
	/** Accept also works while the applicant is offline (they get the guild on their next login). */
	bool RespondToApplication(AAPPlayerState* Officer, const FString& ApplicantName, bool bAccept, FString& OutError);

	// ---------------------------------------------------------------- Contribution
	/** Server: adds guild contribution for Player (also guild experience). Hook this to dungeon clears, donations ... */
	UFUNCTION(BlueprintCallable, Category = "Guild")
	void AddContribution(AAPPlayerState* Player, int32 Amount);
	/** Ranking frozen once per game day (Project Settings > Arpiel MMO > Daily Reset Hour, default midnight). */
	TArray<FAPPlayerRowData> GetContributionRanking(const FString& GuildName);
	/** Roster rows with join date / contribution. */
	TArray<FAPPlayerRowData> GetMemberRows(const FString& GuildName) const;

private:
	FAPGuildRecord* FindGuildMutable(const FString& GuildName);
	FAPGuildRecord* FindGuildOfAccountMutable(const FString& AccountId);
	/** Adds Player as a member of Guild (record + PlayerState) and notifies the guild. */
	void AddMemberRecord(FAPGuildRecord& Guild, AAPPlayerState* Player, EAPGuildRank Rank);
	AAPPlayerState* FindOnlinePlayer(const FString& AccountId) const;
	void RemoveApplicationsOf(const FString& AccountId);
	void Save();
	void Load();
	void SyncGuildToOnlinePlayers(const FAPGuildRecord& Guild);
	void NotifyGuild(const FAPGuildRecord& Guild, const FString& Text) const;
	UWorld* GetCurrentWorld() const;

	UPROPERTY() TArray<FAPGuildRecord> Guilds;
	bool bLoaded = false;
};
