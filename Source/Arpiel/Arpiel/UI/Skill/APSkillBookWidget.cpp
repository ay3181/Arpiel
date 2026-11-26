#include "Arpiel/UI/Skill/APSkillBookWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/UI/Skill/APSkillBookLevelRowWidget.h"
#include "Arpiel/UI/Skill/APSkillBookSlotWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/ScrollBox.h"
void UAPSkillBookWidget::NativeConstruct() { Super::NativeConstruct(); RefreshSkills(); }
void UAPSkillBookWidget::OnPushed_Implementation() { RefreshSkills(); }
void UAPSkillBookWidget::RefreshSkills()
{
	if (!SkillScrollBox) return; SkillScrollBox->ClearChildren();
	if (SelectedSkillNameText) SelectedSkillNameText->SetText(FText::GetEmpty());
	if (SelectedSkillDescriptionText) SelectedSkillDescriptionText->SetText(FText::GetEmpty());
	if (SelectSkillImage) { SelectSkillImage->SetBrushFromTexture(nullptr); SelectSkillImage->SetVisibility(ESlateVisibility::Hidden); }
	AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	if (SkillPointText) SkillPointText->SetText(State ? FText::AsNumber(State->GetSkillPoints()) : FText::GetEmpty());
	if (!State || !SkillSlotWidgetClass || !LevelRowWidgetClass) return;
	const TArray<FName> SkillIds = State->GetAllSkillIds();
	TMap<int32, TArray<FName>> SkillsByLevel;
	for (const FName& SkillId : SkillIds)
	{
		FAPSkillDataRow Skill;
		if (State->GetSkillData(SkillId, Skill)) SkillsByLevel.FindOrAdd(FMath::Max(1, Skill.RequiredLevel)).Add(SkillId);
	}
	TArray<int32> Levels; SkillsByLevel.GetKeys(Levels); Levels.Sort();
	for (const int32 Level : Levels)
	{
		UAPSkillBookLevelRowWidget* LevelRow = CreateWidget<UAPSkillBookLevelRowWidget>(this, LevelRowWidgetClass);
		if (!LevelRow) continue;
		LevelRow->InitializeLevelRow(Level, SkillSlotWidgetClass);
		for (const FName& SkillId : SkillsByLevel[Level])
		{
			FAPSkillDataRow Skill;
			if (State->GetSkillData(SkillId, Skill))
			{
				if (UAPSkillBookSlotWidget* SkillSlotWidget = LevelRow->AddSkill(SkillId, Skill.BookCategory == EAPSkillBookCategory::Passive))
				{
					SkillSlotWidget->OnSkillSelected.AddUObject(this, &ThisClass::ShowSkillDetails);
				}
			}
		}
		SkillScrollBox->AddChild(LevelRow);
	}
	SkillScrollBox->SetScrollOffset(0.0f);
}

void UAPSkillBookWidget::ShowSkillDetails(FName SkillId)
{
	FAPSkillDataRow Skill;
	const AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	const bool bValid = State && State->GetSkillData(SkillId, Skill);
	if (SelectedSkillNameText) SelectedSkillNameText->SetText(bValid ? Skill.DisplayName : FText::GetEmpty());
	if (SelectedSkillDescriptionText) SelectedSkillDescriptionText->SetText(bValid ? Skill.Description : FText::GetEmpty());
	if (SelectSkillImage)
	{
		SelectSkillImage->SetBrushFromTexture(bValid ? Skill.Icon : nullptr);
		SelectSkillImage->SetVisibility(bValid && Skill.Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}
