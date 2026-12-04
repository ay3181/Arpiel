#include "Arpiel/MMO/Social/APSocialDirectorySubsystem.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Persistence/APPersistenceLibrary.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

UAPSocialDirectorySubsystem* UAPSocialDirectorySubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UAPSocialDirectorySubsystem>() : nullptr;
}

UWorld* UAPSocialDirectorySubsystem::GetCurrentWorld() const
{
	return GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
}

// ------------------------------------------------------------------ persistence

void UAPSocialDirectorySubsystem::Load()
{
	if (bLoaded) return;
	bLoaded = true;
	const FString SlotName = GetDefault<UAPMMOSettings>()->SocialSaveSlotName;
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		if (const UAPSocialSaveGame* SaveGame = Cast<UAPSocialSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
		{
			Accounts = SaveGame->Accounts;
			FriendRequests = SaveGame->FriendRequests;
			for (FAPAccountSocialRecord& Account : Accounts) UAPPersistenceLibrary::FixLegacyCharacterRow(Account.CharacterRow);
		}
	}
}

void UAPSocialDirectorySubsystem::Save()
{
	UAPSocialSaveGame* SaveGame = Cast<UAPSocialSaveGame>(UGameplayStatics::CreateSaveGameObject(UAPSocialSaveGame::StaticClass()));
	if (!SaveGame) return;
	SaveGame->Accounts = Accounts;
	SaveGame->FriendRequests = FriendRequests;
	UGameplayStatics::SaveGameToSlot(SaveGame, GetDefault<UAPMMOSettings>()->SocialSaveSlotName, 0);
}

// ------------------------------------------------------------------ lookups

FAPAccountSocialRecord* UAPSocialDirectorySubsystem::FindAccount(const FString& AccountId)
{
	return AccountId.IsEmpty() ? nullptr : Accounts.FindByPredicate([&AccountId](const FAPAccountSocialRecord& Record) { return Record.AccountId == AccountId; });
}

const FAPAccountSocialRecord* UAPSocialDirectorySubsystem::FindAccount(const FString& AccountId) const
{
	return AccountId.IsEmpty() ? nullptr : Accounts.FindByPredicate([&AccountId](const FAPAccountSocialRecord& Record) { return Record.AccountId == AccountId; });
}

FAPAccountSocialRecord& UAPSocialDirectorySubsystem::FindOrAddAccount(const FString& AccountId)
{
	if (FAPAccountSocialRecord* Existing = FindAccount(AccountId)) return *Existing;
	FAPAccountSocialRecord& Record = Accounts.AddDefaulted_GetRef();
	Record.AccountId = AccountId;
	return Record;
}

const FAPAccountSocialRecord* UAPSocialDirectorySubsystem::FindAccountByName(const FString& CharacterName) const
{
	return Accounts.FindByPredicate([&CharacterName](const FAPAccountSocialRecord& Record) { return UAPMMOLibrary::NamesMatch(Record.CharacterName, CharacterName); });
}

AAPPlayerState* UAPSocialDirectorySubsystem::FindOnlinePlayerByAccount(const FString& AccountId) const
{
	if (AccountId.IsEmpty()) return nullptr;
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(GetCurrentWorld()))
	{
		if (Player && Player->GetAccountId() == AccountId) return Player;
	}
	return nullptr;
}

bool UAPSocialDirectorySubsystem::ContainsName(const TArray<FString>& Names, const FString& Name)
{
	return Names.ContainsByPredicate([&Name](const FString& Entry) { return UAPMMOLibrary::NamesMatch(Entry, Name); });
}

void UAPSocialDirectorySubsystem::RemoveName(TArray<FString>& Names, const FString& Name)
{
	Names.RemoveAll([&Name](const FString& Entry) { return UAPMMOLibrary::NamesMatch(Entry, Name); });
}

void UAPSocialDirectorySubsystem::AddFriendName(AAPPlayerState* Player, const FString& FriendName)
{
	if (!Player) return;
	TArray<FString> Friends = Player->GetFriends();
	if (ContainsName(Friends, FriendName)) return;
	Friends.Add(FriendName);
	Player->SetFriends(Friends);
}

void UAPSocialDirectorySubsystem::RemoveFriendName(AAPPlayerState* Player, const FString& FriendName)
{
	if (!Player) return;
	TArray<FString> Friends = Player->GetFriends();
	const int32 Before = Friends.Num();
	RemoveName(Friends, FriendName);
	if (Friends.Num() != Before) Player->SetFriends(Friends);
}

void UAPSocialDirectorySubsystem::UpdateProfile(AAPPlayerState* Player)
{
	if (!Player || Player->GetAccountId().IsEmpty()) return;
	FAPAccountSocialRecord& Record = FindOrAddAccount(Player->GetAccountId());
	Record.CharacterName = Player->GetCharacterName();
	Record.Level = Player->GetCharacterLevel();
	Record.CharacterRow = Player->GetCharacterRow();
	Record.CombatPower = FMath::RoundToInt(Player->GetCombatPower());
	Record.FriendCount = Player->GetFriends().Num();
	Record.LastSeen = FDateTime::Now();
}

// ------------------------------------------------------------------ login / logout

void UAPSocialDirectorySubsystem::HandlePlayerLogin(AAPPlayerState* Player)
{
	Load();
	if (!Player || Player->GetAccountId().IsEmpty()) return;
	UpdateProfile(Player);
	FAPAccountSocialRecord& Record = FindOrAddAccount(Player->GetAccountId());
	for (const FString& Name : Record.PendingFriendAdds) AddFriendName(Player, Name);
	for (const FString& Name : Record.PendingFriendRemovals) RemoveFriendName(Player, Name);
	Record.PendingFriendAdds.Reset();
	Record.PendingFriendRemovals.Reset();
	Record.FriendCount = Player->GetFriends().Num();
	// Requests remember names; keep them current after a rename.
	for (FAPFriendRequestRecord& Request : FriendRequests)
	{
		if (Request.FromAccountId == Record.AccountId) Request.FromName = Record.CharacterName;
		if (Request.ToAccountId == Record.AccountId) Request.ToName = Record.CharacterName;
	}
	Save();
	PushSnapshot(Player);

	int32 Received = 0;
	for (const FAPFriendRequestRecord& Request : FriendRequests) if (Request.ToAccountId == Record.AccountId) ++Received;
	if (Received > 0) UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("받은 친구 요청이 %d건 있습니다."), Received));
}

void UAPSocialDirectorySubsystem::HandlePlayerLogout(AAPPlayerState* Player)
{
	if (!bLoaded || !Player) return;
	UpdateProfile(Player);
	Save();
}

// ------------------------------------------------------------------ snapshot

bool UAPSocialDirectorySubsystem::MakeRowData(const FString& CharacterName, FAPPlayerRowData& OutRow) const
{
	OutRow = FAPPlayerRowData();
	OutRow.Name = CharacterName;
	if (const AAPPlayerState* Online = UAPMMOLibrary::FindPlayerByName(GetCurrentWorld(), CharacterName))
	{
		OutRow.Name = Online->GetCharacterName();
		OutRow.Level = Online->GetCharacterLevel();
		OutRow.CharacterRow = Online->GetCharacterRow();
		OutRow.CombatPower = FMath::RoundToInt(Online->GetCombatPower());
		OutRow.bOnline = true;
		return true;
	}
	if (const FAPAccountSocialRecord* Record = FindAccountByName(CharacterName))
	{
		OutRow.Name = Record->CharacterName;
		OutRow.Level = Record->Level;
		OutRow.CharacterRow = Record->CharacterRow;
		OutRow.CombatPower = Record->CombatPower;
		return true;
	}
	return false;
}

FAPSocialSnapshot UAPSocialDirectorySubsystem::BuildSnapshot(const AAPPlayerState* Player) const
{
	FAPSocialSnapshot Snapshot;
	if (!Player) return Snapshot;
	const FString AccountId = Player->GetAccountId();
	for (const FString& FriendName : Player->GetFriends())
	{
		FAPPlayerRowData Row;
		MakeRowData(FriendName, Row);
		Snapshot.Friends.Add(Row);
	}
	Snapshot.Friends.Sort([](const FAPPlayerRowData& A, const FAPPlayerRowData& B) { return A.bOnline != B.bOnline ? A.bOnline : A.Name < B.Name; });
	for (const FAPFriendRequestRecord& Request : FriendRequests)
	{
		if (Request.FromAccountId == AccountId)
		{
			FAPPlayerRowData Row;
			MakeRowData(Request.ToName, Row);
			Row.Message = Request.Message;
			Snapshot.SentRequests.Add(Row);
		}
		else if (Request.ToAccountId == AccountId)
		{
			FAPPlayerRowData Row;
			MakeRowData(Request.FromName, Row);
			Row.Message = Request.Message;
			Snapshot.ReceivedRequests.Add(Row);
		}
	}
	if (const FAPAccountSocialRecord* Record = FindAccount(AccountId))
	{
		Snapshot.BlockedNames = Record->Blocked;
		Snapshot.UnlockedTownStops = Record->UnlockedTownStops;
	}
	return Snapshot;
}

void UAPSocialDirectorySubsystem::PushSnapshot(AAPPlayerState* Player) const
{
	APlayerController* Controller = UAPMMOLibrary::GetController(Player);
	if (UAPSocialComponent* Social = Controller ? Controller->FindComponentByClass<UAPSocialComponent>() : nullptr)
	{
		Social->ClientReceiveSocialState(BuildSnapshot(Player));
	}
}

// ------------------------------------------------------------------ friends

bool UAPSocialDirectorySubsystem::SendFriendRequest(AAPPlayerState* From, const FString& InTargetName, const FString& Message, FString& OutError)
{
	Load();
	if (!From) return false;
	const FString TargetName = InTargetName.TrimStartAndEnd();
	AAPPlayerState* OnlineTarget = UAPMMOLibrary::FindPlayerByName(GetCurrentWorld(), TargetName);
	FString TargetAccount;
	FString TargetDisplay;
	if (OnlineTarget)
	{
		TargetAccount = OnlineTarget->GetAccountId();
		TargetDisplay = OnlineTarget->GetCharacterName();
	}
	else if (const FAPAccountSocialRecord* Record = FindAccountByName(TargetName))
	{
		TargetAccount = Record->AccountId;
		TargetDisplay = Record->CharacterName;
	}
	if (TargetAccount.IsEmpty()) { OutError = FString::Printf(TEXT("'%s' 캐릭터를 찾을 수 없습니다."), *TargetName); return false; }
	if (TargetAccount == From->GetAccountId()) { OutError = TEXT("자기 자신에게는 친구 요청을 보낼 수 없습니다."); return false; }
	if (ContainsName(From->GetFriends(), TargetDisplay)) { OutError = TEXT("이미 친구입니다."); return false; }
	if (From->GetFriends().Num() >= GetDefault<UAPMMOSettings>()->MaxFriends) { OutError = TEXT("친구 목록이 가득 찼습니다."); return false; }
	if (IsBlocking(From->GetAccountId(), TargetDisplay)) { OutError = TEXT("차단한 캐릭터입니다. 차단을 해제한 뒤 요청해 주세요."); return false; }
	if (IsBlocking(TargetAccount, From->GetCharacterName())) { OutError = TEXT("친구 요청을 보낼 수 없는 캐릭터입니다."); return false; }
	for (const FAPFriendRequestRecord& Request : FriendRequests)
	{
		if (Request.FromAccountId == From->GetAccountId() && Request.ToAccountId == TargetAccount) { OutError = TEXT("이미 친구 요청을 보냈습니다."); return false; }
		if (Request.FromAccountId == TargetAccount && Request.ToAccountId == From->GetAccountId()) { OutError = TEXT("상대가 이미 친구 요청을 보냈습니다. 받은 요청에서 수락해 주세요."); return false; }
	}

	FAPFriendRequestRecord& Request = FriendRequests.AddDefaulted_GetRef();
	Request.FromAccountId = From->GetAccountId();
	Request.FromName = From->GetCharacterName();
	Request.ToAccountId = TargetAccount;
	Request.ToName = TargetDisplay;
	Request.Message = Message.TrimStartAndEnd().Left(40);
	Request.CreatedAt = FDateTime::Now();
	Save();

	UAPMMOLibrary::Notify(From, FString::Printf(TEXT("%s 님에게 친구 요청을 보냈습니다."), *TargetDisplay));
	PushSnapshot(From);
	if (OnlineTarget)
	{
		PushSnapshot(OnlineTarget);
		APlayerController* TargetController = UAPMMOLibrary::GetController(OnlineTarget);
		if (UAPSocialComponent* TargetSocial = TargetController ? TargetController->FindComponentByClass<UAPSocialComponent>() : nullptr)
		{
			TargetSocial->ClientFriendRequestReceived(Request.FromName, Request.Message);
		}
	}
	return true;
}

bool UAPSocialDirectorySubsystem::CancelFriendRequest(AAPPlayerState* From, const FString& TargetName, FString& OutError)
{
	Load();
	if (!From) return false;
	const FString AccountId = From->GetAccountId();
	FString ToAccount;
	const int32 Removed = FriendRequests.RemoveAll([&AccountId, &TargetName, &ToAccount](const FAPFriendRequestRecord& Request)
	{
		const bool bMatch = Request.FromAccountId == AccountId && UAPMMOLibrary::NamesMatch(Request.ToName, TargetName);
		if (bMatch) ToAccount = Request.ToAccountId;
		return bMatch;
	});
	if (Removed == 0) { OutError = TEXT("취소할 친구 요청이 없습니다."); return false; }
	Save();
	PushSnapshot(From);
	if (AAPPlayerState* Target = FindOnlinePlayerByAccount(ToAccount)) PushSnapshot(Target);
	return true;
}

bool UAPSocialDirectorySubsystem::RespondToFriendRequest(AAPPlayerState* To, const FString& FromName, bool bAccept, FString& OutError)
{
	Load();
	if (!To) return false;
	const FString AccountId = To->GetAccountId();
	const int32 Index = FriendRequests.IndexOfByPredicate([&AccountId, &FromName](const FAPFriendRequestRecord& Request)
	{
		return Request.ToAccountId == AccountId && UAPMMOLibrary::NamesMatch(Request.FromName, FromName);
	});
	if (Index == INDEX_NONE) { OutError = TEXT("이미 처리된 친구 요청입니다."); return false; }
	const FAPFriendRequestRecord Request = FriendRequests[Index];
	FriendRequests.RemoveAt(Index);
	AAPPlayerState* Requester = FindOnlinePlayerByAccount(Request.FromAccountId);

	if (bAccept)
	{
		if (To->GetFriends().Num() >= GetDefault<UAPMMOSettings>()->MaxFriends)
		{
			FriendRequests.Insert(Request, Index);
			OutError = TEXT("친구 목록이 가득 찼습니다.");
			return false;
		}
		const FAPAccountSocialRecord* RequesterProfile = FindAccount(Request.FromAccountId);
		const int32 RequesterFriendCount = Requester ? Requester->GetFriends().Num()
			: RequesterProfile ? RequesterProfile->FriendCount + RequesterProfile->PendingFriendAdds.Num() - RequesterProfile->PendingFriendRemovals.Num() : 0;
		if (RequesterFriendCount >= GetDefault<UAPMMOSettings>()->MaxFriends)
		{
			FriendRequests.Insert(Request, Index);
			OutError = TEXT("신청자의 친구 목록이 가득 찼습니다.");
			return false;
		}
		AddFriendName(To, Request.FromName);
		UpdateProfile(To);
		if (Requester)
		{
			AddFriendName(Requester, To->GetCharacterName());
			UpdateProfile(Requester);
			UAPMMOLibrary::Notify(Requester, FString::Printf(TEXT("%s 님이 친구 요청을 수락했습니다."), *To->GetCharacterName()));
		}
		else
		{
			FAPAccountSocialRecord& RequesterRecord = FindOrAddAccount(Request.FromAccountId);
			RemoveName(RequesterRecord.PendingFriendRemovals, To->GetCharacterName());
			if (!ContainsName(RequesterRecord.PendingFriendAdds, To->GetCharacterName())) RequesterRecord.PendingFriendAdds.Add(To->GetCharacterName());
		}
		UAPMMOLibrary::Notify(To, FString::Printf(TEXT("%s 님과 친구가 되었습니다."), *Request.FromName));
	}
	else if (Requester)
	{
		UAPMMOLibrary::Notify(Requester, FString::Printf(TEXT("%s 님이 친구 요청을 거절했습니다."), *To->GetCharacterName()));
	}
	Save();
	PushSnapshot(To);
	if (Requester) PushSnapshot(Requester);
	return true;
}

bool UAPSocialDirectorySubsystem::RemoveFriend(AAPPlayerState* Player, const FString& FriendName, FString& OutError)
{
	Load();
	if (!Player) return false;
	if (!ContainsName(Player->GetFriends(), FriendName)) { OutError = TEXT("친구 목록에 없는 캐릭터입니다."); return false; }
	RemoveFriendName(Player, FriendName);
	UpdateProfile(Player);
	if (AAPPlayerState* Other = UAPMMOLibrary::FindPlayerByName(GetCurrentWorld(), FriendName))
	{
		RemoveFriendName(Other, Player->GetCharacterName());
		UpdateProfile(Other);
		PushSnapshot(Other);
	}
	else if (const FAPAccountSocialRecord* OtherRecord = FindAccountByName(FriendName))
	{
		FAPAccountSocialRecord& Mutable = FindOrAddAccount(OtherRecord->AccountId);
		RemoveName(Mutable.PendingFriendAdds, Player->GetCharacterName());
		if (!ContainsName(Mutable.PendingFriendRemovals, Player->GetCharacterName())) Mutable.PendingFriendRemovals.Add(Player->GetCharacterName());
	}
	Save();
	UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("%s 님을 친구 목록에서 삭제했습니다."), *FriendName));
	PushSnapshot(Player);
	return true;
}

// ------------------------------------------------------------------ block

bool UAPSocialDirectorySubsystem::SetBlocked(AAPPlayerState* Player, const FString& InTargetName, bool bBlock, FString& OutError)
{
	Load();
	if (!Player) return false;
	FString TargetName = InTargetName.TrimStartAndEnd();
	if (const AAPPlayerState* Online = UAPMMOLibrary::FindPlayerByName(GetCurrentWorld(), TargetName)) TargetName = Online->GetCharacterName();
	else if (const FAPAccountSocialRecord* Known = FindAccountByName(TargetName)) TargetName = Known->CharacterName;
	if (TargetName.IsEmpty() || UAPMMOLibrary::NamesMatch(TargetName, Player->GetCharacterName())) { OutError = TEXT("차단할 수 없는 대상입니다."); return false; }

	FAPAccountSocialRecord& Record = FindOrAddAccount(Player->GetAccountId());
	if (bBlock)
	{
		if (ContainsName(Record.Blocked, TargetName)) { OutError = TEXT("이미 차단한 캐릭터입니다."); return false; }
		Record.Blocked.Add(TargetName);
		// Blocking ends the friendship and pending requests between both.
		if (ContainsName(Player->GetFriends(), TargetName))
		{
			FString Ignored;
			RemoveFriend(Player, TargetName, Ignored);
		}
		const FString AccountId = Player->GetAccountId();
		FriendRequests.RemoveAll([&AccountId, &TargetName](const FAPFriendRequestRecord& Request)
		{
			return (Request.FromAccountId == AccountId && UAPMMOLibrary::NamesMatch(Request.ToName, TargetName))
				|| (Request.ToAccountId == AccountId && UAPMMOLibrary::NamesMatch(Request.FromName, TargetName));
		});
		UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("%s 님을 차단했습니다."), *TargetName));
	}
	else
	{
		if (!ContainsName(Record.Blocked, TargetName)) { OutError = TEXT("차단 목록에 없는 캐릭터입니다."); return false; }
		RemoveName(Record.Blocked, TargetName);
		UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("%s 님의 차단을 해제했습니다."), *TargetName));
	}
	Save();
	PushSnapshot(Player);
	return true;
}

bool UAPSocialDirectorySubsystem::IsBlocking(const FString& AccountId, const FString& OtherName)
{
	Load();
	const FAPAccountSocialRecord* Record = FindAccount(AccountId);
	return Record && ContainsName(Record->Blocked, OtherName);
}

// ------------------------------------------------------------------ town stops

bool UAPSocialDirectorySubsystem::UnlockTownStop(AAPPlayerState* Player, FName StopId)
{
	Load();
	if (!Player || StopId.IsNone()) return false;
	FAPAccountSocialRecord& Record = FindOrAddAccount(Player->GetAccountId());
	if (Record.UnlockedTownStops.Contains(StopId)) return false;
	Record.UnlockedTownStops.Add(StopId);
	Save();
	PushSnapshot(Player);
	return true;
}

bool UAPSocialDirectorySubsystem::IsTownStopUnlocked(const AAPPlayerState* Player, FName StopId)
{
	Load();
	const FAPAccountSocialRecord* Record = Player ? FindAccount(Player->GetAccountId()) : nullptr;
	return Record && Record->UnlockedTownStops.Contains(StopId);
}
