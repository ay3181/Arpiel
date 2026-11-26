#include "Arpiel/MMO/APGuildSubsystem.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/APMMOLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void UAPGuildSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Loaded lazily on first server use: clients never touch the guild database.
}

UWorld* UAPGuildSubsystem::GetCurrentWorld() const
{
	return GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
}

void UAPGuildSubsystem::Load()
{
	if (bLoaded) return;
	bLoaded = true;
	const FString SlotName = GetDefault<UAPMMOSettings>()->GuildSaveSlotName;
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		if (const UAPGuildSaveGame* SaveGame = Cast<UAPGuildSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
		{
			Guilds = SaveGame->Guilds;
		}
	}
}

void UAPGuildSubsystem::Save()
{
	UAPGuildSaveGame* SaveGame = Cast<UAPGuildSaveGame>(UGameplayStatics::CreateSaveGameObject(UAPGuildSaveGame::StaticClass()));
	if (!SaveGame) return;
	SaveGame->Guilds = Guilds;
	UGameplayStatics::SaveGameToSlot(SaveGame, GetDefault<UAPMMOSettings>()->GuildSaveSlotName, 0);
}

const FAPGuildRecord* UAPGuildSubsystem::FindGuild(const FString& GuildName) const
{
	return Guilds.FindByPredicate([&GuildName](const FAPGuildRecord& Guild) { return Guild.GuildName.Equals(GuildName, ESearchCase::IgnoreCase); });
}

FAPGuildRecord* UAPGuildSubsystem::FindGuildMutable(const FString& GuildName)
{
	return Guilds.FindByPredicate([&GuildName](const FAPGuildRecord& Guild) { return Guild.GuildName.Equals(GuildName, ESearchCase::IgnoreCase); });
}

const FAPGuildRecord* UAPGuildSubsystem::FindGuildOfAccount(const FString& AccountId) const
{
	return Guilds.FindByPredicate([&AccountId](const FAPGuildRecord& Guild) { return Guild.FindMember(AccountId) != nullptr; });
}

void UAPGuildSubsystem::SyncGuildToOnlinePlayers(const FAPGuildRecord& Guild)
{
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(GetCurrentWorld()))
	{
		if (const FAPGuildMemberRecord* Member = Guild.FindMember(Player->GetAccountId())) Player->SetGuild(Guild.GuildName, Member->Rank);
	}
}

void UAPGuildSubsystem::NotifyGuild(const FAPGuildRecord& Guild, const FString& Text) const
{
	for (const AAPPlayerState* Player : UAPMMOLibrary::GetOnlineGuildMembers(GetCurrentWorld(), Guild.GuildName)) UAPMMOLibrary::Notify(Player, Text);
}

bool UAPGuildSubsystem::CreateGuild(AAPPlayerState* Founder, const FString& InGuildName, FString& OutError)
{
	Load();
	const FString GuildName = InGuildName.TrimStartAndEnd().Left(16);
	const int32 Cost = GetDefault<UAPMMOSettings>()->GuildCreationCost;
	if (!Founder) return false;
	if (GuildName.Len() < 2) { OutError = TEXT("길드 이름은 2자 이상이어야 합니다."); return false; }
	if (Founder->IsInGuild() || FindGuildOfAccount(Founder->GetAccountId())) { OutError = TEXT("이미 길드에 가입되어 있습니다."); return false; }
	if (FindGuild(GuildName)) { OutError = TEXT("이미 존재하는 길드 이름입니다."); return false; }
	if (Founder->GetGold() < Cost) { OutError = FString::Printf(TEXT("길드 창설에는 %d 골드가 필요합니다."), Cost); return false; }

	Founder->AddGold(-Cost);
	FAPGuildRecord& Guild = Guilds.AddDefaulted_GetRef();
	Guild.GuildName = GuildName;
	FAPGuildMemberRecord& Master = Guild.Members.AddDefaulted_GetRef();
	Master.AccountId = Founder->GetAccountId();
	Master.DisplayName = Founder->GetCharacterName();
	Master.Rank = EAPGuildRank::Master;
	Founder->SetGuild(GuildName, EAPGuildRank::Master);
	Save();
	UAPMMOLibrary::Notify(Founder, FString::Printf(TEXT("길드 [%s]를 창설했습니다."), *GuildName));
	return true;
}

bool UAPGuildSubsystem::CanInvite(const AAPPlayerState* Inviter, FString& OutError) const
{
	const FAPGuildRecord* Guild = Inviter ? FindGuildOfAccount(Inviter->GetAccountId()) : nullptr;
	const FAPGuildMemberRecord* Member = Guild ? Guild->FindMember(Inviter->GetAccountId()) : nullptr;
	if (!Member) { OutError = TEXT("길드에 가입되어 있지 않습니다."); return false; }
	if (Member->Rank < EAPGuildRank::Officer) { OutError = TEXT("길드 간부 이상만 초대할 수 있습니다."); return false; }
	if (Guild->Members.Num() >= GetDefault<UAPMMOSettings>()->MaxGuildMembers) { OutError = TEXT("길드 인원이 가득 찼습니다."); return false; }
	return true;
}

bool UAPGuildSubsystem::AddMember(AAPPlayerState* Inviter, AAPPlayerState* Invitee, FString& OutError)
{
	Load();
	if (!Inviter || !Invitee || !CanInvite(Inviter, OutError)) return false;
	if (Invitee->IsInGuild() || FindGuildOfAccount(Invitee->GetAccountId())) { OutError = TEXT("대상이 이미 길드에 가입되어 있습니다."); return false; }
	FAPGuildRecord* Guild = FindGuildMutable(Inviter->GetGuildName());
	if (!Guild) { OutError = TEXT("길드를 찾을 수 없습니다."); return false; }
	FAPGuildMemberRecord& Record = Guild->Members.AddDefaulted_GetRef();
	Record.AccountId = Invitee->GetAccountId();
	Record.DisplayName = Invitee->GetCharacterName();
	Record.Rank = EAPGuildRank::Member;
	Invitee->SetGuild(Guild->GuildName, EAPGuildRank::Member);
	Save();
	NotifyGuild(*Guild, FString::Printf(TEXT("%s 님이 길드에 가입했습니다."), *Invitee->GetCharacterName()));
	return true;
}

void UAPGuildSubsystem::LeaveGuild(AAPPlayerState* Player)
{
	Load();
	if (!Player) return;
	const int32 Index = Guilds.IndexOfByPredicate([Player](const FAPGuildRecord& Guild) { return Guild.FindMember(Player->GetAccountId()) != nullptr; });
	if (Index == INDEX_NONE) { Player->SetGuild(FString(), EAPGuildRank::None); return; }
	FAPGuildRecord& Guild = Guilds[Index];
	const bool bWasMaster = Guild.FindMember(Player->GetAccountId())->Rank == EAPGuildRank::Master;
	Guild.Members.RemoveAll([Player](const FAPGuildMemberRecord& Member) { return Member.AccountId == Player->GetAccountId(); });
	Player->SetGuild(FString(), EAPGuildRank::None);
	UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("길드 [%s]에서 탈퇴했습니다."), *Guild.GuildName));
	if (Guild.Members.IsEmpty())
	{
		Guilds.RemoveAt(Index);
	}
	else
	{
		if (bWasMaster)
		{
			// Highest remaining rank inherits the guild.
			Guild.Members.Sort([](const FAPGuildMemberRecord& A, const FAPGuildMemberRecord& B) { return A.Rank > B.Rank; });
			Guild.Members[0].Rank = EAPGuildRank::Master;
			NotifyGuild(Guild, FString::Printf(TEXT("%s 님이 새 길드 마스터가 되었습니다."), *Guild.Members[0].DisplayName));
		}
		NotifyGuild(Guild, FString::Printf(TEXT("%s 님이 길드를 떠났습니다."), *Player->GetCharacterName()));
		SyncGuildToOnlinePlayers(Guild);
	}
	Save();
}

bool UAPGuildSubsystem::KickMember(AAPPlayerState* Officer, const FString& TargetName, FString& OutError)
{
	Load();
	FAPGuildRecord* Guild = Officer ? FindGuildMutable(Officer->GetGuildName()) : nullptr;
	const FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Officer->GetAccountId()) : nullptr;
	if (!Self || Self->Rank < EAPGuildRank::Officer) { OutError = TEXT("길드 간부 이상만 추방할 수 있습니다."); return false; }
	const int32 TargetIndex = Guild->Members.IndexOfByPredicate([&TargetName](const FAPGuildMemberRecord& Member) { return Member.DisplayName.Equals(TargetName, ESearchCase::IgnoreCase); });
	if (TargetIndex == INDEX_NONE) { OutError = TEXT("길드원을 찾을 수 없습니다."); return false; }
	if (Guild->Members[TargetIndex].Rank >= Self->Rank) { OutError = TEXT("같거나 높은 계급은 추방할 수 없습니다."); return false; }
	const FString TargetAccount = Guild->Members[TargetIndex].AccountId;
	const FString TargetDisplay = Guild->Members[TargetIndex].DisplayName;
	Guild->Members.RemoveAt(TargetIndex);
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(GetCurrentWorld()))
	{
		if (Player->GetAccountId() == TargetAccount)
		{
			Player->SetGuild(FString(), EAPGuildRank::None);
			UAPMMOLibrary::Notify(Player, TEXT("길드에서 추방되었습니다."));
		}
	}
	NotifyGuild(*Guild, FString::Printf(TEXT("%s 님이 길드에서 추방되었습니다."), *TargetDisplay));
	Save();
	return true;
}

bool UAPGuildSubsystem::ChangeRank(AAPPlayerState* Master, const FString& TargetName, bool bPromote, FString& OutError)
{
	Load();
	FAPGuildRecord* Guild = Master ? FindGuildMutable(Master->GetGuildName()) : nullptr;
	FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Master->GetAccountId()) : nullptr;
	if (!Self || Self->Rank != EAPGuildRank::Master) { OutError = TEXT("길드 마스터만 계급을 바꿀 수 있습니다."); return false; }
	FAPGuildMemberRecord* Target = Guild->Members.FindByPredicate([&TargetName](const FAPGuildMemberRecord& Member) { return Member.DisplayName.Equals(TargetName, ESearchCase::IgnoreCase); });
	if (!Target || Target == Self) { OutError = TEXT("길드원을 찾을 수 없습니다."); return false; }
	if (bPromote)
	{
		if (Target->Rank == EAPGuildRank::Officer)
		{
			// Promoting an officer hands over the guild.
			Target->Rank = EAPGuildRank::Master;
			Self->Rank = EAPGuildRank::Officer;
		}
		else Target->Rank = EAPGuildRank::Officer;
	}
	else
	{
		Target->Rank = EAPGuildRank::Member;
	}
	SyncGuildToOnlinePlayers(*Guild);
	NotifyGuild(*Guild, FString::Printf(TEXT("%s 님의 계급이 변경되었습니다."), *Target->DisplayName));
	Save();
	return true;
}

bool UAPGuildSubsystem::SetNotice(AAPPlayerState* Officer, const FString& Notice, FString& OutError)
{
	Load();
	FAPGuildRecord* Guild = Officer ? FindGuildMutable(Officer->GetGuildName()) : nullptr;
	const FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Officer->GetAccountId()) : nullptr;
	if (!Self || Self->Rank < EAPGuildRank::Officer) { OutError = TEXT("길드 간부 이상만 공지를 바꿀 수 있습니다."); return false; }
	Guild->Notice = Notice.Left(200);
	NotifyGuild(*Guild, FString::Printf(TEXT("[길드 공지] %s"), *Guild->Notice));
	Save();
	return true;
}

void UAPGuildSubsystem::HandlePlayerLogin(AAPPlayerState* Player)
{
	Load();
	if (!Player) return;
	const FAPGuildRecord* Guild = FindGuildOfAccount(Player->GetAccountId());
	if (!Guild) { Player->SetGuild(FString(), EAPGuildRank::None); return; }
	// Keep the roster name current.
	if (FAPGuildRecord* Mutable = FindGuildMutable(Guild->GuildName))
	{
		if (FAPGuildMemberRecord* Member = Mutable->FindMember(Player->GetAccountId())) Member->DisplayName = Player->GetCharacterName();
	}
	Player->SetGuild(Guild->GuildName, Guild->FindMember(Player->GetAccountId())->Rank);
	if (!Guild->Notice.IsEmpty()) UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("[길드 공지] %s"), *Guild->Notice));
}
