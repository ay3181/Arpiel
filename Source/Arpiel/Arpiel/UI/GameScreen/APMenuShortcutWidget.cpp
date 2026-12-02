#include "Arpiel/UI/GameScreen/APMenuShortcutWidget.h"

#include "Arpiel/Controller/APPlayerController.h"
#include "Components/Button.h"

AAPPlayerController* UAPMenuShortcutWidget::GetAPController() const
{
	return Cast<AAPPlayerController>(GetOwningPlayer());
}

void UAPMenuShortcutWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (InventoryButton) InventoryButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleInventory);
	if (SkillButton) SkillButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSkill);
	if (CharacterButton) CharacterButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCharacter);
	if (QuestButton) QuestButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleQuest);
	if (PartyButton) PartyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleParty);
	if (PartyFinderButton) PartyFinderButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandlePartyFinder);
	if (GuildButton) GuildButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleGuild);
	if (FriendsButton) FriendsButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleFriends);
	if (UserListButton) UserListButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleUserList);
}

void UAPMenuShortcutWidget::HandleInventory() { if (AAPPlayerController* PC = GetAPController()) PC->ToggleInventory(); }
void UAPMenuShortcutWidget::HandleSkill() { if (AAPPlayerController* PC = GetAPController()) PC->ToggleSkillWindow(); }
void UAPMenuShortcutWidget::HandleCharacter() { if (AAPPlayerController* PC = GetAPController()) PC->ToggleCharacterWindow(); }
void UAPMenuShortcutWidget::HandleQuest() { if (AAPPlayerController* PC = GetAPController()) PC->ToggleQuestLog(); }
void UAPMenuShortcutWidget::HandleParty() { if (AAPPlayerController* PC = GetAPController()) PC->TogglePartyWindow(); }
void UAPMenuShortcutWidget::HandlePartyFinder() { if (AAPPlayerController* PC = GetAPController()) PC->TogglePartyFinder(); }
void UAPMenuShortcutWidget::HandleGuild() { if (AAPPlayerController* PC = GetAPController()) PC->ToggleGuildWindow(); }
void UAPMenuShortcutWidget::HandleFriends() { if (AAPPlayerController* PC = GetAPController()) PC->ToggleFriendsWindow(); }
void UAPMenuShortcutWidget::HandleUserList() { if (AAPPlayerController* PC = GetAPController()) PC->ToggleUserList(); }
