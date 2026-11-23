#include "Arpiel/Controller/APTutorialPlayerController.h"

void AAPTutorialPlayerController::SetTutorialBasicAttackUnlocked(const bool bUnlocked)
{
	bBasicAttackUnlocked = bUnlocked;
}

void AAPTutorialPlayerController::SetTutorialSkillsUnlocked(const bool bUnlocked)
{
	bSkillsUnlocked = bUnlocked;
	if (!bSkillsUnlocked)
	{
		CancelSkillAiming();
	}
}

void AAPTutorialPlayerController::BeginBasicAttackInput(const FInputActionValue& Value)
{
	if (bBasicAttackUnlocked)
	{
		Super::BeginBasicAttackInput(Value);
	}
}

void AAPTutorialPlayerController::BasicAttack(const FInputActionValue& Value)
{
	if (bBasicAttackUnlocked)
	{
		Super::BasicAttack(Value);
	}
}

void AAPTutorialPlayerController::UseSkillQuickslot(const FInputActionValue& Value, const int32 QuickslotIndex)
{
	if (bSkillsUnlocked)
	{
		Super::UseSkillQuickslot(Value, QuickslotIndex);
	}
}

void AAPTutorialPlayerController::UseUltimateSkill(const FInputActionValue& Value)
{
	if (bSkillsUnlocked)
	{
		Super::UseUltimateSkill(Value);
	}
}

void AAPTutorialPlayerController::BeginSkillAiming(const FName SkillId)
{
	if (bSkillsUnlocked)
	{
		Super::BeginSkillAiming(SkillId);
	}
}
