#include "Arpiel/UI/Quickslot/APQuickslotWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Item/APQuickslotComponent.h"
#include "Arpiel/UI/Quickslot/APQuickslotSlotWidget.h"
void UAPQuickslotWidget::NativeConstruct() { Super::NativeConstruct(); if (AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>()) SetQuickslotComponent(State->GetQuickslots()); }
void UAPQuickslotWidget::SetQuickslotComponent(UAPQuickslotComponent* InQuickslots) { Quickslots = InQuickslots; RefreshSlots(); }
void UAPQuickslotWidget::RefreshSlots() { TArray<UAPQuickslotSlotWidget*> Widgets{Slot1, Slot2, Slot3, Slot4}; for (int32 Index = 0; Index < Widgets.Num(); ++Index) if (Widgets[Index]) Widgets[Index]->SetQuickslot(Quickslots.Get(), Index); }
