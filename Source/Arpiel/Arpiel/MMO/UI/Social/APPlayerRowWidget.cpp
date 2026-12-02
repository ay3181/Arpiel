#include "Arpiel/MMO/UI/Social/APPlayerRowWidget.h"

#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Arpiel/UI/Common/APUILibrary.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"

void UAPPlayerRowWidget::FillPanel(UUserWidget* Owner, UPanelWidget* Panel, TSubclassOf<UAPPlayerRowWidget> RowClass, const TArray<FAPPlayerRowData>& Rows, EAPPlayerMenuContext InContext)
{
	if (!Owner || !Panel) return;
	Panel->ClearChildren();
	if (!RowClass) return;
	for (const FAPPlayerRowData& Data : Rows)
	{
		if (UAPPlayerRowWidget* Row = CreateWidget<UAPPlayerRowWidget>(Owner, RowClass))
		{
			Row->SetRowData(Data, InContext);
			Panel->AddChild(Row);
		}
	}
}

void UAPPlayerRowWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (CancelButton) CancelButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCancel);
	if (ConfirmButton) ConfirmButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleConfirm);
	if (AcceptButton) AcceptButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAccept);
	if (DeclineButton) DeclineButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleDecline);
	if (RowButton) RowButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRowClicked);
	Apply();
}

void UAPPlayerRowWidget::SetRowData(const FAPPlayerRowData& InData, EAPPlayerMenuContext InContext)
{
	RowData = InData;
	Context = InContext;
	Apply();
	OnRowDataSet(RowData, Context);
}

void UAPPlayerRowWidget::Apply()
{
	const bool bShowsOnline = Context == EAPPlayerMenuContext::Friend || Context == EAPPlayerMenuContext::GuildMember;
	if (OnlineImage) OnlineImage->SetColorAndOpacity(RowData.bOnline ? OnlineColor : OfflineColor);
	if (WeaponIconImage) UAPUILibrary::SetImageTexture(WeaponIconImage, UAPUILibrary::GetWeaponIcon(RowData.CharacterRow), false);
	if (HeadImage) UAPUILibrary::SetImageTexture(HeadImage, UAPUILibrary::GetHeadPortrait(RowData.CharacterRow), false);
	if (LevelText) LevelText->SetText(RowData.Level > 0 ? UAPUILibrary::FormatLevel(RowData.Level) : FText::FromString(TEXT("LV.-")));
	if (NameText) NameText->SetText(FText::FromString(RowData.Name));
	if (CombatPowerText) CombatPowerText->SetText(RowData.CombatPower > 0 ? FText::AsNumber(RowData.CombatPower) : FText::FromString(TEXT("-")));
	if (MessageText) MessageText->SetText(FText::FromString(RowData.Message));
	if (GuildRankText) GuildRankText->SetText(UAPUILibrary::GetGuildRankText(RowData.GuildRank));
	if (JoinDateText) JoinDateText->SetText(FText::FromString(RowData.JoinedDate));
	if (ContributionText) ContributionText->SetText(FText::AsNumber(RowData.Contribution));
	if (RankingText) RankingText->SetText(RowData.Ranking > 0 ? FText::AsNumber(RowData.Ranking) : FText::GetEmpty());
	if (CancelButton) CancelButton->SetVisibility(Context == EAPPlayerMenuContext::SentRequest ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	const bool bReceived = Context == EAPPlayerMenuContext::ReceivedRequest;
	if (ConfirmButton) ConfirmButton->SetVisibility(bReceived ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (AcceptButton) AcceptButton->SetVisibility(bReceived ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (DeclineButton) DeclineButton->SetVisibility(bReceived ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	SetRenderOpacity(bShowsOnline && !RowData.bOnline ? OfflineRowOpacity : 1.0f);
}

UAPSocialComponent* UAPPlayerRowWidget::GetSocial() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

void UAPPlayerRowWidget::OpenPlayerMenu()
{
	if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer())) PC->OpenPlayerContextMenu(RowData.Name, Context);
}

FReply UAPPlayerRowWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bOpenMenuOnRightClick && InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton && !RowData.Name.IsEmpty())
	{
		OpenPlayerMenu();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UAPPlayerRowWidget::HandleCancel()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->CancelFriendRequest(RowData.Name);
}

void UAPPlayerRowWidget::HandleConfirm()
{
	if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer())) PC->OpenFriendRequestReceivePopup(RowData.Name, RowData.Message);
}

void UAPPlayerRowWidget::HandleAccept()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->RespondToFriendRequest(RowData.Name, true);
}

void UAPPlayerRowWidget::HandleDecline()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->RespondToFriendRequest(RowData.Name, false);
}
