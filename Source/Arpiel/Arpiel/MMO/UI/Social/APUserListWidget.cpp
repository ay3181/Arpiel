#include "Arpiel/MMO/UI/Social/APUserListWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/UI/Social/APPlayerRowWidget.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"

void UAPUserListWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (RefreshButton) RefreshButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRefresh);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	RefreshList();
}

void UAPUserListWidget::OnPushed_Implementation()
{
	Super::OnPushed_Implementation();
	RefreshList();
}

bool UAPUserListWidget::IsAvailableHere() const
{
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	return Self && !Self->IsInDungeonInstance();
}

TArray<FAPPlayerRowData> UAPUserListWidget::GetUsers() const
{
	TArray<FAPPlayerRowData> Result;
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	if (!IsAvailableHere()) return Result;
	for (const AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(this))
	{
		if (!Player || Player == Self || Player->IsInDungeonInstance()) continue;
		FAPPlayerRowData& Row = Result.AddDefaulted_GetRef();
		Row.Name = Player->GetCharacterName();
		Row.Level = Player->GetCharacterLevel();
		Row.CharacterRow = Player->GetCharacterRow();
		Row.CombatPower = FMath::RoundToInt(Player->GetCombatPower());
		Row.bOnline = true;
		Row.GuildRank = Player->GetGuildRank();
	}
	Result.Sort([](const FAPPlayerRowData& A, const FAPPlayerRowData& B) { return A.Name < B.Name; });
	return Result;
}

void UAPUserListWidget::RefreshList()
{
	const bool bAvailable = IsAvailableHere();
	const TArray<FAPPlayerRowData> Users = GetUsers();
	UAPPlayerRowWidget::FillPanel(this, ListPanel, RowWidgetClass, Users, EAPPlayerMenuContext::UserList);
	if (CountText) CountText->SetText(FText::FromString(FString::Printf(TEXT("%d명"), Users.Num())));
	if (EmptyText)
	{
		EmptyText->SetText(bAvailable ? NSLOCTEXT("UserList", "Empty", "주변에 다른 유저가 없습니다.") : NSLOCTEXT("UserList", "TownOnly", "유저 목록은 마을에서만 볼 수 있습니다."));
		EmptyText->SetVisibility(Users.Num() == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	OnUserListRefreshed(Users, bAvailable);
}
