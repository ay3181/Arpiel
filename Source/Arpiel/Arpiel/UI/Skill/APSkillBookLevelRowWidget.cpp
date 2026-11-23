#include "Arpiel/UI/Skill/APSkillBookLevelRowWidget.h"

#include "Arpiel/UI/Skill/APSkillBookSlotWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"

void UAPSkillBookLevelRowWidget::InitializeLevelRow(int32 InRequiredLevel, TSubclassOf<UAPSkillBookSlotWidget> InSkillSlotWidgetClass)
{
	SkillSlotWidgetClass = InSkillSlotWidgetClass;
	if (RequiredLevelText) RequiredLevelText->SetText(FText::Format(NSLOCTEXT("APSkill", "RequiredLevelRow", "Lv.{0}"), InRequiredLevel));
	if (ActiveSkillBox) ActiveSkillBox->ClearChildren();
	if (PassiveSkillBox) PassiveSkillBox->ClearChildren();
}
UAPSkillBookSlotWidget* UAPSkillBookLevelRowWidget::AddSkill(FName SkillId, bool bPassive)
{
	UHorizontalBox* TargetBox = bPassive ? PassiveSkillBox.Get() : ActiveSkillBox.Get();
	if (!TargetBox || !SkillSlotWidgetClass) return nullptr;
	UAPSkillBookSlotWidget* SkillSlotWidget = CreateWidget<UAPSkillBookSlotWidget>(this, SkillSlotWidgetClass);
	if (SkillSlotWidget) { SkillSlotWidget->SetSkillId(SkillId); TargetBox->AddChildToHorizontalBox(SkillSlotWidget); }
	return SkillSlotWidget;
}
