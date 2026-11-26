#include "Arpiel/MMO/UI/APCharacterCreateWidget.h"

#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/MMO/UI/APCharacterPhotoButton.h"
#include "Components/UniformGridPanel.h"

void UAPCharacterCreateWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshPhotoGrid();
}

TArray<FDataTableRowHandle> UAPCharacterCreateWidget::GetClassChoices() const
{
	TArray<FDataTableRowHandle> Choices;
	const UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	UDataTable* Table = GameInstance ? GameInstance->GetCharacterTable() : nullptr;
	if (!Table) return Choices;
	for (const FName RowName : Table->GetRowNames())
	{
		const FPlayerCharacterDataRow* Row = Table->FindRow<FPlayerCharacterDataRow>(RowName, TEXT("GetClassChoices"), false);
		if (Row && Row->CharacterClass != EAPCharacterClass::None)
		{
			FDataTableRowHandle Handle;
			Handle.DataTable = Table;
			Handle.RowName = RowName;
			Choices.Add(Handle);
		}
	}
	return Choices;
}

bool UAPCharacterCreateWidget::ChooseClass(FDataTableRowHandle Row)
{
	const UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	if (!GameInstance || Row.DataTable != GameInstance->GetCharacterTable()) return false;
	const FPlayerCharacterDataRow* Data = Row.GetRow<FPlayerCharacterDataRow>(TEXT("ChooseClass"));
	if (!Data || Data->CharacterClass == EAPCharacterClass::None) return false;
	ChosenRow = Row;
	RefreshPhotoGrid();
	OnClassChosen(Row, *Data);
	return true;
}

bool UAPCharacterCreateWidget::GetChosenClass(FPlayerCharacterDataRow& OutData) const
{
	if (const FPlayerCharacterDataRow* Data = ChosenRow.GetRow<FPlayerCharacterDataRow>(TEXT("GetChosenClass")))
	{
		OutData = *Data;
		return true;
	}
	return false;
}

bool UAPCharacterCreateWidget::Create(const FString& FamilyName, const FString& GivenName, FText& OutError)
{
	UAPCharacterRoster* Roster = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPCharacterRoster>() : nullptr;
	if (!Roster || !Roster->CreateCharacter(TargetSlot, ChosenRow, FamilyName, GivenName, OutError)) return false;
	OnCharacterCreated(TargetSlot);
	return true;
}

void UAPCharacterCreateWidget::HandlePhotoClicked(int32 Index)
{
	const TArray<FDataTableRowHandle> Choices = GetClassChoices();
	if (Choices.IsValidIndex(Index)) ChooseClass(Choices[Index]);
}

void UAPCharacterCreateWidget::RefreshPhotoGrid()
{
	if (!PhotoGrid || !WidgetTree) return;
	PhotoGrid->ClearChildren();
	const TArray<FDataTableRowHandle> Choices = GetClassChoices();
	for (int32 Index = 0; Index < UAPCharacterRoster::SlotCount; ++Index)
	{
		UTexture2D* Photo = nullptr;
		FText Caption = FText::GetEmpty();
		if (Choices.IsValidIndex(Index))
		{
			if (const FPlayerCharacterDataRow* Data = Choices[Index].GetRow<FPlayerCharacterDataRow>(TEXT("RefreshPhotoGrid")))
			{
				Photo = !Data->CertificatePortrait.IsNull() ? Data->CertificatePortrait.LoadSynchronous() : Data->Portrait.LoadSynchronous();
				Caption = Data->ClassDisplayName.IsEmpty() ? FText::FromName(Choices[Index].RowName) : Data->ClassDisplayName;
			}
		}
		if (UAPCharacterPhotoButton* Button = APCharacterPhotoGrid::AddCell(WidgetTree, PhotoGrid, Index, Photo, Caption))
		{
			Button->SetIsEnabled(Choices.IsValidIndex(Index));
			Button->OnPhotoClicked.AddUniqueDynamic(this, &UAPCharacterCreateWidget::HandlePhotoClicked);
		}
	}
}
