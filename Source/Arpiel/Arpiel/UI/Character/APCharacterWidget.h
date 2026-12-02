#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APCharacterWidget.generated.h"

class UAPEquipmentWidget;
class AAPPlayerState;

/** Character-window container. Compose it from profile, stats, and equipment child widgets. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Character")
	void RefreshCharacter();

	/**
	 * "프로필 보기": shows another player's profile / stats / equipment (read-only). Null = my own character.
	 * Child UAPCharacterProfileWidget / UAPCharacterStatsWidget / EquipmentWidget follow automatically.
	 */
	UFUNCTION(BlueprintCallable, Category = "Character")
	void SetViewedPlayer(AAPPlayerState* InPlayer);

	/** The player shown (my own PlayerState when not viewing someone else). */
	UFUNCTION(BlueprintPure, Category = "Character")
	AAPPlayerState* GetViewedPlayer() const;

	UFUNCTION(BlueprintPure, Category = "Character")
	bool IsViewingOtherPlayer() const { return ViewedPlayer.IsValid(); }

	/** Hide buttons that only make sense for your own character (stat points, unequip ...) when bOtherPlayer. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Character")
	void OnViewedPlayerChanged(AAPPlayerState* InPlayer, bool bOtherPlayer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void OnPushed_Implementation() override;

	/** Optional WBP_Equipment child for embedding the equipment layout directly in this window. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentWidget> EquipmentWidget;

private:
	void RefreshEquipment();
	TWeakObjectPtr<AAPPlayerState> ViewedPlayer;
};
