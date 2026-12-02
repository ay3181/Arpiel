// Right-click menu on another player (character in the world, user list, friends, guild members ...):
// 프로필 보기 / 친구추가 / 귓속말 / 거래요청 / 차단 (+ 파티 초대, 길드 초대, 따라가기, 친구 삭제, 차단 해제).
// Buttons that make no sense for the target are collapsed automatically. Clicking outside closes the menu.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Social/APSocialTypes.h"
#include "APPlayerContextMenuWidget.generated.h"

class UButton;
class UTextBlock;
class AAPPlayerController;
class UAPSocialComponent;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPlayerContextMenuWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void SetTarget(const FString& InTargetName, EAPPlayerMenuContext InContext);
	UFUNCTION(BlueprintPure, Category = "Player Menu") FString GetTargetName() const { return TargetName; }
	UFUNCTION(BlueprintPure, Category = "Player Menu") EAPPlayerMenuContext GetMenuContext() const { return Context; }
	UFUNCTION(BlueprintPure, Category = "Player Menu") bool IsTargetOnline() const;

	UFUNCTION(BlueprintCallable, Category = "Player Menu") void ViewProfile();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void AddFriend();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void RemoveFriend();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void Whisper();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void RequestTrade();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void InviteToParty();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void InviteToGuild();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void Follow();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void Block();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void Unblock();
	UFUNCTION(BlueprintCallable, Category = "Player Menu") void CloseMenu();

	/** Called after the buttons were shown / hidden for the new target. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player Menu") void OnMenuOpened(const FString& InTargetName, EAPPlayerMenuContext InContext);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TargetNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ProfileButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AddFriendButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RemoveFriendButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> WhisperButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> TradeButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> PartyInviteButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> GuildInviteButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> FollowButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> BlockButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> UnblockButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;

	/** Close when the player clicks anywhere outside the menu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player Menu") bool bCloseOnOutsideClick = true;

private:
	AAPPlayerController* GetAPController() const;
	UAPSocialComponent* GetSocial() const;
	void RefreshButtons();
	UFUNCTION() void HandleProfile() { ViewProfile(); }
	UFUNCTION() void HandleAddFriend() { AddFriend(); }
	UFUNCTION() void HandleRemoveFriend() { RemoveFriend(); }
	UFUNCTION() void HandleWhisper() { Whisper(); }
	UFUNCTION() void HandleTrade() { RequestTrade(); }
	UFUNCTION() void HandlePartyInvite() { InviteToParty(); }
	UFUNCTION() void HandleGuildInvite() { InviteToGuild(); }
	UFUNCTION() void HandleFollow() { Follow(); }
	UFUNCTION() void HandleBlock() { Block(); }
	UFUNCTION() void HandleUnblock() { Unblock(); }
	UFUNCTION() void HandleClose() { CloseMenu(); }

	FString TargetName;
	EAPPlayerMenuContext Context = EAPPlayerMenuContext::World;
	/** Ignore the click that opened the menu until every mouse button was released once. */
	bool bOutsideClickArmed = false;
};
