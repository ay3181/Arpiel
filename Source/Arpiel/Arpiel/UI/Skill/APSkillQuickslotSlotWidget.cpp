#include "Arpiel/UI/Skill/APSkillQuickslotSlotWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APSkillQuickslotComponent.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"

void UAPSkillQuickslotSlotWidget::SetSkillQuickslots(UAPSkillQuickslotComponent* InQuickslots, int32 InSlotIndex, bool bInUltimateSlot)
{
	if (Quickslots.IsValid()) Quickslots->OnSkillQuickslotsChanged.RemoveAll(this);
	Quickslots = InQuickslots; SlotIndex = InSlotIndex; bUltimateSlot = bInUltimateSlot;
	if (Quickslots.IsValid()) Quickslots->OnSkillQuickslotsChanged.AddUObject(this, &ThisClass::Refresh);
	Refresh();
}
FReply UAPSkillQuickslotSlotWidget::NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton && Quickslots.IsValid())
	{
		if (bUltimateSlot) Quickslots->ClearUltimateSlot(); else Quickslots->ClearSlot(SlotIndex);
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(Geometry, MouseEvent);
}
void UAPSkillQuickslotSlotWidget::NativeDestruct() { if (Quickslots.IsValid()) Quickslots->OnSkillQuickslotsChanged.RemoveAll(this); Quickslots.Reset(); Super::NativeDestruct(); }
void UAPSkillQuickslotSlotWidget::NativeTick(const FGeometry& Geometry, float DeltaTime) { Super::NativeTick(Geometry, DeltaTime); Refresh(); }
void UAPSkillQuickslotSlotWidget::Refresh()
{
	if (KeyText) KeyText->SetText(KeyLabel);
	const AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	const FName SkillId = Quickslots.IsValid() ? (bUltimateSlot ? Quickslots->GetUltimateSkill() : Quickslots->GetSkill(SlotIndex)) : NAME_None;
	FAPSkillDataRow Skill;
	const bool bHasSkill = State && State->GetSkillData(SkillId, Skill);
	if (SkillIcon) { SkillIcon->SetBrushFromTexture(bHasSkill ? Skill.Icon : nullptr); SkillIcon->SetVisibility(bHasSkill ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); }
	const float Remaining = bHasSkill ? State->GetSkillCooldownRemaining(SkillId) : 0.0f;
	if (CooldownText) { CooldownText->SetText(Remaining > 0.0f ? FText::AsNumber(FMath::CeilToInt(Remaining)) : FText::GetEmpty()); CooldownText->SetVisibility(Remaining > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); }
	const bool bUltimateGaugeReady = State && State->IsUltimateGaugeFull();
	if (CooldownProgressBar)
	{
		CooldownProgressBar->SetPercent(bUltimateSlot ? (bUltimateGaugeReady ? 0.0f : 1.0f) : (bHasSkill ? State->GetSkillCooldownPercent(SkillId) : 0.0f));
		CooldownProgressBar->SetVisibility(bUltimateSlot ? (bHasSkill && !bUltimateGaugeReady ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden) : (Remaining > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden));
	}
	if (UltimateGaugeProgressBar) UltimateGaugeProgressBar->SetVisibility(ESlateVisibility::Hidden);
}
