#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "APPlayerController.generated.h"

class AActor;
class UInputAction;
class UInputMappingContext;
class UUserWidget;
class UAPUserWidget;
class UAPInventoryWidget;
struct FInputActionValue;

/** Owns click-to-move and mouse camera controls for the local player. */
UCLASS()
class ARPIEL_API AAPPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AAPPlayerController();

	/**
	 * Debug (console: DebugSkill SkillId). Casts a skill from the SkillDataTable at the mouse ground point
	 * (clamped to the skill's Range) and hits every enemy inside AreaRadius. No animation; draws a debug circle.
	 */
	UFUNCTION(Exec)
	void DebugSkill(FName SkillId);

	/** Debug (console: DebugRefillMana). */
	UFUNCTION(Exec)
	void DebugRefillMana();

	/** Opens or closes the category-based inventory window. Bind this from an input action or HUD button. */
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|Inventory")
	void ToggleInventory();

	/** Opens or closes the character window. Works with the temporary plain UserWidget WBP as well. */
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|Character")
	void ToggleCharacterWindow();

	/** Opens the character window unless it is already open; used after equipping from inventory. */
	UFUNCTION(BlueprintCallable, Category = "UI|Character")
	void OpenCharacterWindow();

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

	/** I key action from IMC_Player. Opens/closes the inventory window. */
	UPROPERTY()
	TObjectPtr<UInputAction> InventoryAction;

	/** C key action from IMC_Player. Opens/closes the character window. */
	UPROPERTY()
	TObjectPtr<UInputAction> ShowStatusAction;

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

	/** Assign the final inventory WBP (derived from UAPInventoryWidget) in the controller Blueprint. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Inventory")
	TSubclassOf<UAPInventoryWidget> InventoryWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Inventory")
	int32 InventoryZOrder = 20;

	UPROPERTY(Transient)
	TObjectPtr<UAPInventoryWidget> InventoryWidget;

	/** Temporary WBP may inherit directly from UserWidget; change this to the final status-window WBP later. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Character")
	TSubclassOf<UUserWidget> CharacterWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Character")
	int32 CharacterWindowZOrder = 21;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CharacterWidget;

	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float BasicAttackCooldown = 0.45f;

	float NextBasicAttackTime = 0.0f;

	void HandleCameraZoom(const FInputActionValue& Value);
	void MoveToCursor(const FInputActionValue& Value);
	void BeginBasicAttackInput(const FInputActionValue& Value);
	void EndBasicAttackInput(const FInputActionValue& Value);
	void ToggleInventoryInput(const FInputActionValue& Value);
	void ToggleCharacterWindowInput(const FInputActionValue& Value);
	void UseQuickslot1();
	void UseQuickslot2();
	void UseQuickslot3();
	void UseQuickslot4();
	void UseQuickslot(int32 QuickslotIndex);
	void BasicAttack(const FInputActionValue& Value);
	TSubclassOf<UAPUserWidget> GetGameScreenClass() const;

	/** Pawn under the cursor (other than ours), otherwise the ground point under the cursor. */
	bool GetCursorAimLocation(FVector& OutLocation) const;

	/** Intersects the mouse ray with a horizontal plane at AimHeight. Used for screen-accurate horizontal projectile aiming. */
	bool GetCursorAimLocationAtHeight(float AimHeight, FVector& OutLocation) const;

	/**
	 * Ground point under the mouse for a ground-targeted skill. Ignores pawns (aims at the floor under them),
	 * clamps the horizontal distance from our pawn to MaxRange (0 = no clamp) and snaps Z back onto the ground.
	 */
	bool GetSkillTargetLocation(float MaxRange, FVector& OutLocation) const;

	/** Projects a point straight down onto the ground. Returns false (InOutLocation unchanged) if nothing is below. */
	bool SnapToGround(FVector& InOutLocation) const;

	/** One damage tick of an area skill: every living enemy within Radius of Center (closest first, up to MaxTargets; 0 = all). */
	int32 ApplySkillAreaHit(FName SkillId, const FVector& Center, float Radius, int32 MaxTargets, float& OutTotalDamage, FString& OutLog);
};
