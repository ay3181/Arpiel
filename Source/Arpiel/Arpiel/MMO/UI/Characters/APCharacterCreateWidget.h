#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/Character/Player/PlayerCharacterData.h"
#include "Arpiel/MMO/Characters/APCharacterRoster.h"
#include "APCharacterCreateWidget.generated.h"

class UUniformGridPanel;
class UAPCharacterCardWidget;
class UEditableTextBox;
class UButton;
class UTextBlock;
class UImage;
class UMediaPlayer;

/** Blueprint layout for class preview, family/given names and Create/Back buttons. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterCreateWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void SetReturnWidget(UUserWidget* Widget) { ReturnWidget = Widget; }
	UFUNCTION(BlueprintCallable, Category = "Character|Create") void CreateFromInput();
	UFUNCTION(BlueprintCallable, Category = "Character|Create") void GoBack();
	UFUNCTION(BlueprintCallable, Category = "Character|Create") void CheckNameFromInput();
	UFUNCTION(BlueprintCallable, Category = "Character|Create") void SetTargetSlot(int32 Index) { TargetSlot = Index; }
	UFUNCTION(BlueprintPure, Category = "Character|Create") int32 GetTargetSlot() const { return TargetSlot; }
	UFUNCTION(BlueprintCallable, Category = "Character|Create") TArray<FDataTableRowHandle> GetClassChoices() const;
	UFUNCTION(BlueprintCallable, Category = "Character|Create") bool ChooseClass(FDataTableRowHandle Row);
	UFUNCTION(BlueprintPure, Category = "Character|Create") bool GetChosenClass(FPlayerCharacterDataRow& OutData) const;
	UFUNCTION(BlueprintCallable, Category = "Character|Create") bool Create(const FString& FamilyName, const FString& GivenName, FText& OutError);

	UFUNCTION(BlueprintImplementableEvent, Category = "Character|Create") void OnClassChosen(FDataTableRowHandle Row, FPlayerCharacterDataRow Data);
	UFUNCTION(BlueprintImplementableEvent, Category = "Character|Create") void OnCharacterCreated(int32 Index);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> FamilyNameInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> GivenNameInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CreateButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> BackButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ErrorText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameCheckText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CheckNameButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ClassNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DescriptionText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> StatsText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> PortraitImage;
	/** Media texture/material for this player must be assigned to the video image in Designer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Create") TObjectPtr<UMediaPlayer> PreviewMediaPlayer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Create") FName PreviewActorTag = TEXT("CharacterPreview");
	/** Name a UniformGridPanel PhotoGrid in the Widget Blueprint (the class list). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UUniformGridPanel> PhotoGrid;
	/** Designable class card. Empty = the built-in photo buttons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Create") TSubclassOf<UAPCharacterCardWidget> CardWidgetClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Create", meta = (ClampMin = "1")) int32 CardColumns = 3;

private:
	void RefreshClassDetails();
	UFUNCTION() void HandleNameChanged(const FText& Text);
	void RefreshNameAvailability();
	bool bSanitizingName = false;
	TWeakObjectPtr<UUserWidget> ReturnWidget;
	UFUNCTION() void HandlePhotoClicked(int32 Index);
	void RefreshPhotoGrid();
	int32 TargetSlot = INDEX_NONE;
	FDataTableRowHandle ChosenRow;
};
