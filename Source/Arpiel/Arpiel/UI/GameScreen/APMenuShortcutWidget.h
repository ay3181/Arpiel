// Bottom-right shortcut bar (inventory, skills, character, quest, party, guild, friends, user list ...).
// Name the buttons below in the WBP; missing buttons are simply skipped.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APMenuShortcutWidget.generated.h"

class UButton;
class AAPPlayerController;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPMenuShortcutWidget : public UAPUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> InventoryButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SkillButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CharacterButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> QuestButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> PartyButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> PartyFinderButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> GuildButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> FriendsButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> UserListButton;

	UFUNCTION(BlueprintPure, Category = "UI") AAPPlayerController* GetAPController() const;

private:
	UFUNCTION() void HandleInventory();
	UFUNCTION() void HandleSkill();
	UFUNCTION() void HandleCharacter();
	UFUNCTION() void HandleQuest();
	UFUNCTION() void HandleParty();
	UFUNCTION() void HandlePartyFinder();
	UFUNCTION() void HandleGuild();
	UFUNCTION() void HandleFriends();
	UFUNCTION() void HandleUserList();
};
