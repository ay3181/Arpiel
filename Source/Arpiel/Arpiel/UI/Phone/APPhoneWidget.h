#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APPhoneWidget.generated.h"

class UAPPhoneIconButtonWidget;
class UAPUserWidget;
class UButton;
class UCanvasPanel;
class UScrollBox;
class UTexture2D;

USTRUCT(BlueprintType)
struct FAPPhoneAppEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone")
	FName AppId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone")
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone")
	TSubclassOf<UAPUserWidget> ContentWidgetClass;
};

/** Phone shell: app buttons stay visible while their existing widgets are hosted in the content canvas. */
UCLASS()
class ARPIEL_API UAPPhoneWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Phone")
	void SetAppContentClass(FName AppId, TSubclassOf<UAPUserWidget> WidgetClass);

	UFUNCTION(BlueprintCallable, Category = "Phone")
	bool ShowApp(FName AppId);

	UFUNCTION(BlueprintCallable, Category = "Phone")
	void SetApps(const TArray<FAPPhoneAppEntry>& InApps);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone|Apps")
	TSubclassOf<UAPPhoneIconButtonWidget> AppButtonWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone|Apps")
	TArray<FAPPhoneAppEntry> Apps;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UScrollBox> AppList;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UCanvasPanel> ContentCanvas;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;

private:
	void RebuildAppButtons();
	void HandleAppClicked(int32 Index);
	UFUNCTION() void HandleCloseClicked();
	void ClearCurrentContent();

	UPROPERTY(Transient) TObjectPtr<UAPUserWidget> CurrentContentWidget;
	int32 SelectedAppIndex = INDEX_NONE;
};
