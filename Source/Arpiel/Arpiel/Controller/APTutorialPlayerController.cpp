#include "Arpiel/Controller/APTutorialPlayerController.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APSkillQuickslotComponent.h"
#include "UObject/ConstructorHelpers.h"

AAPTutorialPlayerController::AAPTutorialPlayerController()
{
	// BP_PlayerController owns the project's editor-assigned input actions and HUD classes.
	// This native child cannot inherit those Blueprint defaults directly, so use its CDO as the source.
	static ConstructorHelpers::FClassFinder<AAPPlayerController> PlayerControllerBlueprint(
		TEXT("/Game/Arpiel/Blueprints/Controller/BP_PlayerController"));
	if (PlayerControllerBlueprint.Class)
	{
		CopyConfiguredDefaultsFrom(*PlayerControllerBlueprint.Class->GetDefaultObject<AAPPlayerController>());
	}
}

void AAPTutorialPlayerController::SetTutorialBasicAttackUnlocked(const bool bUnlocked)
{
	bBasicAttackUnlocked = bUnlocked;
}

void AAPTutorialPlayerController::ServerSetTutorialSkillsUnlocked_Implementation(bool bUnlocked)
{
	SetTutorialSkillsUnlocked(bUnlocked);
}

void AAPTutorialPlayerController::SetTutorialSkillsUnlocked(const bool bUnlocked)
{
	// Skill unlock state and quickslots are server authoritative.
	if (!HasAuthority())
	{
		bSkillsUnlocked = bUnlocked;
		if (!bUnlocked) CancelSkillAiming();
		ServerSetTutorialSkillsUnlocked(bUnlocked);
		return;
	}
	bSkillsUnlocked = bUnlocked;
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
	{
		APState->SetSkillUnlocksEnabled(bSkillsUnlocked);
	}
	if (bSkillsUnlocked)
	{
		// Tutorial startup clears the normal game's automatic registrations.
		// Restore every currently usable skill when this tutorial step is complete.
		if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
		{
			if (UAPSkillQuickslotComponent* Quickslots = APState->GetSkillQuickslots())
			{
				for (const FName& SkillId : APState->GetAllSkillIds())
				{
					Quickslots->AssignFirstEmpty(SkillId);
				}
			}
		}
	}
	else
	{
		CancelSkillAiming();
	}
}

void AAPTutorialPlayerController::BeginPlayingState()
{
	Super::BeginPlayingState();
	if (!HasAuthority())
	{
		return; // the server applies the tutorial lock for this player
	}
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
	{
		APState->SetSkillUnlocksEnabled(bSkillsUnlocked);
	}
	if (!bSkillsUnlocked)
	{
		ClearTutorialSkillQuickslots();
	}
}

void AAPTutorialPlayerController::ClearTutorialSkillQuickslots()
{
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
	{
		if (UAPSkillQuickslotComponent* Quickslots = APState->GetSkillQuickslots())
		{
			for (int32 SlotIndex = 0; SlotIndex < UAPSkillQuickslotComponent::SlotCount; ++SlotIndex)
			{
				Quickslots->ClearSlot(SlotIndex);
			}
			Quickslots->ClearUltimateSlot();
		}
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
