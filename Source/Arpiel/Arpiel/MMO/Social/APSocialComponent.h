// Party / guild / friend requests, block list and invite popups for one player. Lives on AAPPlayerController.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/MMO/Persistence/APSaveTypes.h"
#include "Arpiel/MMO/Social/APSocialTypes.h"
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
	/** "2026.11.27" */
	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString JoinedDate;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 Contribution = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") FDataTableRowHandle CharacterRow;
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
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnSocialStateUpdated, const FAPSocialSnapshot&, Snapshot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAPOnFriendRequestReceived, const FString&, FromName, const FString&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnGuildListReceived, const TArray<FAPGuildListEntry>&, Guilds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FAPOnGuildNameChecked, const FString&, GuildName, bool, bAvailable, const FString&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAPOnGuildInfoReceived, const FAPGuildInfo&, Info, const TArray<FAPPlayerRowData>&, Members);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnGuildRankingReceived, const TArray<FAPPlayerRowData>&, Ranking);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAPOnGuildApplicationReceived, const FString&, ApplicantName, int32, ApplicantLevel);

UCLASS(ClassGroup = (MMO), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPSocialComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAPSocialComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ---------------------------------------------------------------- Party
	UFUNCTION(BlueprintCallable, Category = "Social|Party") void InviteToParty(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Party") void LeaveParty();
	UFUNCTION(BlueprintCallable, Category = "Social|Party") void KickFromParty(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Party") void PromotePartyLeader(const FString& TargetName);
	/** Party members visible in this world (leader first). Works on the client from replicated PlayerStates. */
	UFUNCTION(BlueprintPure, Category = "Social|Party") TArray<AAPPlayerState*> GetPartyMembers() const;

	// ---------------------------------------------------------------- Guild
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void CreateGuild(const FString& GuildName);
	/** Guild creation tab: name + join policy (instant / approval). */
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void CreateGuildWithPolicy(const FString& GuildName, EAPGuildJoinPolicy JoinPolicy);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void InviteToGuild(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void LeaveGuild();
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void KickFromGuild(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void ChangeGuildRank(const FString& TargetName, bool bPromote);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void SetGuildNotice(const FString& Notice);
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void SetGuildJoinPolicy(EAPGuildJoinPolicy JoinPolicy);
	/** Asks the server for the full roster (offline members included). Answer: OnGuildRosterReceived + OnGuildInfoReceived. */
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void RequestGuildRoster();
	/** Guild list tab. Answer: OnGuildListReceived. */
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void RequestGuildList();
	/** "중복 확인" button. Answer: OnGuildNameChecked. */
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void CheckGuildName(const FString& GuildName);
	/** Joins right away (instant guilds) or sends an application (approval guilds). */
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void ApplyToGuild(const FString& GuildName);
	/** Master / officer: answer the application shown by OnGuildApplicationReceived. */
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void RespondToGuildApplication(const FString& ApplicantName, bool bAccept);
	/** Contribution ranking (refreshed once per day on the server). Answer: OnGuildRankingReceived. */
	UFUNCTION(BlueprintCallable, Category = "Social|Guild") void RequestGuildRanking();

	// ---------------------------------------------------------------- Friends
	/** Legacy: now sends a friend request without a comment. */
	UFUNCTION(BlueprintCallable, Category = "Social|Friends") void AddFriend(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Friends") void RemoveFriend(const FString& TargetName);
	/** Friend list with online state (computed locally from the replicated list + players in this world). */
	UFUNCTION(BlueprintPure, Category = "Social|Friends") TArray<FAPFriendEntry> GetFriendEntries() const;
	/** "친구 신청" (the target may be offline; the name may be typed without the space: "니지사키치카야"). */
	UFUNCTION(BlueprintCallable, Category = "Social|Friends") void SendFriendRequest(const FString& TargetName, const FString& Message);
	UFUNCTION(BlueprintCallable, Category = "Social|Friends") void CancelFriendRequest(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Friends") void RespondToFriendRequest(const FString& FromName, bool bAccept);
	/** Moves next to an online friend (same channel). Fails in dungeons or when the friend's area is still locked. */
	UFUNCTION(BlueprintCallable, Category = "Social|Friends") void FollowFriend(const FString& FriendName);
	/** Asks for friends / requests / block list / bus stops. Answer: OnSocialStateUpdated. */
	UFUNCTION(BlueprintCallable, Category = "Social") void RequestSocialState();
	/** Last snapshot received from the server. */
	UFUNCTION(BlueprintPure, Category = "Social") FAPSocialSnapshot GetSocialState() const { return SocialState; }
	const FAPSocialSnapshot& GetSocialStateRef() const { return SocialState; }
	UFUNCTION(BlueprintPure, Category = "Social|Friends") bool IsFriend(const FString& Name) const;

	// ---------------------------------------------------------------- Block
	UFUNCTION(BlueprintCallable, Category = "Social|Block") void BlockPlayer(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "Social|Block") void UnblockPlayer(const FString& TargetName);
	/** Client copy of the block list (chat from blocked players is hidden). */
	UFUNCTION(BlueprintPure, Category = "Social|Block") bool IsBlocked(const FString& Name) const;

	// ---------------------------------------------------------------- Invites (party / guild / trade)
	/** Answers the pending invite shown by OnInviteReceived. */
	UFUNCTION(BlueprintCallable, Category = "Social|Invite") void RespondToInvite(bool bAccept);
	UFUNCTION(BlueprintPure, Category = "Social|Invite") EAPInviteType GetPendingInviteType() const { return ClientPendingInvite; }

	UPROPERTY(BlueprintAssignable, Category = "Social|Invite") FAPOnInviteReceived OnInviteReceived;
	UPROPERTY(BlueprintAssignable, Category = "Social|Guild") FAPOnGuildRosterReceived OnGuildRosterReceived;
	UPROPERTY(BlueprintAssignable, Category = "Social|Guild") FAPOnGuildInfoReceived OnGuildInfoReceived;
	UPROPERTY(BlueprintAssignable, Category = "Social|Guild") FAPOnGuildListReceived OnGuildListReceived;
	UPROPERTY(BlueprintAssignable, Category = "Social|Guild") FAPOnGuildNameChecked OnGuildNameChecked;
	UPROPERTY(BlueprintAssignable, Category = "Social|Guild") FAPOnGuildRankingReceived OnGuildRankingReceived;
	/** Master / officer in town: someone applied to the guild (popup with accept / decline). */
	UPROPERTY(BlueprintAssignable, Category = "Social|Guild") FAPOnGuildApplicationReceived OnGuildApplicationReceived;
	UPROPERTY(BlueprintAssignable, Category = "Social") FAPOnSocialStateUpdated OnSocialStateUpdated;
	UPROPERTY(BlueprintAssignable, Category = "Social|Friends") FAPOnFriendRequestReceived OnFriendRequestReceived;

	/** Server: stores an invite for this player and shows the popup on their client. */
	bool ReceiveInvite(EAPInviteType Type, AAPPlayerState* Inviter, const FString& Context);

	/** Server -> client (called by UAPSocialDirectorySubsystem). */
	UFUNCTION(Client, Reliable) void ClientReceiveSocialState(const FAPSocialSnapshot& Snapshot);
	UFUNCTION(Client, Reliable) void ClientFriendRequestReceived(const FString& FromName, const FString& Message);

protected:
	UFUNCTION(Server, Reliable) void ServerInviteToParty(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerLeaveParty();
	UFUNCTION(Server, Reliable) void ServerKickFromParty(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerPromotePartyLeader(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerCreateGuild(const FString& GuildName, EAPGuildJoinPolicy JoinPolicy);
	UFUNCTION(Server, Reliable) void ServerInviteToGuild(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerLeaveGuild();
	UFUNCTION(Server, Reliable) void ServerKickFromGuild(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerChangeGuildRank(const FString& TargetName, bool bPromote);
	UFUNCTION(Server, Reliable) void ServerSetGuildNotice(const FString& Notice);
	UFUNCTION(Server, Reliable) void ServerSetGuildJoinPolicy(EAPGuildJoinPolicy JoinPolicy);
	UFUNCTION(Server, Reliable) void ServerRequestGuildRoster();
	UFUNCTION(Server, Reliable) void ServerRequestGuildList();
	UFUNCTION(Server, Reliable) void ServerCheckGuildName(const FString& GuildName);
	UFUNCTION(Server, Reliable) void ServerApplyToGuild(const FString& GuildName);
	UFUNCTION(Server, Reliable) void ServerRequestNextGuildApplication();
	UFUNCTION(Server, Reliable) void ServerRespondToGuildApplication(const FString& ApplicantName, bool bAccept);
	UFUNCTION(Server, Reliable) void ServerRequestGuildRanking();
	UFUNCTION(Server, Reliable) void ServerRemoveFriend(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerSendFriendRequest(const FString& TargetName, const FString& Message);
	UFUNCTION(Server, Reliable) void ServerCancelFriendRequest(const FString& TargetName);
	UFUNCTION(Server, Reliable) void ServerRespondToFriendRequest(const FString& FromName, bool bAccept);
	UFUNCTION(Server, Reliable) void ServerFollowFriend(const FString& FriendName);
	UFUNCTION(Server, Reliable) void ServerRequestSocialState();
	UFUNCTION(Server, Reliable) void ServerSetBlocked(const FString& TargetName, bool bBlock);
	UFUNCTION(Server, Reliable) void ServerRespondToInvite(bool bAccept);

	UFUNCTION(Client, Reliable) void ClientReceiveInvite(EAPInviteType Type, const FString& InviterName, const FString& Context);
	UFUNCTION(Client, Reliable) void ClientReceiveGuildRoster(const FString& Notice, const TArray<FAPGuildRosterEntry>& Roster);
	UFUNCTION(Client, Reliable) void ClientReceiveGuildInfo(const FAPGuildInfo& Info, const TArray<FAPPlayerRowData>& Members);
	UFUNCTION(Client, Reliable) void ClientReceiveGuildList(const TArray<FAPGuildListEntry>& Guilds);
	UFUNCTION(Client, Reliable) void ClientGuildNameChecked(const FString& GuildName, bool bAvailable, const FString& Message);
	UFUNCTION(Client, Reliable) void ClientReceiveGuildRanking(const TArray<FAPPlayerRowData>& Ranking);
	UFUNCTION(Client, Reliable) void ClientReceiveGuildApplication(const FString& ApplicantName, int32 ApplicantLevel, bool bHasApplication);

private:
	bool HasOwnerAuthority() const;
	APlayerController* GetOwningController() const;
	AAPPlayerState* GetOwningPlayerState() const;
	void Notify(const FString& Text) const;
	/** Local client: officers in town ask the server for waiting guild applications every few seconds. */
	void PollGuildApplications();

	/** Server-side pending invite. */
	EAPInviteType PendingInviteType = EAPInviteType::None;
	TWeakObjectPtr<AAPPlayerState> PendingInviter;
	double PendingInviteExpireTime = 0.0;

	/** Client-side copy for the UI. */
	EAPInviteType ClientPendingInvite = EAPInviteType::None;
	UPROPERTY(Transient) FAPSocialSnapshot SocialState;
	/** Client: an application popup is open (polling pauses). */
	bool bGuildApplicationShown = false;
	bool bGuildApplicationRequestInFlight = false;
	bool bInitialSocialStateRequested = false;
	FTimerHandle GuildApplicationPollHandle;
};
