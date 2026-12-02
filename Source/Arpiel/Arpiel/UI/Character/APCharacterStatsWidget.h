#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APCharacterStatsWidget.generated.h"

class AAPPlayerState;
class UTextBlock;
struct FOnAttributeChangeData;

/** Displays live progression and combat statistics from the player state. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterStatsWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Character|Stats") void RefreshStats();
	/** Another player's stats (null = mine). */
	UFUNCTION(BlueprintCallable, Category = "Character|Stats") void SetViewedPlayer(AAPPlayerState* InPlayer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PhysicalAttackText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MagicAttackText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DefenseText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CriticalChanceText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CriticalDamageText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LevelText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CombatPowerText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MaxHealthText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MaxManaText;

private:
	void BindPlayerState();
	void UnbindPlayerState();
	void HandleStatChanged(const FOnAttributeChangeData& ChangeData);
	UPROPERTY(Transient) TObjectPtr<AAPPlayerState> PlayerState;
	TArray<FDelegateHandle> AttributeChangedHandles;
	TWeakObjectPtr<AAPPlayerState> ViewedPlayer;
};
