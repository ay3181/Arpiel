#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "APTutorialPlayerController.generated.h"

/**
 * Player controller used only by the tutorial map. Movement remains available,
 * while combat input is enabled by the tutorial sequence at the appropriate time.
 */
UCLASS(Blueprintable)
class ARPIEL_API AAPTutorialPlayerController : public AAPPlayerController
{
	GENERATED_BODY()

public:
	AAPTutorialPlayerController();

	/** Enables or disables basic attacks for this tutorial session. */
	UFUNCTION(BlueprintCallable, Category = "Tutorial|Combat")
	void SetTutorialBasicAttackUnlocked(bool bUnlocked);

	/** Enables or disables skill aiming and casting for this tutorial session. */
	UFUNCTION(BlueprintCallable, Category = "Tutorial|Combat")
	void SetTutorialSkillsUnlocked(bool bUnlocked);

	UFUNCTION(BlueprintPure, Category = "Tutorial|Combat")
	bool IsTutorialBasicAttackUnlocked() const { return bBasicAttackUnlocked; }

	UFUNCTION(BlueprintPure, Category = "Tutorial|Combat")
	bool AreTutorialSkillsUnlocked() const { return bSkillsUnlocked; }

protected:
	virtual void BeginPlayingState() override;
	virtual void BeginBasicAttackInput(const FInputActionValue& Value) override;
	virtual void BasicAttack(const FInputActionValue& Value) override;
	virtual void UseSkillQuickslot(const FInputActionValue& Value, int32 QuickslotIndex) override;
	virtual void UseUltimateSkill(const FInputActionValue& Value) override;
	virtual void BeginSkillAiming(FName SkillId) override;

	UFUNCTION(Server, Reliable) void ServerSetTutorialSkillsUnlocked(bool bUnlocked);

	/** Removes the normal game's initial skill registrations until the tutorial unlock event occurs. */
	void ClearTutorialSkillQuickslots();

private:
	/** Defaults are intentionally locked; only AAPTutorialGameMode assigns this controller. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tutorial|Combat", meta = (AllowPrivateAccess = "true"))
	bool bBasicAttackUnlocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tutorial|Combat", meta = (AllowPrivateAccess = "true"))
	bool bSkillsUnlocked = false;
};
