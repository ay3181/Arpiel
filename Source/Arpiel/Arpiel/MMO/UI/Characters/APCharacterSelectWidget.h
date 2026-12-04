#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Characters/APCharacterRoster.h"
#include "APCharacterSelectWidget.generated.h"

class UUniformGridPanel;
class UButton;
class UAPCharacterCardWidget;
class UAPCharacterCreateWidget;
class UAPCharacterDeleteConfirmWidget;
class UTextBlock;

/** Blueprint layout for the six-slot selection screen. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterSelectWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void SetReturnWidget(UUserWidget* Widget) { ReturnWidget = Widget; }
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
	/** '등교 확인': enter the configured town with the selected occupied character. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> StartGame;
	/** '신입생 모집': open character creation for a free slot. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CreateButton;
	/** '타이틀로': close this screen and return to the preceding screen. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> BackButton;
	/** Optional extra control: make the selected character the default selection next time. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RepresentativeButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ErrorText;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Select") TSubclassOf<UAPCharacterCreateWidget> CreateWidgetClass;
	/** Assign a WBP derived from UAPCharacterDeleteConfirmWidget in this selection WBP. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Select") TSubclassOf<UAPCharacterDeleteConfirmWidget> DeleteConfirmWidgetClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Select") FName PreviewActorTag = TEXT("CharacterPreview");
	/** Designable slot card (photo + name). Empty = the built-in photo buttons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Select") TSubclassOf<UAPCharacterCardWidget> CardWidgetClass;
	/** Cards per row in PhotoGrid. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Select", meta = (ClampMin = "1")) int32 CardColumns = 3;

private:
	UFUNCTION() void HandleCreateClicked();
	UFUNCTION() void HandleBackClicked();
	UFUNCTION() void HandleRepresentativeClicked();
	TWeakObjectPtr<UUserWidget> ReturnWidget;
	UPROPERTY(Transient) TObjectPtr<UAPCharacterCreateWidget> CreationWidget;
	UPROPERTY(Transient) TObjectPtr<UAPCharacterDeleteConfirmWidget> DeleteConfirmWidget;
	UFUNCTION() void HandleRosterChanged();
	UFUNCTION() void HandlePhotoClicked(int32 Index);
	UFUNCTION() void HandleDeleteClicked(int32 Index);
	UFUNCTION() void HandleDeleteConfirmed(int32 Index);
	UFUNCTION() void HandleStartGameClicked();
	void RefreshPhotoGrid();
	void RefreshCardSelection();
	void UpdateStartGameVisibility(const TArray<FAPCharacterSlot>& Slots);
	int32 SelectedSlot = INDEX_NONE;
};
