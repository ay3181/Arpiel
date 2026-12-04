#include "Arpiel/MMO/Persistence/APPersistenceLibrary.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Kismet/GameplayStatics.h"

void UAPPersistenceLibrary::FixLegacyCharacterRow(FDataTableRowHandle& CharacterRow)
{
	// Old row name -> current row name
	if (CharacterRow.RowName == FName(TEXT("Miyu"))) CharacterRow.RowName = FName(TEXT("Chiyo"));
}

FString UAPPersistenceLibrary::MakeSlotName(const FString& AccountId)
{
	FString Safe;
	for (const TCHAR Character : AccountId.Left(64))
	{
		Safe.AppendChar(FChar::IsAlnum(Character) || Character == TEXT('_') || Character == TEXT('-') ? Character : TEXT('_'));
	}
	return GetDefault<UAPMMOSettings>()->PlayerSaveSlotPrefix + Safe;
}

bool UAPPersistenceLibrary::SavePlayer(AAPPlayerState* PlayerState)
{
	if (!PlayerState || !PlayerState->HasAuthority() || PlayerState->GetAccountId().IsEmpty()) return false;
	UAPPlayerSaveGame* SaveGame = Cast<UAPPlayerSaveGame>(UGameplayStatics::CreateSaveGameObject(UAPPlayerSaveGame::StaticClass()));
	if (!SaveGame) return false;
	FAPPlayerSaveData PreviousData;
	const bool bTutorialWasCompleted = LoadPlayerData(PlayerState->GetAccountId(), PreviousData) && PreviousData.bTutorialCompleted;
	PlayerState->ExportSaveData(SaveGame->Data);
	SaveGame->Data.bTutorialCompleted |= bTutorialWasCompleted;
	if (SaveGame->Data.bHasLastLocation && PlayerState->GetWorld())
		SaveGame->Data.LastMapName = PlayerState->GetWorld()->GetOutermost()->GetName();
	return UGameplayStatics::SaveGameToSlot(SaveGame, MakeSlotName(PlayerState->GetAccountId()), 0);
}

bool UAPPersistenceLibrary::MarkTutorialCompleted(AAPPlayerState* PlayerState)
{
	if (!PlayerState || !PlayerState->HasAuthority() || PlayerState->GetAccountId().IsEmpty()) return false;
	FAPPlayerSaveData SaveData;
	LoadPlayerData(PlayerState->GetAccountId(), SaveData);
	PlayerState->ExportSaveData(SaveData);
	SaveData.bTutorialCompleted = true;
	UAPPlayerSaveGame* SaveGame = Cast<UAPPlayerSaveGame>(UGameplayStatics::CreateSaveGameObject(UAPPlayerSaveGame::StaticClass()));
	if (!SaveGame) return false;
	SaveGame->Data = MoveTemp(SaveData);
	return UGameplayStatics::SaveGameToSlot(SaveGame, MakeSlotName(PlayerState->GetAccountId()), 0);
}

bool UAPPersistenceLibrary::LoadPlayerData(const FString& AccountId, FAPPlayerSaveData& OutData)
{
	if (AccountId.IsEmpty()) return false;
	const FString SlotName = MakeSlotName(AccountId);
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, 0)) return false;
	const UAPPlayerSaveGame* SaveGame = Cast<UAPPlayerSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!SaveGame) return false;
	OutData = SaveGame->Data;
	FixLegacyCharacterRow(OutData.CharacterRow);
	return true;
}

bool UAPPersistenceLibrary::HasSave(const FString& AccountId)
{
	return !AccountId.IsEmpty() && UGameplayStatics::DoesSaveGameExist(MakeSlotName(AccountId), 0);
}
