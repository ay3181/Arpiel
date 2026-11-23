#include "Arpiel/UI/Inventory/APInventoryGridWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/UI/Inventory/APInventorySlotWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "GameFramework/PlayerController.h"

void UAPInventoryGridWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (PreviousPageButton) PreviousPageButton->OnClicked.AddUniqueDynamic(this, &ThisClass::PreviousPage);
	if (NextPageButton) NextPageButton->OnClicked.AddUniqueDynamic(this, &ThisClass::NextPage);
	if (AAPPlayerState* PlayerState = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<AAPPlayerState>() : nullptr) SetInventoryComponent(PlayerState->GetInventory());
}
void UAPInventoryGridWidget::NativeDestruct()
{
	if (Inventory.IsValid()) Inventory->OnInventoryChanged.RemoveAll(this);
	Inventory.Reset(); Super::NativeDestruct();
}
void UAPInventoryGridWidget::SetInventoryComponent(UAPInventoryComponent* InInventory)
{
	if (Inventory.Get() == InInventory) return;
	if (Inventory.IsValid()) Inventory->OnInventoryChanged.RemoveAll(this);
	Inventory = InInventory;
	if (Inventory.IsValid()) Inventory->OnInventoryChanged.AddUObject(this, &ThisClass::HandleInventoryChanged);
	RefreshSlots();
}
void UAPInventoryGridWidget::SetActiveCategory(EAPItemCategory NewCategory) { ActiveCategory = NewCategory; CurrentPage = 0; RefreshSlots(); }
void UAPInventoryGridWidget::PreviousPage() { CurrentPage = FMath::Max(0, CurrentPage - 1); RefreshSlots(); }
void UAPInventoryGridWidget::NextPage() { CurrentPage = FMath::Min(GetPageCount() - 1, CurrentPage + 1); RefreshSlots(); }
void UAPInventoryGridWidget::EnsureSlotWidgets()
{
	// Rebuild only when the page layout or slot class changed; normal inventory updates reuse the widgets.
	const bool bLayoutValid = SlotWidgets.Num() == SlotsPerPage && SlotGrid->GetChildrenCount() == SlotsPerPage
		&& (SlotWidgets.IsEmpty() || (SlotWidgets[0] && SlotWidgets[0]->GetClass() == SlotWidgetClass.Get()));
	if (bLayoutValid) return;
	SlotGrid->ClearChildren();
	SlotWidgets.Reset();
	for (int32 LocalIndex = 0; LocalIndex < SlotsPerPage; ++LocalIndex)
	{
		UAPInventorySlotWidget* SlotWidget = CreateWidget<UAPInventorySlotWidget>(this, SlotWidgetClass);
		if (!SlotWidget) { SlotGrid->ClearChildren(); SlotWidgets.Reset(); return; }
		SlotWidget->OnSlotSelected.AddUObject(this, &ThisClass::HandleSlotSelected);
		if (UUniformGridSlot* GridSlot = SlotGrid->AddChildToUniformGrid(SlotWidget, LocalIndex / FMath::Max(1, SlotColumns), LocalIndex % FMath::Max(1, SlotColumns)))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
		SlotWidgets.Add(SlotWidget);
	}
}
void UAPInventoryGridWidget::RefreshSlots()
{
	if (!SlotGrid) return;
	if (!Inventory.IsValid()) { SlotGrid->ClearChildren(); SlotWidgets.Reset(); return; }
	if (!SlotWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("Inventory grid has no SlotWidgetClass. Assign WBP_InventorySlot in WBP_InventoryGrid Class Defaults."));
		return;
	}
	EnsureSlotWidgets();
	CurrentPage = FMath::Clamp(CurrentPage, 0, GetPageCount() - 1);
	const int32 Capacity = Inventory->GetSlotCapacity(ActiveCategory);
	const int32 FirstSlotIndex = CurrentPage * SlotsPerPage;
	for (int32 LocalIndex = 0; LocalIndex < SlotWidgets.Num(); ++LocalIndex)
	{
		const int32 SlotIndex = FirstSlotIndex + LocalIndex;
		const bool bAvailable = SlotIndex < Capacity;
		if (UAPInventorySlotWidget* SlotWidget = SlotWidgets[LocalIndex])
			SlotWidget->SetSlotData(ActiveCategory, SlotIndex, bAvailable ? Inventory->GetSlot(ActiveCategory, SlotIndex) : FAPItemSlot(), bAvailable);
	}
	UpdatePagination();
}
void UAPInventoryGridWidget::HandleInventoryChanged() { RefreshSlots(); }
void UAPInventoryGridWidget::HandleSlotSelected(EAPItemCategory Category, int32 SlotIndex) { OnSlotSelected.Broadcast(Category, SlotIndex); }
int32 UAPInventoryGridWidget::GetPageCount() const
{
	return Inventory.IsValid() ? FMath::Max(1, FMath::DivideAndRoundUp(Inventory->GetSlotCapacity(ActiveCategory), FMath::Max(1, SlotsPerPage))) : 1;
}
void UAPInventoryGridWidget::UpdatePagination()
{
	const int32 PageCount = GetPageCount();
	if (PreviousPageButton) PreviousPageButton->SetIsEnabled(CurrentPage > 0);
	if (NextPageButton) NextPageButton->SetIsEnabled(CurrentPage < PageCount - 1);
	if (PageText) PageText->SetText(FText::Format(FText::FromString(TEXT("<  {0}  >")), CurrentPage + 1));
}
