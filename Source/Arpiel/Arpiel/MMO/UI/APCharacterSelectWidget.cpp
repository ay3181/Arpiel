#include "Arpiel/MMO/UI/APCharacterSelectWidget.h"

#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/MMO/UI/APCharacterPhotoButton.h"
#include "Components/UniformGridPanel.h"

void UAPCharacterSelectWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	if (UAPCharacterRoster* Roster = GameInstance ? GameInstance->GetSubsystem<UAPCharacterRoster>() : nullptr)
	{
		Roster->OnRosterChanged.AddUniqueDynamic(this, &UAPCharacterSelectWidget::HandleRosterChanged);
		const TArray<FAPCharacterSlot> Slots = Roster->GetSlots();
		const int32 FirstOccupied = Slots.IndexOfByPredicate([](const FAPCharacterSlot& Entry) { return Entry.bOccupied; });
		if (FirstOccupied != INDEX_NONE) ClickSlot(FirstOccupied);
		else OnEmptySlotSelected(INDEX_NONE);
	}
	RefreshPhotoGrid();
	OnSlotsChanged();
}

void UAPCharacterSelectWidget::NativeDestruct()
{
	if (GetGameInstance())
	{
		if (UAPCharacterRoster* Roster = GetGameInstance()->GetSubsystem<UAPCharacterRoster>())
			Roster->OnRosterChanged.RemoveDynamic(this, &UAPCharacterSelectWidget::HandleRosterChanged);
	}
	Super::NativeDestruct();
}

TArray<FAPCharacterSlot> UAPCharacterSelectWidget::GetCharacterSlots() const
{
	UAPCharacterRoster* Roster = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPCharacterRoster>() : nullptr;
	return Roster ? Roster->GetSlots() : TArray<FAPCharacterSlot>();
}

void UAPCharacterSelectWidget::ClickSlot(int32 Index)
{
	UAPCharacterRoster* Roster = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPCharacterRoster>() : nullptr;
	FAPCharacterSlot CharacterInfo;
	if (!Roster || !Roster->GetSlot(Index, CharacterInfo)) return;
	if (!CharacterInfo.bOccupied)
	{
		SelectedSlot = Index;
		OnEmptySlotSelected(Index);
		return;
	}
	if (Roster->SelectCharacter(Index))
	{
		SelectedSlot = Index;
		OnCharacterSelected(Index, CharacterInfo);
	}
}

bool UAPCharacterSelectWidget::RequestCreation()
{
	UAPCharacterRoster* Roster = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPCharacterRoster>() : nullptr;
	FAPCharacterSlot CharacterInfo;
	if (!Roster || !Roster->GetSlot(SelectedSlot, CharacterInfo) || CharacterInfo.bOccupied) return false;
	OnCreationRequested(SelectedSlot);
	return true;
}

bool UAPCharacterSelectWidget::EnterGame(FName TownMap)
{
	UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	UAPCharacterRoster* Roster = GameInstance ? GameInstance->GetSubsystem<UAPCharacterRoster>() : nullptr;
	FAPCharacterSlot CharacterInfo;
	if (!Roster || !Roster->GetSlot(SelectedSlot, CharacterInfo) || !CharacterInfo.bOccupied || TownMap.IsNone()) return false;
	if (!Roster->SelectCharacter(SelectedSlot)) return false;
	GameInstance->ReturnToOfflineMap(TownMap);
	return true;
}

void UAPCharacterSelectWidget::HandleRosterChanged()
{
	RefreshPhotoGrid();
	OnSlotsChanged();
	const TArray<FAPCharacterSlot> Slots = GetCharacterSlots();
	if (Slots.IsValidIndex(SelectedSlot) && Slots[SelectedSlot].bOccupied)
	{
		ClickSlot(SelectedSlot);
	}
}

void UAPCharacterSelectWidget::HandlePhotoClicked(int32 Index)
{
	ClickSlot(Index);
}

void UAPCharacterSelectWidget::RefreshPhotoGrid()
{
	if (!PhotoGrid || !WidgetTree) return;
	PhotoGrid->ClearChildren();
	const TArray<FAPCharacterSlot> Entries = GetCharacterSlots();
	for (int32 Index = 0; Index < UAPCharacterRoster::SlotCount; ++Index)
	{
		const FAPCharacterSlot* Entry = Entries.IsValidIndex(Index) ? &Entries[Index] : nullptr;
		UTexture2D* Photo = nullptr;
		FText Caption = NSLOCTEXT("CharacterSelect", "Waiting", "입학 대기");
		if (Entry && Entry->bOccupied)
		{
			Caption = FText::FromString(Entry->FamilyName + TEXT(" ") + Entry->GivenName);
			if (const FPlayerCharacterDataRow* Data = Entry->CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("RefreshPhotoGrid")))
			{
				Photo = !Data->CertificatePortrait.IsNull() ? Data->CertificatePortrait.LoadSynchronous() : Data->Portrait.LoadSynchronous();
			}
		}
		if (UAPCharacterPhotoButton* Button = APCharacterPhotoGrid::AddCell(WidgetTree, PhotoGrid, Index, Photo, Caption))
		{
			Button->OnPhotoClicked.AddUniqueDynamic(this, &UAPCharacterSelectWidget::HandlePhotoClicked);
		}
	}
}
