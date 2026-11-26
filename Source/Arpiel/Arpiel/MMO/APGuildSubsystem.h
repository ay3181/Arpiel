// Server-side persistent guild registry (saved to the guild SaveGame slot on every change).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Arpiel/MMO/APSaveTypes.h"
#include "APGuildSubsystem.generated.h"

class AAPPlayerState;

UCLASS()
class ARPIEL_API UAPGuildSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	bool CreateGuild(AAPPlayerState* Founder, const FString& GuildName, FString& OutError);
	bool AddMember(AAPPlayerState* Inviter, AAPPlayerState* Invitee, FString& OutError);
	bool CanInvite(const AAPPlayerState* Inviter, FString& OutError) const;
	void LeaveGuild(AAPPlayerState* Player);
	bool KickMember(AAPPlayerState* Officer, const FString& TargetName, FString& OutError);
	bool ChangeRank(AAPPlayerState* Master, const FString& TargetName, bool bPromote, FString& OutError);
	bool SetNotice(AAPPlayerState* Officer, const FString& Notice, FString& OutError);

	/** Login: applies the stored guild/rank to the PlayerState. */
	void HandlePlayerLogin(AAPPlayerState* Player);

	const FAPGuildRecord* FindGuild(const FString& GuildName) const;
	const FAPGuildRecord* FindGuildOfAccount(const FString& AccountId) const;

private:
	FAPGuildRecord* FindGuildMutable(const FString& GuildName);
	void Save();
	void Load();
	void SyncGuildToOnlinePlayers(const FAPGuildRecord& Guild);
	void NotifyGuild(const FAPGuildRecord& Guild, const FString& Text) const;
	UWorld* GetCurrentWorld() const;

	UPROPERTY() TArray<FAPGuildRecord> Guilds;
	bool bLoaded = false;
};
