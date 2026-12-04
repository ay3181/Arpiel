#include "Arpiel/MMO/UI/Characters/APCharacterDeleteConfirmWidget.h"

#include "Components/EditableTextBox.h"
#include "Components/Button.h"

void UAPCharacterDeleteConfirmWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (NameInput) NameInput->OnTextChanged.AddUniqueDynamic(this, &ThisClass::HandleTextChanged);
	if (CancelButton) CancelButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCancelClicked);
	if (ConfirmButton) ConfirmButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleConfirmClicked);
	UpdateConfirmEnabled();
}

void UAPCharacterDeleteConfirmWidget::OpenForCharacter(const int32 SlotIndex, const FString& FullName)
{
	PendingSlotIndex = SlotIndex;
	ExpectedName = FullName;
	if (NameInput) NameInput->SetText(FText::GetEmpty());
	StopAllAnimations();
	SetVisibility(ESlateVisibility::Visible);
	AddToViewport(1000);
	if (NameInput)
	{
		NameInput->SetKeyboardFocus();
	}
	UpdateConfirmEnabled();
}

void UAPCharacterDeleteConfirmWidget::HandleTextChanged(const FText& Text)
{
	UpdateConfirmEnabled();
}

void UAPCharacterDeleteConfirmWidget::UpdateConfirmEnabled()
{
	if (!ConfirmButton || !NameInput) return;
	FString TypedName = NameInput->GetText().ToString();
	TypedName.TrimStartAndEndInline();
	ConfirmButton->SetIsEnabled(PendingSlotIndex != INDEX_NONE && TypedName == ExpectedName);
}

void UAPCharacterDeleteConfirmWidget::HandleConfirmClicked()
{
	if (PendingSlotIndex == INDEX_NONE || !ConfirmButton || !ConfirmButton->GetIsEnabled()) return;
	const int32 SlotIndex = PendingSlotIndex;
	PendingSlotIndex = INDEX_NONE;
	OnDeleteConfirmed.Broadcast(SlotIndex);
	CloseWindow();
}

void UAPCharacterDeleteConfirmWidget::HandleCancelClicked()
{
	PendingSlotIndex = INDEX_NONE;
	UpdateConfirmEnabled();
	CloseWindow();
}
