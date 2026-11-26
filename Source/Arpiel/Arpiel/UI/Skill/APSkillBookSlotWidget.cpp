#include "Arpiel/UI/Skill/APSkillBookSlotWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APSkillQuickslotComponent.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
void UAPSkillBookSlotWidget::SetSkillId(FName InSkillId) { SkillId = InSkillId; Refresh(); }
bool UAPSkillBookSlotWidget::GetCurrentSkillData(FAPSkillDataRow& OutSkill) const
{
	const AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	return State && State->GetSkillData(SkillId, OutSkill);
}
bool UAPSkillBookSlotWidget::IsCurrentSkillUnlocked() const
{
	const AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	return State && State->IsSkillUnlocked(SkillId);
}
FReply UAPSkillBookSlotWidget::NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		FAPSkillDataRow Skill;
		if (GetCurrentSkillData(Skill)) OnSkillSelected.Broadcast(SkillId);
		return FReply::Handled();
	}
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>()) if (State->IsSkillUnlocked(SkillId)) if (UAPSkillQuickslotComponent* Quickslots = State->GetSkillQuickslots()) Quickslots->AssignFirstEmpty(SkillId);
		// Consume the right-click so it never reaches the game (move/attack) behind the window.
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(Geometry, MouseEvent);
}
void UAPSkillBookSlotWidget::NativeTick(const FGeometry& Geometry, float DeltaTime) { Super::NativeTick(Geometry, DeltaTime); Refresh(); }
void UAPSkillBookSlotWidget::Refresh()
{
	AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>(); FAPSkillDataRow Skill;
	const bool bValid = State && State->GetSkillData(SkillId, Skill); const bool bUnlocked = bValid && State->IsSkillUnlocked(SkillId);
	if (SkillIcon) { SkillIcon->SetBrushFromTexture(bValid ? Skill.Icon : nullptr); SkillIcon->SetRenderOpacity(bUnlocked ? 1.0f : 0.3f); }
	if (SkillNameText) SkillNameText->SetText(bValid ? Skill.DisplayName : FText::GetEmpty());
	if (RequiredLevelText) RequiredLevelText->SetText(bValid ? FText::Format(NSLOCTEXT("APSkill", "RequiredLevel", "Lv.{0}"), Skill.RequiredLevel) : FText::GetEmpty());
	if (LockOverlay) LockOverlay->SetVisibility(!bUnlocked ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}
