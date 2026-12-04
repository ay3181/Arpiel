#include "Arpiel/MMO/UI/Characters/APCharacterCreateWidget.h"

#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/UI/Characters/APCharacterCardWidget.h"
#include "Arpiel/MMO/UI/Characters/APCharacterSelectWidget.h"
#include "Arpiel/MMO/UI/Characters/APCharacterPhotoButton.h"
#include "Arpiel/UI/Common/APUILibrary.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "MediaPlayer.h"
#include "MediaSource.h"

void UAPCharacterCreateWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (CreateButton) CreateButton->OnClicked.AddUniqueDynamic(this, &ThisClass::CreateFromInput);
	if (BackButton) BackButton->OnClicked.AddUniqueDynamic(this, &ThisClass::GoBack);
	if (CheckNameButton) CheckNameButton->OnClicked.AddUniqueDynamic(this, &ThisClass::CheckNameFromInput);
	if (FamilyNameInput) FamilyNameInput->OnTextChanged.AddUniqueDynamic(this, &ThisClass::HandleNameChanged);
	if (GivenNameInput) GivenNameInput->OnTextChanged.AddUniqueDynamic(this, &ThisClass::HandleNameChanged);
	if (ErrorText) ErrorText->SetText(FText::GetEmpty());
	HandleNameChanged(FText::GetEmpty());
	const TArray<FDataTableRowHandle> Choices = GetClassChoices();
	if (ChosenRow.IsNull() && !Choices.IsEmpty())
	{
		const FDataTableRowHandle* Mage = Choices.FindByPredicate([](const FDataTableRowHandle& Row)
		{
			const auto* Data = Row.GetRow<FPlayerCharacterDataRow>(TEXT("DefaultClass"));
			return Data && Data->CharacterClass == EAPCharacterClass::Mage;
		});
		ChooseClass(Mage ? *Mage : Choices[0]);
	}
	else { RefreshPhotoGrid(); RefreshClassDetails(); }
}

void UAPCharacterCreateWidget::NativeDestruct()
{
	if (PreviewMediaPlayer) PreviewMediaPlayer->Close();
	Super::NativeDestruct();
}

void UAPCharacterCreateWidget::CreateFromInput()
{
	FText Error;
	const bool bCreated = Create(FamilyNameInput ? FamilyNameInput->GetText().ToString() : FString(),
		GivenNameInput ? GivenNameInput->GetText().ToString() : FString(), Error);
	if (ErrorText) ErrorText->SetText(Error);
	if (!bCreated) return;
	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	const FName TutorialMap = Settings && !Settings->TutorialMap.IsNull()
		? FName(*Settings->TutorialMap.ToSoftObjectPath().GetLongPackageName())
		: NAME_None;
	if (TutorialMap.IsNone())
	{
		if (ErrorText) ErrorText->SetText(NSLOCTEXT("CharacterCreate", "TutorialMapMissing", "튜토리얼 맵이 설정되지 않았습니다."));
		return;
	}
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>())
		GameInstance->ReturnToOfflineMap(TutorialMap);
}

void UAPCharacterCreateWidget::HandleNameChanged(const FText& Text)
{
	if (bSanitizingName) return;
	bSanitizingName = true;
	for (UEditableTextBox* Input : {FamilyNameInput.Get(), GivenNameInput.Get()})
	{
		if (!Input) continue;
		FString Clean;
		for (TCHAR Character : Input->GetText().ToString()) if (!FChar::IsWhitespace(Character)) Clean.AppendChar(Character);
		if (Clean != Input->GetText().ToString()) Input->SetText(FText::FromString(Clean));
	}
	bSanitizingName = false;
	RefreshNameAvailability();
}

void UAPCharacterCreateWidget::CheckNameFromInput()
{
	RefreshNameAvailability();
}

void UAPCharacterCreateWidget::RefreshNameAvailability()
{
	const FString Family = FamilyNameInput ? FamilyNameInput->GetText().ToString() : FString();
	const FString Given = GivenNameInput ? GivenNameInput->GetText().ToString() : FString();
	UAPCharacterRoster* Roster = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPCharacterRoster>() : nullptr;
	FText Message;
	const bool bAvailable = Roster && Roster->CheckNameAvailable(Family, Given, Message);
	if (NameCheckText) NameCheckText->SetText(Family.IsEmpty() && Given.IsEmpty() ? FText::GetEmpty() : Message);
	if (CreateButton) CreateButton->SetIsEnabled(bAvailable && !ChosenRow.IsNull());
}

void UAPCharacterCreateWidget::GoBack()
{
	if (ReturnWidget.IsValid()) ReturnWidget->SetVisibility(ESlateVisibility::Visible);
	if (UAPCharacterSelectWidget* Selection = Cast<UAPCharacterSelectWidget>(ReturnWidget.Get())) Selection->ClickSlot(Selection->GetSelectedSlot());
	CloseWindow();
}

void UAPCharacterCreateWidget::RefreshClassDetails()
{
	FPlayerCharacterDataRow Data;
	const bool bValid = !ChosenRow.IsNull() && GetChosenClass(Data);
	if (ClassNameText) ClassNameText->SetText(bValid ? UAPUILibrary::GetClassDisplayName(ChosenRow) : FText::GetEmpty());
	if (DescriptionText) DescriptionText->SetText(bValid ? Data.ClassDescription : FText::GetEmpty());
	if (StatsText) StatsText->SetText(bValid ? FText::FromString(FString::Printf(TEXT("체력 %.0f\n마력 %.0f\n물리 공격력 %.0f\n마법 공격력 %.0f\n방어력 %.0f"),
		Data.InitialHealth, Data.InitialMana, Data.InitialPhysicalAttack, Data.InitialMagicAttack, Data.InitialDefense)) : FText::GetEmpty());
	if (PortraitImage) UAPUILibrary::SetImageTexture(PortraitImage, bValid ? Data.Portrait.LoadSynchronous() : nullptr, false);
	if (PreviewMediaPlayer)
	{
		PreviewMediaPlayer->Close();
		PreviewMediaPlayer->SetLooping(true);
		if (bValid && !Data.ClassPreviewVideo.IsNull()) PreviewMediaPlayer->OpenSource(Data.ClassPreviewVideo.LoadSynchronous());
	}
	RefreshNameAvailability();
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
	RefreshClassDetails();
	UAPUILibrary::ApplyCharacterTitlePreview(this, Row, PreviewActorTag, true);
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
	OutError = FText::GetEmpty();
	if (!Roster) { OutError = NSLOCTEXT("CharacterCreate", "NoRoster", "캐릭터 목록을 불러올 수 없습니다."); return false; }
	if (TargetSlot == INDEX_NONE)
	{
		TargetSlot = Roster->GetSlots().IndexOfByPredicate([](const FAPCharacterSlot& Entry) { return !Entry.bOccupied; });
	}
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
	if (CardWidgetClass)
	{
		const int32 Columns = FMath::Max(1, CardColumns);
		for (int32 Index = 0; Index < Choices.Num(); ++Index)
		{
			const FDataTableRowHandle& Choice = Choices[Index];
			UAPCharacterCardWidget* Card = CreateWidget<UAPCharacterCardWidget>(this, CardWidgetClass);
			if (!Card) continue;
			const FText ClassName = UAPUILibrary::GetClassDisplayName(Choice);
			Card->SetCard(Index, Choice, ClassName.IsEmpty() ? FText::FromName(Choice.RowName) : ClassName, FText::GetEmpty(), false);
			Card->SetSelected(Choice.RowName == ChosenRow.RowName && Choice.DataTable == ChosenRow.DataTable);
			Card->SetRepresentative(false);
			Card->OnCardClicked.AddUniqueDynamic(this, &UAPCharacterCreateWidget::HandlePhotoClicked);
			if (UUniformGridSlot* GridCell = PhotoGrid->AddChildToUniformGrid(Card, Index / Columns, Index % Columns))
			{
				GridCell->SetHorizontalAlignment(HAlign_Center);
				GridCell->SetVerticalAlignment(VAlign_Center);
			}
		}
		return;
	}
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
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
