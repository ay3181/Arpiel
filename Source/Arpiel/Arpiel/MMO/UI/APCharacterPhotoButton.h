#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "APCharacterPhotoButton.generated.h"

class UTexture2D;
class UUniformGridPanel;
class UWidgetTree;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPCharacterPhotoClicked, int32, Index);

/** One ID-photo tile shared by the selection and recruitment grids. */
UCLASS()
class ARPIEL_API UAPCharacterPhotoButton : public UButton
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Character|Photo") FAPCharacterPhotoClicked OnPhotoClicked;
	int32 GetPhotoIndex() const { return PhotoIndex; }
	void InitializePhoto(int32 Index);

private:
	UFUNCTION() void HandleClicked();
	int32 PhotoIndex = INDEX_NONE;
};

namespace APCharacterPhotoGrid
{
	/** Places a photo card at row Index / 3, column Index % 3. */
	ARPIEL_API UAPCharacterPhotoButton* AddCell(UWidgetTree* Tree, UUniformGridPanel* Grid, int32 Index, UTexture2D* Photo, const FText& Caption);
}
