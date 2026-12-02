// Guild window (tabs: 길드 리스트 / 길드 생성 / 내 길드) and friends window (tabs: 친구 / 친구 신청·요청).
// Every widget below is optional (BindWidgetOptional) - name them exactly like the C++ members.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Arpiel/MMO/Social/APSocialTypes.h"
#include "Types/SlateEnums.h"
#include "APGuildWidget.generated.h"

class UButton;
class UCheckBox;
class UEditableTextBox;
class UPanelWidget;
class UTextBlock;
class UWidget;
class UWidgetSwitcher;
class UAPPlayerRowWidget;
class UAPGuildListEntryWidget;

UENUM(BlueprintType)
enum class EAPGuildTab : uint8
{
	GuildList   UMETA(DisplayName = "길드 리스트"),
	CreateGuild UMETA(DisplayName = "길드 생성"),
	MyGuild     UMETA(DisplayName = "내 길드")
};

UENUM(BlueprintType)
enum class EAPFriendsTab : uint8
{
	Friends  UMETA(DisplayName = "친구"),
	Requests UMETA(DisplayName = "친구 신청 / 요청")
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPGuildWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Guild") void RefreshRoster();
	UFUNCTION(BlueprintCallable, Category = "Guild") void CreateGuild(const FString& GuildName);
	UFUNCTION(BlueprintCallable, Category = "Guild") void InviteByName(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Guild") void LeaveGuild();
	UFUNCTION(BlueprintCallable, Category = "Guild") void Kick(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Guild") void Promote(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Guild") void Demote(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Guild") void SetNotice(const FString& Notice);
	UFUNCTION(BlueprintPure, Category = "Guild") FText GetRankText(EAPGuildRank Rank) const;

	// ---- tabs
	UFUNCTION(BlueprintCallable, Category = "Guild") void SetTab(EAPGuildTab NewTab);
	UFUNCTION(BlueprintPure, Category = "Guild") EAPGuildTab GetTab() const { return Tab; }

	// ---- guild list tab
	UFUNCTION(BlueprintCallable, Category = "Guild") void RefreshGuildList();
	UFUNCTION(BlueprintCallable, Category = "Guild") void ApplyToGuild(const FString& GuildName);

	// ---- create tab
	/** "중복 확인" with the text of CreateNameInput. */
	UFUNCTION(BlueprintCallable, Category = "Guild") void CheckGuildName();
	UFUNCTION(BlueprintCallable, Category = "Guild") void SetCreateJoinPolicy(EAPGuildJoinPolicy NewPolicy);
	UFUNCTION(BlueprintPure, Category = "Guild") EAPGuildJoinPolicy GetCreateJoinPolicy() const { return CreateJoinPolicy; }
	/** "생성": needs a successful name check for the current text. */
	UFUNCTION(BlueprintCallable, Category = "Guild") void CreateGuildFromInput();

	// ---- my guild tab
	UFUNCTION(BlueprintCallable, Category = "Guild") void RefreshRanking();
	/** Master only: instant / approval join. */
	UFUNCTION(BlueprintCallable, Category = "Guild") void SetGuildJoinPolicy(EAPGuildJoinPolicy NewPolicy);
	UFUNCTION(BlueprintPure, Category = "Guild") FAPGuildInfo GetGuildInfo() const { return GuildInfo; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Guild") void OnRosterReceived(const FString& Notice, const TArray<FAPGuildRosterEntry>& Roster);
	UFUNCTION(BlueprintImplementableEvent, Category = "Guild") void OnGuildInfoUpdated(const FAPGuildInfo& Info, const TArray<FAPPlayerRowData>& Members);
	UFUNCTION(BlueprintImplementableEvent, Category = "Guild") void OnGuildListUpdated(const TArray<FAPGuildListEntry>& Guilds);
	UFUNCTION(BlueprintImplementableEvent, Category = "Guild") void OnGuildNameCheckResult(const FString& GuildName, bool bAvailable, const FString& Message);
	UFUNCTION(BlueprintImplementableEvent, Category = "Guild") void OnRankingUpdated(const TArray<FAPPlayerRowData>& Ranking);
	UFUNCTION(BlueprintImplementableEvent, Category = "Guild") void OnTabChanged(EAPGuildTab NewTab);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Children in tab order: 0 = guild list, 1 = create, 2 = my guild. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> TabSwitcher;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> GuildListTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CreateTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> MyGuildTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;

	// guild list
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> GuildListPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> GuildListRefreshButton;

	// create
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> CreateNameInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CheckNameButton;
	/** Result of the name check ("사용할 수 있는 길드 이름입니다."). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameCheckText;
	/** Radio pair: exactly one of them is checked. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UCheckBox> InstantJoinCheckBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UCheckBox> ApprovalJoinCheckBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CreateButton;
	/** "닫기" on the create tab. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CreateCloseButton;
	/** "창설 비용 1,000 골드" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CreateCostText;

	// my guild
	/** "길드에 가입해보세요!" - visible when the player has no guild. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> NoGuildPanel;
	/** Everything else of the my-guild tab (collapsed when the player has no guild). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> MyGuildPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GuildNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GuildLevelText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GuildExperienceText;
	/** "12/50" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MemberCountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NoticeText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> JoinPolicyText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> MemberListPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> RankingListPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RankingRefreshButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> LeaveButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guild") TSubclassOf<UAPGuildListEntryWidget> GuildListEntryClass;
	/** Member row: online bust, weapon icon, level, name, join date, contribution. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guild") TSubclassOf<UAPPlayerRowWidget> MemberRowClass;
	/** Ranking row: ranking, name, contribution. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guild") TSubclassOf<UAPPlayerRowWidget> RankingRowClass;
	/** Tab shown on open. Players without a guild always start on the guild list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guild") EAPGuildTab DefaultTab = EAPGuildTab::MyGuild;

private:
	UAPSocialComponent* GetSocial() const;
	void RefreshCreateButton();
	UFUNCTION() void HandleRoster(const FString& Notice, const TArray<FAPGuildRosterEntry>& Roster) { OnRosterReceived(Notice, Roster); }
	UFUNCTION() void HandleGuildInfo(const FAPGuildInfo& Info, const TArray<FAPPlayerRowData>& Members);
	UFUNCTION() void HandleGuildList(const TArray<FAPGuildListEntry>& Guilds);
	UFUNCTION() void HandleNameChecked(const FString& GuildName, bool bAvailable, const FString& Message);
	UFUNCTION() void HandleRanking(const TArray<FAPPlayerRowData>& Ranking);
	UFUNCTION() void HandleNameInputChanged(const FText& Text);
	UFUNCTION() void HandleInstantChecked(bool bIsChecked);
	UFUNCTION() void HandleApprovalChecked(bool bIsChecked);
	UFUNCTION() void HandleListTab() { SetTab(EAPGuildTab::GuildList); }
	UFUNCTION() void HandleCreateTab() { SetTab(EAPGuildTab::CreateGuild); }
	UFUNCTION() void HandleMyGuildTab() { SetTab(EAPGuildTab::MyGuild); }
	UFUNCTION() void HandleCheckName() { CheckGuildName(); }
	UFUNCTION() void HandleCreate() { CreateGuildFromInput(); }
	UFUNCTION() void HandleClose() { CloseWindow(); }
	UFUNCTION() void HandleListRefresh() { RefreshGuildList(); }
	UFUNCTION() void HandleRankingRefresh() { RefreshRanking(); }
	UFUNCTION() void HandleLeave() { LeaveGuild(); }

	EAPGuildTab Tab = EAPGuildTab::MyGuild;
	EAPGuildJoinPolicy CreateJoinPolicy = EAPGuildJoinPolicy::Instant;
	FAPGuildInfo GuildInfo;
	/** Name that passed the last duplicate check (empty = none). */
	FString CheckedName;
	bool bReceivedInfo = false;
};

/** One row of the guild list tab: name / master / level / members + apply button. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPGuildListEntryWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Guild") void SetEntry(const FAPGuildListEntry& InEntry);
	UFUNCTION(BlueprintPure, Category = "Guild") FAPGuildListEntry GetEntry() const { return Entry; }
	/** "가입 신청" - instant guilds join right away. */
	UFUNCTION(BlueprintCallable, Category = "Guild") void Apply();

	UFUNCTION(BlueprintImplementableEvent, Category = "Guild") void OnEntrySet(const FAPGuildListEntry& InEntry);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GuildNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MasterNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LevelText;
	/** "현재 인원/최대 인원" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MemberCountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> JoinPolicyText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ApplyButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ApplyButtonText;

private:
	UFUNCTION() void HandleApply() { Apply(); }
	FAPGuildListEntry Entry;
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPFriendsWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Opens the friend request popup for Name (same as the "요청" button). */
	UFUNCTION(BlueprintCallable, Category = "Friends") void AddFriend(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Friends") void RemoveFriend(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Friends") void InviteToParty(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Friends") void Whisper(const FString& Name, const FString& Message);
	UFUNCTION(BlueprintPure, Category = "Friends") TArray<FAPFriendEntry> GetEntries() const;

	UFUNCTION(BlueprintCallable, Category = "Friends") void SetTab(EAPFriendsTab NewTab);
	UFUNCTION(BlueprintPure, Category = "Friends") EAPFriendsTab GetTab() const { return Tab; }
	/** Requests tab: 0 = 친구 신청 (sent), 1 = 받은 친구 요청. */
	UFUNCTION(BlueprintCallable, Category = "Friends") void SetRequestPage(int32 PageIndex);
	/** Asks the server for the latest friends / requests (also every AutoRefreshSeconds while open). */
	UFUNCTION(BlueprintCallable, Category = "Friends") void RefreshFromServer();
	/** "닉네임 검색" + "요청": opens the send popup with the typed name ("성이름" without the space works). */
	UFUNCTION(BlueprintCallable, Category = "Friends") void RequestFromSearch();

	/** Fired when the list or someone's online state changed. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Friends") void OnFriendsRefreshed(const TArray<FAPFriendEntry>& Entries);
	UFUNCTION(BlueprintImplementableEvent, Category = "Friends") void OnSocialStateRefreshed(const FAPSocialSnapshot& Snapshot);
	UFUNCTION(BlueprintImplementableEvent, Category = "Friends") void OnTabChanged(EAPFriendsTab NewTab);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Children: 0 = friends, 1 = requests. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> TabSwitcher;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> FriendsTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RequestsTabButton;
	/** Requests tab children: 0 = sent list, 1 = received list. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> RequestSwitcher;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SentTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ReceivedTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> FriendListPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> SentRequestPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> ReceivedRequestPanel;
	/** "3/50" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> FriendCountText;
	/** Badge with the number of received requests. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ReceivedCountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> SearchInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RequestButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Friends") TSubclassOf<UAPPlayerRowWidget> FriendRowClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Friends") TSubclassOf<UAPPlayerRowWidget> SentRequestRowClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Friends") TSubclassOf<UAPPlayerRowWidget> ReceivedRequestRowClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Friends", meta = (ClampMin = "0.0")) float AutoRefreshSeconds = 3.0f;

private:
	UAPSocialComponent* GetSocial() const;
	UFUNCTION() void HandleSocialState(const FAPSocialSnapshot& Snapshot);
	UFUNCTION() void HandleSearchCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION() void HandleFriendsTab() { SetTab(EAPFriendsTab::Friends); }
	UFUNCTION() void HandleRequestsTab() { SetTab(EAPFriendsTab::Requests); }
	UFUNCTION() void HandleSentTab() { SetRequestPage(0); }
	UFUNCTION() void HandleReceivedTab() { SetRequestPage(1); }
	UFUNCTION() void HandleRequest() { RequestFromSearch(); }
	UFUNCTION() void HandleClose() { CloseWindow(); }

	EAPFriendsTab Tab = EAPFriendsTab::Friends;
	FString LastSignature;
	float RefreshElapsed = 0.0f;
};
