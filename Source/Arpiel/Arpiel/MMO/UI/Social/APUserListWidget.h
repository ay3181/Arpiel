// "유저 목록": players of the same channel and map (town only). Rows: weapon icon / level / name; right click = player menu.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Social/APSocialTypes.h"
#include "APUserListWidget.generated.h"

class UButton;
class UPanelWidget;
class UTextBlock;
class UAPPlayerRowWidget;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPUserListWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** "새로고침": rebuilds the list. */
	UFUNCTION(BlueprintCallable, Category = "User List") void RefreshList();
	/** Everyone in town (me and players inside dungeons excluded), sorted by name. */
	UFUNCTION(BlueprintPure, Category = "User List") TArray<FAPPlayerRowData> GetUsers() const;
	/** False inside dungeons (the list is a town feature). */
	UFUNCTION(BlueprintPure, Category = "User List") bool IsAvailableHere() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "User List") void OnUserListRefreshed(const TArray<FAPPlayerRowData>& Users, bool bAvailable);

protected:
	virtual void NativeConstruct() override;
	virtual void OnPushed_Implementation() override;

	/** ScrollBox / VerticalBox that receives one RowWidgetClass per user. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> ListPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RefreshButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	/** "12명" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CountText;
	/** Shown when nobody is here / inside a dungeon. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> EmptyText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "User List") TSubclassOf<UAPPlayerRowWidget> RowWidgetClass;

private:
	UFUNCTION() void HandleRefresh() { RefreshList(); }
	UFUNCTION() void HandleClose() { CloseWindow(); }
};
