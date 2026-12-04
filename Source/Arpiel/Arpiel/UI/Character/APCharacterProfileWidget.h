#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APCharacterProfileWidget.generated.h"

class UImage;
class UTextBlock;
class AAPPlayerState;

/** Displays player identity/profile values that persist in the GameInstance. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterProfileWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Character|Profile") void RefreshProfile();
	/** Another player's profile (null = mine). */
	UFUNCTION(BlueprintCallable, Category = "Character|Profile") void SetViewedPlayer(AAPPlayerState* InPlayer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> CharacterPortrait;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CharacterNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CharacterClassText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CharacterGradeText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GuildText;

private:
	void HandleProfileChanged();
	void BindPlayerStateProfile(AAPPlayerState* PlayerState);
	TWeakObjectPtr<AAPPlayerState> BoundPlayerState;
	TWeakObjectPtr<AAPPlayerState> ViewedPlayer;
};
