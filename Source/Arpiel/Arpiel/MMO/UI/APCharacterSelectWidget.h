#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/APCharacterRoster.h"
#include "APCharacterSelectWidget.generated.h"

class UUniformGridPanel;

/** Blueprint layout for the six-slot selection screen. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterSelectWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Character|Select") TArray<FAPCharacterSlot> GetCharacterSlots() const;
	/** An occupied slot previews its character; an empty slot previews the default character. */
	UFUNCTION(BlueprintCallable, Category = "Character|Select") void ClickSlot(int32 Index);
	/** Called by the Recruit button after an empty slot is selected. */
	UFUNCTION(BlueprintCallable, Category = "Character|Select") bool RequestCreation();
	UFUNCTION(BlueprintPure, Category = "Character|Select") int32 GetSelectedSlot() const { return SelectedSlot; }
	/** Enters town using the selected character. */
	UFUNCTION(BlueprintCallable, Category = "Character|Select") bool EnterGame(FName TownMap);

	UFUNCTION(BlueprintImplementableEvent, Category = "Character|Select") void OnSlotsChanged();
	UFUNCTION(BlueprintImplementableEvent, Category = "Character|Select") void OnCharacterSelected(int32 Index, FAPCharacterSlot CharacterInfo);
	UFUNCTION(BlueprintImplementableEvent, Category = "Character|Select") void OnEmptySlotSelected(int32 Index);
	UFUNCTION(BlueprintImplementableEvent, Category = "Character|Select") void OnCreationRequested(int32 Index);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	/** Name a UniformGridPanel PhotoGrid in the Widget Blueprint. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UUniformGridPanel> PhotoGrid;

private:
	UFUNCTION() void HandleRosterChanged();
	UFUNCTION() void HandlePhotoClicked(int32 Index);
	void RefreshPhotoGrid();
	int32 SelectedSlot = INDEX_NONE;
};
