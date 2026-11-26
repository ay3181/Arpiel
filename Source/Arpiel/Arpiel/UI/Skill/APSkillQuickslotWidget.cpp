#include "Arpiel/UI/Skill/APSkillQuickslotWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APSkillQuickslotComponent.h"
#include "Arpiel/UI/Skill/APSkillQuickslotSlotWidget.h"
#include "Components/ProgressBar.h"
void UAPSkillQuickslotWidget::NativeConstruct() { Super::NativeConstruct(); if (AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>()) SetSkillQuickslotComponent(State->GetSkillQuickslots()); RefreshUltimateProgress(); }
void UAPSkillQuickslotWidget::NativeTick(const FGeometry& Geometry, float DeltaTime) { Super::NativeTick(Geometry, DeltaTime); RefreshUltimateProgress(); }
void UAPSkillQuickslotWidget::SetSkillQuickslotComponent(UAPSkillQuickslotComponent* InQuickslots) { Quickslots = InQuickslots; RefreshSlots(); }
void UAPSkillQuickslotWidget::RefreshUltimateProgress()
{
	if (!UltimateProgressBar) return;
	const AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	UltimateProgressBar->SetPercent(State ? State->GetUltimateGaugePercent() : 0.0f);
}
void UAPSkillQuickslotWidget::RefreshSlots()
{
	TArray<UAPSkillQuickslotSlotWidget*> Widgets{SlotA, SlotS, SlotD, SlotF, SlotQ, SlotW, SlotE, SlotR};
	static const TCHAR* Labels[] = {TEXT("A"), TEXT("S"), TEXT("D"), TEXT("F"), TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R")};
	for (int32 Index = 0; Index < Widgets.Num(); ++Index) if (Widgets[Index]) { Widgets[Index]->KeyLabel = FText::FromString(Labels[Index]); Widgets[Index]->SetSkillQuickslots(Quickslots.Get(), Index); }
	UAPSkillQuickslotSlotWidget* UltimateWidget = UltimateSlot ? UltimateSlot.Get() : SlotG.Get();
	if (UltimateWidget) { UltimateWidget->KeyLabel = FText::FromString(TEXT("G")); UltimateWidget->SetSkillQuickslots(Quickslots.Get(), INDEX_NONE, true); }
}
