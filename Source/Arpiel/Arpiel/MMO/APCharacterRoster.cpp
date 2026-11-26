#include "Arpiel/MMO/APCharacterRoster.h"

#include "Arpiel/Character/Player/PlayerCharacterData.h"
#include "Arpiel/Core/APGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/SecureHash.h"

FString UAPCharacterRoster::MakeRosterSaveSlot(const FString& AccountId) const
{
	return TEXT("APRoster_") + FMD5::HashAnsiString(*AccountId);
}

void UAPCharacterRoster::LoadForCurrentAccount()
{
	const UAPGameInstance* GameInstance = Cast<UAPGameInstance>(GetGameInstance());
	const FString AccountId = GameInstance ? GameInstance->GetAccountId() : FString();
	if (LoadedAccountId == AccountId && Slots.Num() == SlotCount) return;

	LoadedAccountId = AccountId;
	SelectedSlot = INDEX_NONE;
	Slots.Reset();
	Slots.SetNum(SlotCount);
	if (const UAPCharacterRosterSaveGame* Save = Cast<UAPCharacterRosterSaveGame>(UGameplayStatics::LoadGameFromSlot(MakeRosterSaveSlot(AccountId), 0)))
	{
		for (int32 Index = 0; Index < FMath::Min(SlotCount, Save->Slots.Num()); ++Index) Slots[Index] = Save->Slots[Index];
	}
	OnRosterChanged.Broadcast();
}

TArray<FAPCharacterSlot> UAPCharacterRoster::GetSlots()
{
	LoadForCurrentAccount();
	return Slots;
}

bool UAPCharacterRoster::GetSlot(int32 Index, FAPCharacterSlot& OutSlot)
{
	LoadForCurrentAccount();
	if (!Slots.IsValidIndex(Index)) return false;
	OutSlot = Slots[Index];
	return true;
}

bool UAPCharacterRoster::CreateCharacter(int32 Index, FDataTableRowHandle CharacterRow, const FString& FamilyName, const FString& GivenName, FText& OutError)
{
	LoadForCurrentAccount();
	if (!Slots.IsValidIndex(Index) || Slots[Index].bOccupied)
	{
		OutError = NSLOCTEXT("CharacterCreate", "InvalidSlot", "사용할 수 없는 캐릭터 칸입니다.");
		return false;
	}
	const UAPGameInstance* GameInstance = Cast<UAPGameInstance>(GetGameInstance());
	const FPlayerCharacterDataRow* Row = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("CreateCharacter"));
	if (!GameInstance || CharacterRow.DataTable != GameInstance->GetCharacterTable() || !Row || Row->CharacterClass == EAPCharacterClass::None)
	{
		OutError = NSLOCTEXT("CharacterCreate", "InvalidClass", "직업을 선택해 주세요.");
		return false;
	}
	const FString TrimmedFamily = FamilyName.TrimStartAndEnd();
	const FString TrimmedGiven = GivenName.TrimStartAndEnd();
	if (TrimmedFamily.IsEmpty() || TrimmedGiven.IsEmpty() || TrimmedFamily.Len() > 12 || TrimmedGiven.Len() > 12)
	{
		OutError = NSLOCTEXT("CharacterCreate", "InvalidName", "성·이름을 각각 1~12자로 입력해 주세요.");
		return false;
	}
	for (const FAPCharacterSlot& Existing : Slots)
	{
		if (Existing.bOccupied && Existing.FamilyName == TrimmedFamily && Existing.GivenName == TrimmedGiven)
		{
			OutError = NSLOCTEXT("CharacterCreate", "DuplicateName", "이미 사용 중인 이름입니다.");
			return false;
		}
	}

	FAPCharacterSlot NewSlot;
	NewSlot.bOccupied = true;
	NewSlot.FamilyName = TrimmedFamily;
	NewSlot.GivenName = TrimmedGiven;
	NewSlot.CharacterRow = CharacterRow;
	UAPCharacterRosterSaveGame* Save = Cast<UAPCharacterRosterSaveGame>(UGameplayStatics::CreateSaveGameObject(UAPCharacterRosterSaveGame::StaticClass()));
	if (!Save)
	{
		OutError = NSLOCTEXT("CharacterCreate", "SaveFailed", "캐릭터를 저장하지 못했습니다.");
		return false;
	}
	Save->Slots = Slots;
	Save->Slots[Index] = NewSlot;
	if (!UGameplayStatics::SaveGameToSlot(Save, MakeRosterSaveSlot(LoadedAccountId), 0))
	{
		OutError = NSLOCTEXT("CharacterCreate", "SaveFailed", "캐릭터를 저장하지 못했습니다.");
		return false;
	}
	Slots[Index] = NewSlot;
	SelectCharacter(Index);
	OnRosterChanged.Broadcast();
	OutError = FText::GetEmpty();
	return true;
}

bool UAPCharacterRoster::SelectCharacter(int32 Index)
{
	LoadForCurrentAccount();
	if (!Slots.IsValidIndex(Index) || !Slots[Index].bOccupied) return false;
	UAPGameInstance* GameInstance = Cast<UAPGameInstance>(GetGameInstance());
	if (!GameInstance) return false;
	const FAPCharacterSlot& Slot = Slots[Index];
	GameInstance->ClearPendingPlayerState();
	GameInstance->SetPlayerName(Slot.FamilyName, Slot.GivenName);
	GameInstance->SetSelectedPlayerCharacterData(Slot.CharacterRow);
	GameInstance->SetSelectedCharacterSlot(Index);
	SelectedSlot = Index;
	return true;
}
