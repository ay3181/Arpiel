#include "Arpiel/MMO/Core/APMMOLibrary.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/Social/APChatComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

TArray<AAPPlayerState*> UAPMMOLibrary::GetAllPlayers(const UObject* WorldContextObject)
{
	TArray<AAPPlayerState*> Result;
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!GameState) return Result;
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (AAPPlayerState* APState = Cast<AAPPlayerState>(PlayerState); IsValid(APState) && !APState->IsInactive())
		{
			Result.Add(APState);
		}
	}
	return Result;
}

bool UAPMMOLibrary::NamesMatch(const FString& A, const FString& B)
{
	const FString CompactA = A.Replace(TEXT(" "), TEXT(""));
	const FString CompactB = B.Replace(TEXT(" "), TEXT(""));
	return !CompactA.IsEmpty() && CompactA.Equals(CompactB, ESearchCase::IgnoreCase);
}

AAPPlayerState* UAPMMOLibrary::FindPlayerByName(const UObject* WorldContextObject, const FString& Name)
{
	const FString Wanted = Name.TrimStartAndEnd();
	if (Wanted.IsEmpty()) return nullptr;
	const TArray<AAPPlayerState*> Players = GetAllPlayers(WorldContextObject);
	for (AAPPlayerState* Player : Players) if (Player->GetCharacterName().Equals(Wanted, ESearchCase::IgnoreCase)) return Player;
	// "성이름" typed without the space.
	for (AAPPlayerState* Player : Players) if (NamesMatch(Player->GetCharacterName(), Wanted)) return Player;
	for (AAPPlayerState* Player : Players) if (Player->GetPlayerName().Equals(Wanted, ESearchCase::IgnoreCase)) return Player;
	// Allow given name only ("치유") when it is unique.
	AAPPlayerState* Unique = nullptr;
	for (AAPPlayerState* Player : Players)
	{
		if (Player->GetGivenNameText().ToString().Equals(Wanted, ESearchCase::IgnoreCase))
		{
			if (Unique) return nullptr;
			Unique = Player;
		}
	}
	return Unique;
}

TArray<AAPPlayerState*> UAPMMOLibrary::GetPartyMembers(const UObject* WorldContextObject, int32 PartyId)
{
	TArray<AAPPlayerState*> Result;
	if (PartyId == 0) return Result;
	for (AAPPlayerState* Player : GetAllPlayers(WorldContextObject)) if (Player->GetPartyId() == PartyId) Result.Add(Player);
	// Leader first, then by name, so every client shows the same order.
	Result.Sort([](const AAPPlayerState& A, const AAPPlayerState& B)
	{
		if (A.IsPartyLeader() != B.IsPartyLeader()) return A.IsPartyLeader();
		return A.GetCharacterName() < B.GetCharacterName();
	});
	return Result;
}

TArray<AAPPlayerState*> UAPMMOLibrary::GetPartyMembersInRange(AAPPlayerState* Player, const FVector& Location, float Radius)
{
	TArray<AAPPlayerState*> Result;
	if (!Player) return Result;
	TArray<AAPPlayerState*> Candidates = Player->IsInParty() ? GetPartyMembers(Player, Player->GetPartyId()) : TArray<AAPPlayerState*>{ Player };
	for (AAPPlayerState* Member : Candidates)
	{
		const APawn* Pawn = Member ? Member->GetPawn() : nullptr;
		if (!Pawn || Member->IsDead()) continue;
		if (Radius > 0.0f && FVector::DistSquared2D(Pawn->GetActorLocation(), Location) > FMath::Square(Radius)) continue;
		Result.Add(Member);
	}
	return Result;
}

TArray<AAPPlayerState*> UAPMMOLibrary::GetOnlineGuildMembers(const UObject* WorldContextObject, const FString& GuildName)
{
	TArray<AAPPlayerState*> Result;
	if (GuildName.IsEmpty()) return Result;
	for (AAPPlayerState* Player : GetAllPlayers(WorldContextObject)) if (Player->GetGuildName() == GuildName) Result.Add(Player);
	return Result;
}

bool UAPMMOLibrary::IsPlayerOnline(const UObject* WorldContextObject, const FString& Name)
{
	return FindPlayerByName(WorldContextObject, Name) != nullptr;
}

APlayerController* UAPMMOLibrary::GetController(const AAPPlayerState* PlayerState)
{
	return PlayerState ? PlayerState->GetPlayerController() : nullptr;
}

void UAPMMOLibrary::Notify(const AAPPlayerState* PlayerState, const FString& Text)
{
	Notify(GetController(PlayerState), Text);
}

void UAPMMOLibrary::Notify(APlayerController* Controller, const FString& Text)
{
	UAPChatComponent::SendSystemMessage(Controller, Text);
}

FString UAPMMOLibrary::EncodeOption(const FString& Value)
{
	FString Encoded;
	for (const TCHAR Character : Value) Encoded += FString::Printf(TEXT("%04X"), static_cast<uint32>(Character) & 0xFFFF);
	return Encoded;
}

FString UAPMMOLibrary::DecodeOption(const FString& Encoded)
{
	FString Decoded;
	for (int32 Index = 0; Index + 4 <= Encoded.Len(); Index += 4)
	{
		const uint32 Code = FParse::HexNumber(*Encoded.Mid(Index, 4));
		if (Code != 0) Decoded.AppendChar(static_cast<TCHAR>(Code));
	}
	return Decoded;
}
