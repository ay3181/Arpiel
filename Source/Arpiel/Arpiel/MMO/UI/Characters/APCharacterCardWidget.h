// Designable card for the character selection list (ID photo + name) and the class list of the creation screen.
// Assign the WBP as "Card Widget Class" on the select / create widgets; without it the old built-in photo buttons are used.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APCharacterCardWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UTexture2D;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPCharacterCardClicked, int32, Index);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPCharacterCardDeleteClicked, int32, Index);

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterCardWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Index = slot index (select screen) or class choice index (create screen). bEmpty = "입학 대기" slot. */
	UFUNCTION(BlueprintCallable, Category = "Character|Card")
	void SetCard(int32 InIndex, const FDataTableRowHandle& InCharacterRow, const FText& InName, const FText& InSubText, bool bInEmpty);

	UFUNCTION(BlueprintCallable, Category = "Character|Card") void SetSelected(bool bInSelected);
	UFUNCTION(BlueprintCallable, Category = "Character|Card") void SetRepresentative(bool bRepresentative);
	/** Enable this only for occupied cards on the character selection screen. */
	UFUNCTION(BlueprintCallable, Category = "Character|Card") void SetDeleteButtonVisible(bool bVisible);
	UFUNCTION(BlueprintPure, Category = "Character|Card") int32 GetCardIndex() const { return CardIndex; }
	UFUNCTION(BlueprintPure, Category = "Character|Card") bool IsEmptyCard() const { return bEmpty; }

	UPROPERTY(BlueprintAssignable, Category = "Character|Card") FAPCharacterCardClicked OnCardClicked;
	UPROPERTY(BlueprintAssignable, Category = "Character|Card") FAPCharacterCardDeleteClicked OnDeleteClicked;

	UFUNCTION(BlueprintImplementableEvent, Category = "Character|Card") void OnCardSet(int32 InIndex, UTexture2D* Photo, const FText& InName, bool bInEmpty);
	UFUNCTION(BlueprintImplementableEvent, Category = "Character|Card") void OnCardSelectionChanged(bool bInSelected);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CardButton;
	/** Optional named button DeleteButton in WBP_CharacterSlotCard. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> DeleteButton;
	/** ID photo (character table CertificatePortrait). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> PhotoImage;
	/** Class weapon icon. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> WeaponIconImage;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;
	/** Class name / level line. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SubText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> SelectedHighlight;
	/** Shown on empty slots. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> EmptyMark;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> RepresentativeMark;
	/** Empty roster card silhouette; assign the image asset in WBP Class Defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Card") TSoftObjectPtr<UTexture2D> EmptyPhoto;

private:
	UFUNCTION() void HandleClicked() { OnCardClicked.Broadcast(CardIndex); }
	UFUNCTION() void HandleDeleteClicked() { if (!bEmpty) OnDeleteClicked.Broadcast(CardIndex); }
	int32 CardIndex = INDEX_NONE;
	bool bEmpty = true;
};
