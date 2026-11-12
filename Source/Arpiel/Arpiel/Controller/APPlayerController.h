#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "APPlayerController.generated.h"

class AActor;
class UInputAction;
class UInputMappingContext;
class UAPUserWidget;
struct FInputActionValue;

/** Owns click-to-move and mouse camera controls for the local player. */
UCLASS()
class ARPIEL_API AAPPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AAPPlayerController();

	/** Debug (console: DebugSkill SkillId). Casts a skill from the SkillDataTable on the nearest enemy in range, no animation. */
	UFUNCTION(Exec)
	void DebugSkill(FName SkillId);

	/** Debug (console: DebugRefillMana). */
	UFUNCTION(Exec)
	void DebugRefillMana();

protected:
	virtual void BeginPlay() override;
	virtual void BeginPlayingState() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Creates the town or dungeon game-screen widget for the current map. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshGameScreen();

private:
	UPROPERTY()
	TObjectPtr<UInputMappingContext> PlayerMappingContext;

	UPROPERTY()
	TObjectPtr<UInputAction> BasicAttackAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CameraZoomAction;

	UPROPERTY()
	TObjectPtr<UInputAction> ClickMoveAction;

	/** Persistent HUD used on town maps. Assign a WBP derived from UAPUserWidget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Game Screen")
	TSubclassOf<UAPUserWidget> TownHUDClass;

	/** Persistent HUD used on dungeon and tutorial maps. Assign a WBP derived from UAPUserWidget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Game Screen")
	TSubclassOf<UAPUserWidget> DungeonHUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Game Screen")
	int32 GameScreenZOrder = 0;

	UPROPERTY(Transient)
	TObjectPtr<UAPUserWidget> GameScreenWidget;

	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float BasicAttackCooldown = 0.45f;

	float NextBasicAttackTime = 0.0f;

	void HandleCameraZoom(const FInputActionValue& Value);
	void MoveToCursor(const FInputActionValue& Value);
	void BeginBasicAttackInput(const FInputActionValue& Value);
	void EndBasicAttackInput(const FInputActionValue& Value);
	void BasicAttack(const FInputActionValue& Value);
	TSubclassOf<UAPUserWidget> GetGameScreenClass() const;

	/** Pawn under the cursor (other than ours), otherwise the ground point under the cursor. */
	bool GetCursorAimLocation(FVector& OutLocation) const;

	/** Intersects the mouse ray with a horizontal plane at AimHeight. Used for screen-accurate horizontal projectile aiming. */
	bool GetCursorAimLocationAtHeight(float AimHeight, FVector& OutLocation) const;
};
