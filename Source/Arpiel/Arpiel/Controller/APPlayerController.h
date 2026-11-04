#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "APPlayerController.generated.h"

class AActor;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/** Owns click-to-move and mouse camera controls for the local player. */
UCLASS()
class ARPIEL_API AAPPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AAPPlayerController();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<UInputMappingContext> PlayerMappingContext;

	UPROPERTY()
	TObjectPtr<UInputAction> BasicAttackAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CameraZoomAction;

	UPROPERTY()
	TObjectPtr<UInputAction> ClickMoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float BasicAttackCooldown = 0.45f;

	float NextBasicAttackTime = 0.0f;

	void HandleCameraZoom(const FInputActionValue& Value);
	void MoveToCursor(const FInputActionValue& Value);
	void BeginBasicAttackInput(const FInputActionValue& Value);
	void EndBasicAttackInput(const FInputActionValue& Value);
	void BasicAttack(const FInputActionValue& Value);

	/** Pawn under the cursor (other than ours), otherwise the ground point under the cursor. */
	bool GetCursorAimLocation(FVector& OutLocation) const;

	/** Intersects the mouse ray with a horizontal plane at AimHeight. Used for screen-accurate horizontal projectile aiming. */
	bool GetCursorAimLocationAtHeight(float AimHeight, FVector& OutLocation) const;
};
