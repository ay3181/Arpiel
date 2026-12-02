#include "Arpiel/MMO/UI/Core/APLobbyWidget.h"

#include "Arpiel/Core/APGameInstance.h"
void UAPLobbyWidget::SetAccountId(const FString& AccountId)
{
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->SetAccountId(AccountId);
}

FString UAPLobbyWidget::GetAccountId() const
{
	const UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	return GameInstance ? GameInstance->GetAccountId() : FString();
}

void UAPLobbyWidget::SetCharacterName(const FString& FamilyName, const FString& GivenName)
{
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->SetPlayerName(FamilyName, GivenName);
}

void UAPLobbyWidget::HostGame(FName MapName)
{
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->HostListenServer(MapName);
}

void UAPLobbyWidget::JoinGame(const FString& Address)
{
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->JoinServer(Address);
}

void UAPLobbyWidget::PlayOffline(FName MapName)
{
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->ReturnToOfflineMap(MapName);
}
