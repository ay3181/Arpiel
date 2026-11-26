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
class UAPSkillBookWidget;
class UAPDungeonResultWidget;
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
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|Skill") void ToggleSkillWindow();

	/** True while a skill key was pressed and the player is choosing where to cast it (left click casts). */
	UFUNCTION(BlueprintPure, Category = "Skill")
	bool IsAimingSkill() const { return !AimingSkillId.IsNone(); }

	/** Skill currently being aimed, None if not aiming. Useful for highlighting the quickslot in the HUD. */
	UFUNCTION(BlueprintPure, Category = "Skill")
	FName GetAimingSkillId() const { return AimingSkillId; }

	/** Cancels skill aiming without casting (right click / Esc / same skill key again). */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	void CancelSkillAiming();

	/** Opens the character window unless it is already open; used after equipping from inventory. */
	UFUNCTION(BlueprintCallable, Category = "UI|Character")
	void OpenCharacterWindow();

	/** Opens the finished stage's result WBP. Returns the current widget if it is already open. */
	UFUNCTION(BlueprintCallable, Category = "UI|Dungeon Result")
	UAPDungeonResultWidget* OpenDungeonResult();

protected:
	virtual void BeginPlay() override;
	virtual void BeginPlayingState() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Creates the town or dungeon game-screen widget for the current map. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshGameScreen();

	/** Copies the editor-assigned input and UI defaults from another controller CDO. */
	void CopyConfiguredDefaultsFrom(const AAPPlayerController& Source);

private:
	/** Assign the enhanced-input assets in BP_PlayerController; no asset paths are loaded from C++. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> PlayerMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> BasicAttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraZoomAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ClickMoveAction;

	/** I key action from IMC_Player. Opens/closes the inventory window. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InventoryAction;

	/** C key action from IMC_Player. Opens/closes the character window. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ShowStatusAction;

	/** K key action from IMC_Player. Opens/closes the skill book window. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SkillBookAction;

	/** Consumable quickslot actions. Their keys are defined by PlayerMappingContext. */
	UPROPERTY(EditDefaultsOnly, Category = "Input|Quickslot")
	TObjectPtr<UInputAction> Quickslot1Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Quickslot")
	TObjectPtr<UInputAction> Quickslot2Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Quickslot")
	TObjectPtr<UInputAction> Quickslot3Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Quickslot")
	TObjectPtr<UInputAction> Quickslot4Action;

	/** Skill quickslot actions. Their keys are defined by PlayerMappingContext. */
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot1Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot2Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot3Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot4Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot5Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot6Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot7Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot8Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> UltimateSkillAction;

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

	/** WBP child of UAPDungeonResultWidget, shown when FinishDungeon is called. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dungeon Result")
	TSubclassOf<UAPDungeonResultWidget> DungeonResultWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Dungeon Result")
	int32 DungeonResultZOrder = 30;

	UPROPERTY(Transient)
	TObjectPtr<UAPDungeonResultWidget> DungeonResultWidget;

	/** Assign the final inventory WBP (derived from UAPInventoryWidget) in the controller Blueprint. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Inventory")
	TSubclassOf<UAPInventoryWidget> InventoryWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Inventory")
	int32 InventoryZOrder = 20;

	UPROPERTY(Transient)
	TObjectPtr<UAPInventoryWidget> InventoryWidget;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Skill") TSubclassOf<UAPSkillBookWidget> SkillBookWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Skill") int32 SkillBookZOrder = 22;
	UPROPERTY(Transient) TObjectPtr<UAPSkillBookWidget> SkillBookWidget;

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

	/** Skill waiting for a left click. None = not aiming. */
	FName AimingSkillId;

	/**
	 * Set when a mouse press was used to cast/cancel a skill. Click-to-move and basic attack ignore the mouse
	 * until that button is released, so the same click never also moves or attacks.
	 */
	bool bSuppressLeftMouseUntilRelease = false;
	bool bSuppressRightMouseUntilRelease = false;

	/** Extension points for map-specific controllers such as the tutorial controller. */
protected:
	/** Skill key pressed: start aiming (or cancel if the same skill is already being aimed). */
	virtual void BeginSkillAiming(FName SkillId);
	/** Left click while aiming: cast at the current mouse point. */
	void ConfirmSkillAiming();
	void HandleLeftMousePressed();
	void HandleLeftMouseReleased();
	void HandleRightMouseReleased();
	void HandleCancelKeyPressed();
	/** Mouse input is reserved for skill aiming (aiming now, or the casting click is still held). */
	bool IsMouseReservedForSkill() const;
	/** One-frame preview of the aimed skill's area at the mouse point. */
	void DrawSkillAimPreview();

	void HandleCameraZoom(const FInputActionValue& Value);
	void MoveToCursor(const FInputActionValue& Value);
	void InteractWithTreasureChest();
	virtual void BeginBasicAttackInput(const FInputActionValue& Value);
	virtual void EndBasicAttackInput(const FInputActionValue& Value);
	void ToggleInventoryInput(const FInputActionValue& Value);
	void ToggleCharacterWindowInput(const FInputActionValue& Value);
	void ToggleSkillWindowInput(const FInputActionValue& Value);
	void UseQuickslot(const FInputActionValue& Value, int32 QuickslotIndex);
	virtual void UseSkillQuickslot(const FInputActionValue& Value, int32 QuickslotIndex);
	virtual void UseUltimateSkill(const FInputActionValue& Value);
	virtual void BasicAttack(const FInputActionValue& Value);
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
