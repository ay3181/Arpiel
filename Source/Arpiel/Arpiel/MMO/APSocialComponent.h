// Party / guild / friend requests and invite popups for one player. Lives on AAPPlayerController.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/MMO/APSaveTypes.h"
#include "APSocialComponent.generated.h"

class AAPPlayerState;
class APlayerController;

UENUM(BlueprintType)
enum class EAPInviteType : uint8
{
	None  UMETA(DisplayName = "None"),
	Party UMETA(DisplayName = "Party"),
	Guild UMETA(DisplayName = "Guild"),
	Trade UMETA(DisplayName = "Trade")
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPGuildRosterEntry
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString DisplayName;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") EAPGuildRank Rank = EAPGuildRank::Member;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") bool bOnline = false;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 Level = 0;
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPFriendEntry
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category = "Friends") FString DisplayName;
	UPROPERTY(BlueprintReadOnly, Category = "Friends") bool bOnline = false;
	UPROPERTY(BlueprintReadOnly, Category = "Friends") int32 Level = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FAPOnInviteReceived, EAPInviteType, InviteType, const FString&, InviterName, const FString&, Context);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAPOnGuildRosterReceived, const FString&, Notice, const TArray<FAPGuildRosterEntry>&, Roster);

UCLASS(ClassGroup = (MMO), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPSocialComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAPSocialComponent();

	// ---------------------------------------------------------------- Party
	UFUNCTION(BlueprintCallable, Category = "Social|Party") void InviteToParty(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Party") void LeaveParty();
	UFUNCTION(BlueprintCallable, Category = "Social|Party") void KickFromParty(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Party") void PromotePartyLeader(const FString& TargetName);
	/** Party members visible in this world (leader first). Works on the client from replicated PlayerStates. */
	UFUNCTION(BlueprintPure, Category = "Social|Party") TArray<AAPPlayerState*> GetPartyMembers() const;

	// ---------------------------------------------------------------- Guild
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void CreateGuild(const FString& GuildName);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void InviteToGuild(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void LeaveGuild();
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void KickFromGuild(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void ChangeGuildRank(const FString& TargetName, bool bPromote);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void SetGuildNotice(const FString& Notice);
	/** Asks the server for the full roster (offline members included). Answer: OnGuildRosterReceived. */
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void RequestGuildRoster();

	// ---------------------------------------------------------------- Friends
	UFUNCTION(BlueprintCallable, Category = "Social|Friends") void AddFriend(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Friends") void RemoveFriend(const FString& TargetName);
	/** Friend list with online state (computed locally from the replicated list + players in this world). */
	UFUNCTION(BlueprintPure, Category = "Social|Friends") TArray<FAPFriendEntry> GetFriendEntries() const;

	// ---------------------------------------------------------------- Invites (party / guild / trade)
	/** Answers the pending invite shown by OnInviteReceived. */
	UFUNCTION(BlueprintCallable, Category = "Social|Invite") void RespondToInvite(bool bAccept);
	UFUNCTION(BlueprintPure, Category = "Social|Invite") EAPInviteType GetPendingInviteType() const { return ClientPendingInvite; }

	UPROPERTY(BlueprintAssignable, Category = "Social|Invite") FAPOnInviteReceived OnInviteReceived;
	UPROPERTY(BlueprintAssignable, Category = "Social|Guild") FAPOnGuildRosterReceived OnGuildRosterReceived;

	/** Server: stores an invite for this player and shows the popup on their client. */
	bool ReceiveInvite(EAPInviteType Type, AAPPlayerState* Inviter, const FString& Context);

protected:
	UFUNCTION(Server, Reliable) void ServerInviteToParty(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerLeaveParty();
	UFUNCTION(Server, Reliable) void ServerKickFromParty(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerPromotePartyLeader(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerCreateGuild(const FString& GuildName);
	UFUNCTION(Server, Reliable) void ServerInviteToGuild(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerLeaveGuild();
	UFUNCTION(Server, Reliable) void ServerKickFromGuild(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerChangeGuildRank(const FString& TargetName, bool bPromote);
	UFUNCTION(Server, Reliable) void ServerSetGuildNotice(const FString& Notice);
	UFUNCTION(Server, Reliable) void ServerRequestGuildRoster();
	UFUNCTION(Server, Reliable) void ServerAddFriend(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerRemoveFriend(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerRespondToInvite(bool bAccept);

	UFUNCTION(Client, Reliable) void ClientReceiveInvite(EAPInviteType Type, const FString& InviterName, const FString& Context);
	UFUNCTION(Client, Reliable) void ClientReceiveGuildRoster(const FString& Notice, const TArray<FAPGuildRosterEntry>& Roster);

private:
	bool HasOwnerAuthority() const;
	APlayerController* GetOwningController() const;
	AAPPlayerState* GetOwningPlayerState() const;
	void Notify(const FString& Text) const;

	/** Server-side pending invite. */
	EAPInviteType PendingInviteType = EAPInviteType::None;
	TWeakObjectPtr<AAPPlayerState> PendingInviter;
	double PendingInviteExpireTime = 0.0;

	/** Client-side copy for the UI. */
	EAPInviteType ClientPendingInvite = EAPInviteType::None;
};
