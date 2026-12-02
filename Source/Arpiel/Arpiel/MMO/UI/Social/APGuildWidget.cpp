#include "Arpiel/MMO/UI/Social/APGuildWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Social/APChatComponent.h"
#include "Arpiel/MMO/UI/Social/APPlayerRowWidget.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableTextBox.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "GameFramework/PlayerController.h"

static UAPSocialComponent* APGetSocialOf(const UUserWidget* Widget)
{
	const APlayerController* PC = Widget ? Widget->GetOwningPlayer() : nullptr;
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

// ================================================================== guild window

UAPSocialComponent* UAPGuildWidget::GetSocial() const { return APGetSocialOf(this); }

void UAPGuildWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (GuildListTabButton) GuildListTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleListTab);
	if (CreateTabButton) CreateTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCreateTab);
	if (MyGuildTabButton) MyGuildTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleMyGuildTab);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	if (CreateCloseButton) CreateCloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	if (GuildListRefreshButton) GuildListRefreshButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleListRefresh);
	if (CheckNameButton) CheckNameButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCheckName);
	if (CreateButton) CreateButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCreate);
	if (RankingRefreshButton) RankingRefreshButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRankingRefresh);
	if (LeaveButton) LeaveButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleLeave);
	if (CreateNameInput) CreateNameInput->OnTextChanged.AddUniqueDynamic(this, &ThisClass::HandleNameInputChanged);
	if (InstantJoinCheckBox) InstantJoinCheckBox->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandleInstantChecked);
	if (ApprovalJoinCheckBox) ApprovalJoinCheckBox->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandleApprovalChecked);
	if (CreateCostText) CreateCostText->SetText(FText::FromString(FString::Printf(TEXT("창설 비용 %s 골드"), *FText::AsNumber(GetDefault<UAPMMOSettings>()->GuildCreationCost).ToString())));
	if (NameCheckText) NameCheckText->SetText(FText::GetEmpty());
	SetCreateJoinPolicy(CreateJoinPolicy);
	RefreshCreateButton();

	if (UAPSocialComponent* Social = GetSocial())
	{
		Social->OnGuildRosterReceived.AddUniqueDynamic(this, &ThisClass::HandleRoster);
		Social->OnGuildInfoReceived.AddUniqueDynamic(this, &ThisClass::HandleGuildInfo);
		Social->OnGuildListReceived.AddUniqueDynamic(this, &ThisClass::HandleGuildList);
		Social->OnGuildNameChecked.AddUniqueDynamic(this, &ThisClass::HandleNameChecked);
		Social->OnGuildRankingReceived.AddUniqueDynamic(this, &ThisClass::HandleRanking);
		Social->RequestGuildRoster();
		Social->RequestGuildList();
	}
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	SetTab(Self && Self->IsInGuild() ? DefaultTab : EAPGuildTab::GuildList);
}

void UAPGuildWidget::NativeDestruct()
{
	if (UAPSocialComponent* Social = GetSocial())
	{
		Social->OnGuildRosterReceived.RemoveDynamic(this, &ThisClass::HandleRoster);
		Social->OnGuildInfoReceived.RemoveDynamic(this, &ThisClass::HandleGuildInfo);
		Social->OnGuildListReceived.RemoveDynamic(this, &ThisClass::HandleGuildList);
		Social->OnGuildNameChecked.RemoveDynamic(this, &ThisClass::HandleNameChecked);
		Social->OnGuildRankingReceived.RemoveDynamic(this, &ThisClass::HandleRanking);
	}
	Super::NativeDestruct();
}

void UAPGuildWidget::SetTab(EAPGuildTab NewTab)
{
	Tab = NewTab;
	if (TabSwitcher) TabSwitcher->SetActiveWidgetIndex(static_cast<int32>(NewTab));
	if (UAPSocialComponent* Social = GetSocial())
	{
		if (NewTab == EAPGuildTab::GuildList) Social->RequestGuildList();
		else if (NewTab == EAPGuildTab::MyGuild) { Social->RequestGuildRoster(); Social->RequestGuildRanking(); }
	}
	OnTabChanged(NewTab);
}

void UAPGuildWidget::RefreshRoster() { if (UAPSocialComponent* Social = GetSocial()) Social->RequestGuildRoster(); }
void UAPGuildWidget::CreateGuild(const FString& GuildName) { if (UAPSocialComponent* Social = GetSocial()) Social->CreateGuildWithPolicy(GuildName, CreateJoinPolicy); }
void UAPGuildWidget::InviteByName(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->InviteToGuild(Name); }
void UAPGuildWidget::LeaveGuild() { if (UAPSocialComponent* Social = GetSocial()) Social->LeaveGuild(); }
void UAPGuildWidget::Kick(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) { Social->KickFromGuild(Name); Social->RequestGuildRoster(); } }
void UAPGuildWidget::Promote(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) { Social->ChangeGuildRank(Name, true); Social->RequestGuildRoster(); } }
void UAPGuildWidget::Demote(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) { Social->ChangeGuildRank(Name, false); Social->RequestGuildRoster(); } }
void UAPGuildWidget::SetNotice(const FString& Notice) { if (UAPSocialComponent* Social = GetSocial()) { Social->SetGuildNotice(Notice); Social->RequestGuildRoster(); } }
void UAPGuildWidget::RefreshGuildList() { if (UAPSocialComponent* Social = GetSocial()) Social->RequestGuildList(); }
void UAPGuildWidget::ApplyToGuild(const FString& GuildName) { if (UAPSocialComponent* Social = GetSocial()) Social->ApplyToGuild(GuildName); }
void UAPGuildWidget::RefreshRanking() { if (UAPSocialComponent* Social = GetSocial()) Social->RequestGuildRanking(); }
void UAPGuildWidget::SetGuildJoinPolicy(EAPGuildJoinPolicy NewPolicy) { if (UAPSocialComponent* Social = GetSocial()) Social->SetGuildJoinPolicy(NewPolicy); }

FText UAPGuildWidget::GetRankText(EAPGuildRank Rank) const
{
	switch (Rank)
	{
	case EAPGuildRank::Master: return NSLOCTEXT("Guild", "RankMaster", "길드 마스터");
	case EAPGuildRank::Officer: return NSLOCTEXT("Guild", "RankOfficer", "간부");
	case EAPGuildRank::Member: return NSLOCTEXT("Guild", "RankMember", "길드원");
	default: return FText::GetEmpty();
	}
}

// ---- create tab

void UAPGuildWidget::CheckGuildName()
{
	const FString Name = CreateNameInput ? CreateNameInput->GetText().ToString().TrimStartAndEnd() : FString();
	if (Name.IsEmpty())
	{
		if (NameCheckText) NameCheckText->SetText(NSLOCTEXT("Guild", "EnterName", "길드 이름을 입력해 주세요."));
		return;
	}
	if (UAPSocialComponent* Social = GetSocial()) Social->CheckGuildName(Name);
}

void UAPGuildWidget::HandleNameChecked(const FString& GuildName, bool bAvailable, const FString& Message)
{
	const FString Current = CreateNameInput ? CreateNameInput->GetText().ToString().TrimStartAndEnd() : GuildName;
	CheckedName = bAvailable && Current.Equals(GuildName, ESearchCase::IgnoreCase) ? GuildName : FString();
	if (NameCheckText) NameCheckText->SetText(FText::FromString(Message));
	RefreshCreateButton();
	OnGuildNameCheckResult(GuildName, bAvailable, Message);
}

void UAPGuildWidget::HandleNameInputChanged(const FText& Text)
{
	if (!CheckedName.IsEmpty() && !Text.ToString().TrimStartAndEnd().Equals(CheckedName, ESearchCase::IgnoreCase))
	{
		CheckedName.Reset();
		if (NameCheckText) NameCheckText->SetText(FText::GetEmpty());
	}
	RefreshCreateButton();
}

void UAPGuildWidget::RefreshCreateButton()
{
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	if (CreateButton) CreateButton->SetIsEnabled(!CheckedName.IsEmpty() && !(Self && Self->IsInGuild()));
}

void UAPGuildWidget::SetCreateJoinPolicy(EAPGuildJoinPolicy NewPolicy)
{
	CreateJoinPolicy = NewPolicy;
	if (InstantJoinCheckBox) InstantJoinCheckBox->SetIsChecked(NewPolicy == EAPGuildJoinPolicy::Instant);
	if (ApprovalJoinCheckBox) ApprovalJoinCheckBox->SetIsChecked(NewPolicy == EAPGuildJoinPolicy::Approval);
}

void UAPGuildWidget::HandleInstantChecked(bool bIsChecked)
{
	// Radio button: clicking the selected one keeps it selected.
	SetCreateJoinPolicy(bIsChecked ? EAPGuildJoinPolicy::Instant : CreateJoinPolicy);
}

void UAPGuildWidget::HandleApprovalChecked(bool bIsChecked)
{
	SetCreateJoinPolicy(bIsChecked ? EAPGuildJoinPolicy::Approval : CreateJoinPolicy);
}

void UAPGuildWidget::CreateGuildFromInput()
{
	const FString Name = CreateNameInput ? CreateNameInput->GetText().ToString().TrimStartAndEnd() : FString();
	if (CheckedName.IsEmpty() || !Name.Equals(CheckedName, ESearchCase::IgnoreCase))
	{
		if (NameCheckText) NameCheckText->SetText(NSLOCTEXT("Guild", "CheckFirst", "먼저 중복 확인을 해 주세요."));
		return;
	}
	CreateGuild(Name);
	CheckedName.Reset();
	RefreshCreateButton();
}

// ---- server answers

void UAPGuildWidget::HandleGuildInfo(const FAPGuildInfo& Info, const TArray<FAPPlayerRowData>& Members)
{
	const bool bHadGuild = bReceivedInfo && GuildInfo.bHasGuild;
	GuildInfo = Info;
	bReceivedInfo = true;
	if (NoGuildPanel) NoGuildPanel->SetVisibility(Info.bHasGuild ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	if (MyGuildPanel) MyGuildPanel->SetVisibility(Info.bHasGuild ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (GuildNameText) GuildNameText->SetText(FText::FromString(Info.GuildName));
	if (GuildLevelText) GuildLevelText->SetText(FText::FromString(FString::Printf(TEXT("Lv.%d"), Info.Level)));
	if (GuildExperienceText) GuildExperienceText->SetText(Info.ExperienceToNextLevel > 0 ? FText::FromString(FString::Printf(TEXT("%d / %d"), Info.Experience, Info.ExperienceToNextLevel)) : NSLOCTEXT("Guild", "MaxLevel", "MAX"));
	if (MemberCountText) MemberCountText->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"), Info.MemberCount, Info.MaxMembers)));
	if (NoticeText) NoticeText->SetText(FText::FromString(Info.Notice));
	if (JoinPolicyText) JoinPolicyText->SetText(Info.JoinPolicy == EAPGuildJoinPolicy::Instant ? NSLOCTEXT("Guild", "Instant", "즉시 가입") : NSLOCTEXT("Guild", "Approval", "승인 후 가입"));
	if (LeaveButton) LeaveButton->SetVisibility(Info.bHasGuild ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	UAPPlayerRowWidget::FillPanel(this, MemberListPanel, MemberRowClass, Members, EAPPlayerMenuContext::GuildMember);
	RefreshCreateButton();
	// Just created / joined a guild: show it.
	if (!bHadGuild && Info.bHasGuild && Tab != EAPGuildTab::MyGuild) SetTab(EAPGuildTab::MyGuild);
	OnGuildInfoUpdated(Info, Members);
}

void UAPGuildWidget::HandleGuildList(const TArray<FAPGuildListEntry>& Guilds)
{
	if (GuildListPanel)
	{
		GuildListPanel->ClearChildren();
		if (GuildListEntryClass)
		{
			for (const FAPGuildListEntry& Entry : Guilds)
			{
				if (UAPGuildListEntryWidget* Row = CreateWidget<UAPGuildListEntryWidget>(this, GuildListEntryClass))
				{
					Row->SetEntry(Entry);
					GuildListPanel->AddChild(Row);
				}
			}
		}
	}
	OnGuildListUpdated(Guilds);
}

void UAPGuildWidget::HandleRanking(const TArray<FAPPlayerRowData>& Ranking)
{
	UAPPlayerRowWidget::FillPanel(this, RankingListPanel, RankingRowClass, Ranking, EAPPlayerMenuContext::Contribution);
	OnRankingUpdated(Ranking);
}

// ================================================================== guild list row

void UAPGuildListEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (ApplyButton) ApplyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleApply);
}

void UAPGuildListEntryWidget::SetEntry(const FAPGuildListEntry& InEntry)
{
	Entry = InEntry;
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	const bool bInGuild = Self && Self->IsInGuild();
	const bool bFull = Entry.MaxMembers > 0 && Entry.MemberCount >= Entry.MaxMembers;
	if (GuildNameText) GuildNameText->SetText(FText::FromString(Entry.GuildName));
	if (MasterNameText) MasterNameText->SetText(FText::FromString(Entry.MasterName));
	if (LevelText) LevelText->SetText(FText::FromString(FString::Printf(TEXT("Lv.%d"), Entry.Level)));
	if (MemberCountText) MemberCountText->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"), Entry.MemberCount, Entry.MaxMembers)));
	if (JoinPolicyText) JoinPolicyText->SetText(Entry.JoinPolicy == EAPGuildJoinPolicy::Instant ? NSLOCTEXT("Guild", "InstantShort", "즉시 가입") : NSLOCTEXT("Guild", "ApprovalShort", "승인 후 가입"));
	if (ApplyButton) ApplyButton->SetIsEnabled(!bInGuild && !bFull && !Entry.bApplied);
	if (ApplyButtonText)
	{
		ApplyButtonText->SetText(Entry.bApplied ? NSLOCTEXT("Guild", "Applied", "신청 완료")
			: bFull ? NSLOCTEXT("Guild", "Full", "인원 마감")
			: Entry.JoinPolicy == EAPGuildJoinPolicy::Instant ? NSLOCTEXT("Guild", "Join", "가입") : NSLOCTEXT("Guild", "Apply", "가입 신청"));
	}
	OnEntrySet(Entry);
}

void UAPGuildListEntryWidget::Apply()
{
	if (UAPSocialComponent* Social = APGetSocialOf(this)) Social->ApplyToGuild(Entry.GuildName);
	if (ApplyButton) ApplyButton->SetIsEnabled(false);
}

// ================================================================== friends window

UAPSocialComponent* UAPFriendsWidget::GetSocial() const { return APGetSocialOf(this); }

void UAPFriendsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	LastSignature.Reset();
	RefreshElapsed = 0.0f;
	if (FriendsTabButton) FriendsTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleFriendsTab);
	if (RequestsTabButton) RequestsTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRequestsTab);
	if (SentTabButton) SentTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSentTab);
	if (ReceivedTabButton) ReceivedTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleReceivedTab);
	if (RequestButton) RequestButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRequest);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	if (SearchInput) SearchInput->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleSearchCommitted);
	if (UAPSocialComponent* Social = GetSocial())
	{
		Social->OnSocialStateUpdated.AddUniqueDynamic(this, &ThisClass::HandleSocialState);
		HandleSocialState(Social->GetSocialStateRef());
		Social->RequestSocialState();
	}
	SetTab(Tab);
}

void UAPFriendsWidget::NativeDestruct()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->OnSocialStateUpdated.RemoveDynamic(this, &ThisClass::HandleSocialState);
	Super::NativeDestruct();
}

void UAPFriendsWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (AutoRefreshSeconds <= 0.0f) return;
	RefreshElapsed += InDeltaTime;
	if (RefreshElapsed < AutoRefreshSeconds) return;
	RefreshElapsed = 0.0f;
	RefreshFromServer();
}

void UAPFriendsWidget::SetTab(EAPFriendsTab NewTab)
{
	Tab = NewTab;
	if (TabSwitcher) TabSwitcher->SetActiveWidgetIndex(static_cast<int32>(NewTab));
	OnTabChanged(NewTab);
}

void UAPFriendsWidget::SetRequestPage(int32 PageIndex)
{
	if (RequestSwitcher) RequestSwitcher->SetActiveWidgetIndex(FMath::Clamp(PageIndex, 0, 1));
}

void UAPFriendsWidget::RefreshFromServer()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->RequestSocialState();
}

void UAPFriendsWidget::HandleSocialState(const FAPSocialSnapshot& Snapshot)
{
	FString Signature;
	for (const FAPPlayerRowData& Row : Snapshot.Friends) Signature += FString::Printf(TEXT("F%s|%d|%d;"), *Row.Name, Row.bOnline ? 1 : 0, Row.Level);
	for (const FAPPlayerRowData& Row : Snapshot.SentRequests) Signature += FString::Printf(TEXT("S%s|%d;"), *Row.Name, Row.bOnline ? 1 : 0);
	for (const FAPPlayerRowData& Row : Snapshot.ReceivedRequests) Signature += FString::Printf(TEXT("R%s|%d;"), *Row.Name, Row.bOnline ? 1 : 0);
	if (Signature == LastSignature && !LastSignature.IsEmpty()) return;
	LastSignature = Signature;

	UAPPlayerRowWidget::FillPanel(this, FriendListPanel, FriendRowClass, Snapshot.Friends, EAPPlayerMenuContext::Friend);
	UAPPlayerRowWidget::FillPanel(this, SentRequestPanel, SentRequestRowClass, Snapshot.SentRequests, EAPPlayerMenuContext::SentRequest);
	UAPPlayerRowWidget::FillPanel(this, ReceivedRequestPanel, ReceivedRequestRowClass, Snapshot.ReceivedRequests, EAPPlayerMenuContext::ReceivedRequest);
	if (FriendCountText) FriendCountText->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"), Snapshot.Friends.Num(), GetDefault<UAPMMOSettings>()->MaxFriends)));
	if (ReceivedCountText)
	{
		ReceivedCountText->SetText(FText::AsNumber(Snapshot.ReceivedRequests.Num()));
		ReceivedCountText->SetVisibility(Snapshot.ReceivedRequests.Num() > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	TArray<FAPFriendEntry> Entries;
	for (const FAPPlayerRowData& Row : Snapshot.Friends)
	{
		FAPFriendEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.DisplayName = Row.Name;
		Entry.bOnline = Row.bOnline;
		Entry.Level = Row.Level;
	}
	OnFriendsRefreshed(Entries);
	OnSocialStateRefreshed(Snapshot);
}

void UAPFriendsWidget::RequestFromSearch()
{
	const FString Name = SearchInput ? SearchInput->GetText().ToString().TrimStartAndEnd() : FString();
	if (Name.IsEmpty()) return;
	AddFriend(Name);
	if (SearchInput) SearchInput->SetText(FText::GetEmpty());
}

void UAPFriendsWidget::HandleSearchCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter) RequestFromSearch();
}

TArray<FAPFriendEntry> UAPFriendsWidget::GetEntries() const
{
	const UAPSocialComponent* Social = GetSocial();
	return Social ? Social->GetFriendEntries() : TArray<FAPFriendEntry>();
}

void UAPFriendsWidget::AddFriend(const FString& Name)
{
	if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer())) PC->OpenFriendRequestSendPopup(Name);
}

void UAPFriendsWidget::RemoveFriend(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->RemoveFriend(Name); }
void UAPFriendsWidget::InviteToParty(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->InviteToParty(Name); }
void UAPFriendsWidget::Whisper(const FString& Name, const FString& Message)
{
	const APlayerController* PC = GetOwningPlayer();
	if (UAPChatComponent* Chat = PC ? PC->FindComponentByClass<UAPChatComponent>() : nullptr) Chat->SendChatMessage(EAPChatChannel::Whisper, Message, Name);
}
