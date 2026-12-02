#include "Arpiel/MMO/UI/Characters/APCharacterSelectWidget.h"

#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Persistence/APPersistenceLibrary.h"
#include "Arpiel/MMO/UI/Characters/APCharacterCardWidget.h"
#include "Arpiel/MMO/UI/Characters/APCharacterPhotoButton.h"
#include "Arpiel/UI/Common/APUILibrary.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Arpiel/MMO/UI/Characters/APCharacterCreateWidget.h"
#include "Misc/PackageName.h"

void UAPCharacterSelectWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (StartGame) StartGame->OnClicked.AddUniqueDynamic(this, &UAPCharacterSelectWidget::HandleStartGameClicked);
	if (CreateButton) CreateButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCreateClicked);
	if (BackButton) BackButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleBackClicked);
	if (RepresentativeButton) RepresentativeButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRepresentativeClicked);
	if (ErrorText) ErrorText->SetText(FText::GetEmpty());
	UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	if (UAPCharacterRoster* Roster = GameInstance ? GameInstance->GetSubsystem<UAPCharacterRoster>() : nullptr)
	{
		Roster->OnRosterChanged.AddUniqueDynamic(this, &UAPCharacterSelectWidget::HandleRosterChanged);
		const TArray<FAPCharacterSlot> Slots = Roster->GetSlots();
		UpdateStartGameVisibility(Slots);
		const int32 FirstOccupied = Roster->GetRepresentativeSlot();
		if (FirstOccupied != INDEX_NONE) ClickSlot(FirstOccupied);
		else ClickSlot(0);
	}
	else UpdateStartGameVisibility({});
	RefreshPhotoGrid();
	OnSlotsChanged();
}

void UAPCharacterSelectWidget::NativeDestruct()
{
	if (StartGame) StartGame->OnClicked.RemoveDynamic(this, &UAPCharacterSelectWidget::HandleStartGameClicked);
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
		RefreshCardSelection();
		if (StartGame) StartGame->SetIsEnabled(false);
		if (RepresentativeButton) RepresentativeButton->SetIsEnabled(false);
		const UAPGameInstance* Instance = GetGameInstance<UAPGameInstance>();
		if (UDataTable* Table = Instance ? Instance->GetCharacterTable() : nullptr)
		{
			for (FName RowName : Table->GetRowNames())
			{
				const auto* Data = Table->FindRow<FPlayerCharacterDataRow>(RowName, TEXT("EmptyPreview"));
				if (Data && Data->CharacterClass == EAPCharacterClass::Mage)
				{
					FDataTableRowHandle Row; Row.DataTable = Table; Row.RowName = RowName;
					UAPUILibrary::ApplyCharacterPreview(this, Row, PreviewActorTag);
					break;
				}
			}
		}
		OnEmptySlotSelected(Index);
		return;
	}
	if (Roster->SelectCharacter(Index))
	{
		SelectedSlot = Index;
		UAPUILibrary::ApplyCharacterPreview(this, CharacterInfo.CharacterRow, PreviewActorTag);
		OnCharacterSelected(Index, CharacterInfo);
	}
	RefreshCardSelection();
	if (StartGame) StartGame->SetIsEnabled(true);
	if (RepresentativeButton) RepresentativeButton->SetIsEnabled(true);
}

void UAPCharacterSelectWidget::RefreshCardSelection()
{
	if (!PhotoGrid) return;
	for (UWidget* Child : PhotoGrid->GetAllChildren())
	{
		if (UAPCharacterCardWidget* Card = Cast<UAPCharacterCardWidget>(Child)) Card->SetSelected(Card->GetCardIndex() == SelectedSlot);
	}
}

bool UAPCharacterSelectWidget::RequestCreation()
{
	UAPCharacterRoster* Roster = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPCharacterRoster>() : nullptr;
	FAPCharacterSlot CharacterInfo;
	if (!Roster) return false;
	if (!Roster->GetSlot(SelectedSlot, CharacterInfo) || CharacterInfo.bOccupied)
	{
		const int32 EmptySlot = Roster->GetSlots().IndexOfByPredicate([](const FAPCharacterSlot& Entry) { return !Entry.bOccupied; });
		if (EmptySlot == INDEX_NONE) return false;
		ClickSlot(EmptySlot);
	}
	if (CreateWidgetClass)
	{
		if (CreationWidget && CreationWidget->IsInViewport()) return true;
		CreationWidget = CreateWidget<UAPCharacterCreateWidget>(GetOwningPlayer(), CreateWidgetClass);
		if (!CreationWidget) return false;
		CreationWidget->SetTargetSlot(SelectedSlot);
		CreationWidget->SetReturnWidget(this);
		CreationWidget->AddToViewport(10);
		SetVisibility(ESlateVisibility::Collapsed);
	}
	OnCreationRequested(SelectedSlot);
	return true;
}

bool UAPCharacterSelectWidget::EnterGame(FName TownMap)
{
	UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	UAPCharacterRoster* Roster = GameInstance ? GameInstance->GetSubsystem<UAPCharacterRoster>() : nullptr;
	FAPCharacterSlot CharacterInfo;
	if (!Roster || !Roster->GetSlot(SelectedSlot, CharacterInfo) || !CharacterInfo.bOccupied) return false;
	if (!Roster->SelectCharacter(SelectedSlot)) return false;
	FAPPlayerSaveData SaveData;
	FName Destination = TownMap;
	if (UAPPersistenceLibrary::LoadPlayerData(GameInstance->GetActiveCharacterAccountId(), SaveData)
		&& !SaveData.LastMapName.IsEmpty() && FPackageName::DoesPackageExist(SaveData.LastMapName))
	{
		Destination = FName(*SaveData.LastMapName);
	}
	if (Destination.IsNone()) return false;
	GameInstance->ReturnToOfflineMap(Destination);
	return true;
}

void UAPCharacterSelectWidget::HandleStartGameClicked()
{
	const TSoftObjectPtr<UWorld>& TownMap = GetDefault<UAPMMOSettings>()->TownMap;
	if (!EnterGame(TownMap.IsNull() ? NAME_None : FName(*TownMap.ToSoftObjectPath().GetLongPackageName())) && ErrorText)
		ErrorText->SetText(NSLOCTEXT("CharacterSelect", "CannotEnter", "캐릭터 선택과 마을 맵 설정을 확인해 주세요."));
}

void UAPCharacterSelectWidget::HandleCreateClicked()
{
	const bool bOpened = RequestCreation();
	if (ErrorText) ErrorText->SetText(bOpened ? FText::GetEmpty() : NSLOCTEXT("CharacterSelect", "NoFreeSlot", "생성할 수 있는 빈 슬롯이 없습니다."));
}

void UAPCharacterSelectWidget::HandleBackClicked()
{
	if (ReturnWidget.IsValid()) ReturnWidget->SetVisibility(ESlateVisibility::Visible);
	CloseWindow();
}

void UAPCharacterSelectWidget::HandleRepresentativeClicked()
{
	UAPCharacterRoster* Roster = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPCharacterRoster>() : nullptr;
	const bool bSaved = Roster && Roster->SetRepresentativeSlot(SelectedSlot);
	if (ErrorText) ErrorText->SetText(bSaved ? FText::GetEmpty() : NSLOCTEXT("CharacterSelect", "RepresentativeFailed", "대표 캐릭터를 저장하지 못했습니다."));
}

void UAPCharacterSelectWidget::HandleRosterChanged()
{
	const TArray<FAPCharacterSlot> Slots = GetCharacterSlots();
	UpdateStartGameVisibility(Slots);
	RefreshPhotoGrid();
	OnSlotsChanged();
	if (Slots.IsValidIndex(SelectedSlot) && Slots[SelectedSlot].bOccupied)
	{
		ClickSlot(SelectedSlot);
	}
}

void UAPCharacterSelectWidget::UpdateStartGameVisibility(const TArray<FAPCharacterSlot>& Slots)
{
	if (!StartGame) return;
	const bool bHasCharacter = Slots.ContainsByPredicate([](const FAPCharacterSlot& Entry) { return Entry.bOccupied; });
	StartGame->SetVisibility(bHasCharacter ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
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
	UAPCharacterRoster* Roster = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPCharacterRoster>() : nullptr;
	const int32 Representative = Roster ? Roster->GetRepresentativeSlot() : INDEX_NONE;
	if (CardWidgetClass)
	{
		const int32 Columns = FMath::Max(1, CardColumns);
		for (int32 Index = 0; Index < UAPCharacterRoster::SlotCount; ++Index)
		{
			const FAPCharacterSlot* Entry = Entries.IsValidIndex(Index) ? &Entries[Index] : nullptr;
			const bool bOccupied = Entry && Entry->bOccupied;
			UAPCharacterCardWidget* Card = CreateWidget<UAPCharacterCardWidget>(this, CardWidgetClass);
			if (!Card) continue;
			Card->SetCard(Index, bOccupied ? Entry->CharacterRow : FDataTableRowHandle(),
				bOccupied ? FText::FromString(Entry->FamilyName + TEXT(" ") + Entry->GivenName) : NSLOCTEXT("CharacterSelect", "Waiting", "입학 대기"),
				bOccupied ? UAPUILibrary::GetClassDisplayName(Entry->CharacterRow) : FText::GetEmpty(), !bOccupied);
			Card->SetSelected(Index == SelectedSlot);
			Card->SetRepresentative(bOccupied && Index == Representative);
			Card->OnCardClicked.AddUniqueDynamic(this, &UAPCharacterSelectWidget::HandlePhotoClicked);
			if (UUniformGridSlot* GridCell = PhotoGrid->AddChildToUniformGrid(Card, Index / Columns, Index % Columns))
			{
				GridCell->SetHorizontalAlignment(HAlign_Center);
				GridCell->SetVerticalAlignment(VAlign_Center);
			}
		}
		return;
	}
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
