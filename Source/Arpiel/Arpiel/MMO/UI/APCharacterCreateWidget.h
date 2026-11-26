#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/Character/Player/PlayerCharacterData.h"
#include "Arpiel/MMO/APCharacterRoster.h"
#include "APCharacterCreateWidget.generated.h"

class UUniformGridPanel;

/** Blueprint layout for class preview, family/given names and Create/Back buttons. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterCreateWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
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
	/** Name a UniformGridPanel PhotoGrid in the Widget Blueprint. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UUniformGridPanel> PhotoGrid;

private:
	UFUNCTION() void HandlePhotoClicked(int32 Index);
	void RefreshPhotoGrid();
	int32 TargetSlot = INDEX_NONE;
	FDataTableRowHandle ChosenRow;
};
