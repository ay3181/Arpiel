#include "Arpiel/MMO/UI/Characters/APCharacterCardWidget.h"

#include "Arpiel/UI/Common/APUILibrary.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UAPCharacterCardWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (CardButton) CardButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
	if (DeleteButton) DeleteButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleDeleteClicked);
}

void UAPCharacterCardWidget::SetDeleteButtonVisible(bool bVisible)
{
	if (DeleteButton) DeleteButton->SetVisibility(bVisible && !bEmpty ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UAPCharacterCardWidget::SetCard(int32 InIndex, const FDataTableRowHandle& InCharacterRow, const FText& InName, const FText& InSubText, bool bInEmpty)
{
	CardIndex = InIndex;
	bEmpty = bInEmpty;
	SetDeleteButtonVisible(false);
	UTexture2D* Photo = bInEmpty ? EmptyPhoto.LoadSynchronous() : UAPUILibrary::GetCertificatePhoto(InCharacterRow);
	if (PhotoImage)
	{
		if (Photo) PhotoImage->SetBrushFromTexture(Photo);
		PhotoImage->SetVisibility(Photo ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
	if (WeaponIconImage) UAPUILibrary::SetImageTexture(WeaponIconImage, bInEmpty ? nullptr : UAPUILibrary::GetWeaponIcon(InCharacterRow), true);
	if (NameText) NameText->SetText(InName);
	if (SubText) SubText->SetText(InSubText);
	if (EmptyMark) EmptyMark->SetVisibility(bInEmpty ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	OnCardSet(InIndex, Photo, InName, bInEmpty);
}

void UAPCharacterCardWidget::SetSelected(bool bInSelected)
{
	if (SelectedHighlight) SelectedHighlight->SetVisibility(bInSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	OnCardSelectionChanged(bInSelected);
}

void UAPCharacterCardWidget::SetRepresentative(bool bRepresentative)
{
	if (RepresentativeMark) RepresentativeMark->SetVisibility(bRepresentative ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
