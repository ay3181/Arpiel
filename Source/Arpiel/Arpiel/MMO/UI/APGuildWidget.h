// Guild window base. The roster (offline members included) arrives in OnRosterReceived.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/APSocialComponent.h"
#include "APGuildWidget.generated.h"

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

	UFUNCTION(BlueprintImplementableEvent, Category = "Guild") void OnRosterReceived(const FString& Notice, const TArray<FAPGuildRosterEntry>& Roster);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UAPSocialComponent* GetSocial() const;
	UFUNCTION() void HandleRoster(const FString& Notice, const TArray<FAPGuildRosterEntry>& Roster) { OnRosterReceived(Notice, Roster); }
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPFriendsWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Friends") void AddFriend(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Friends") void RemoveFriend(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Friends") void InviteToParty(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Friends") void Whisper(const FString& Name, const FString& Message);
	UFUNCTION(BlueprintPure, Category = "Friends") TArray<FAPFriendEntry> GetEntries() const;

	/** Fired when the list or someone's online state changed (checked twice per second). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Friends") void OnFriendsRefreshed(const TArray<FAPFriendEntry>& Entries);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UAPSocialComponent* GetSocial() const;
	FString LastSignature;
	float RefreshElapsed = 0.0f;
};
