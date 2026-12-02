#include "Arpiel/MMO/UI/Dungeon/APDungeonMapWidgets.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "Arpiel/MMO/UI/Dungeon/APDungeonWidgets.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

// ------------------------------------------------------------------ pin

void UAPDungeonMapButtonWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	// Designer preview: show the dungeon name.
	if (NameText && !DungeonId.IsNone())
	{
		FAPDungeonRow Row;
		NameText->SetText(UAPDungeonLibrary::GetDungeonRow(DungeonId, Row) ? Row.DisplayName : FText::FromName(DungeonId));
	}
}

void UAPDungeonMapButtonWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (MapButton) MapButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
	RefreshButton();
}

bool UAPDungeonMapButtonWidget::IsLocked() const
{
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	const FAPDungeonDifficulty First = UAPDungeonLibrary::GetDungeonDifficulty(DungeonId, 0);
	return Self && Self->GetCharacterLevel() < First.RequiredLevel;
}

void UAPDungeonMapButtonWidget::RefreshButton()
{
	FAPDungeonRow Row;
	const bool bHasRow = UAPDungeonLibrary::GetDungeonRow(DungeonId, Row);
	if (NameText) NameText->SetText(bHasRow ? Row.DisplayName : FText::FromName(DungeonId));
	const bool bLocked = IsLocked();
	if (LockedImage) LockedImage->SetVisibility(bLocked ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (SelectedHighlight) SelectedHighlight->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	OnButtonStateChanged(bSelected, bLocked);
}

void UAPDungeonMapButtonWidget::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	RefreshButton();
}

void UAPDungeonMapButtonWidget::HandleClicked()
{
	OnDungeonButtonClicked.Broadcast(DungeonId);
}

// ------------------------------------------------------------------ region map

void UAPDungeonRegionMapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	for (UAPDungeonMapButtonWidget* Button : GetDungeonButtons())
	{
		Button->OnDungeonButtonClicked.AddUniqueDynamic(this, &ThisClass::HandleButtonClicked);
	}
	SetSelectedDungeon(SelectedDungeon);
}

TArray<UAPDungeonMapButtonWidget*> UAPDungeonRegionMapWidget::GetDungeonButtons() const
{
	TArray<UAPDungeonMapButtonWidget*> Result;
	if (!WidgetTree) return Result;
	WidgetTree->ForEachWidget([&Result](UWidget* Widget)
	{
		if (UAPDungeonMapButtonWidget* Button = Cast<UAPDungeonMapButtonWidget>(Widget)) Result.Add(Button);
	});
	return Result;
}

void UAPDungeonRegionMapWidget::SetOwnerEntry(UAPDungeonEntryWidget* InOwner)
{
	OwnerEntry = InOwner;
}

void UAPDungeonRegionMapWidget::SetSelectedDungeon(FName InDungeonId)
{
	SelectedDungeon = InDungeonId;
	for (UAPDungeonMapButtonWidget* Button : GetDungeonButtons()) Button->SetSelected(!InDungeonId.IsNone() && Button->DungeonId == InDungeonId);
}

void UAPDungeonRegionMapWidget::HandleButtonClicked(FName InDungeonId)
{
	SetSelectedDungeon(InDungeonId);
	if (UAPDungeonEntryWidget* Entry = OwnerEntry.Get()) Entry->SelectDungeon(InDungeonId);
	OnMapDungeonSelected(InDungeonId);
}
