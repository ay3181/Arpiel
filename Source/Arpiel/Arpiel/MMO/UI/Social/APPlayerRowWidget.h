// One row of any player list: user list, friends, friend requests, guild members, contribution ranking.
// Make one WBP per list layout from this class and give the optional widgets below these names.
// Right click on the row opens the player menu (the row background needs Visibility = Visible).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Social/APSocialTypes.h"
#include "APPlayerRowWidget.generated.h"

class UButton;
class UImage;
class UPanelWidget;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPlayerRowWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Player Row") void SetRowData(const FAPPlayerRowData& InData, EAPPlayerMenuContext InContext);
	UFUNCTION(BlueprintPure, Category = "Player Row") FAPPlayerRowData GetRowData() const { return RowData; }
	UFUNCTION(BlueprintPure, Category = "Player Row") EAPPlayerMenuContext GetContext() const { return Context; }

	/** Opens the right-click menu for this row (also usable from a custom button). */
	UFUNCTION(BlueprintCallable, Category = "Player Row") void OpenPlayerMenu();

	UFUNCTION(BlueprintImplementableEvent, Category = "Player Row") void OnRowDataSet(const FAPPlayerRowData& InData, EAPPlayerMenuContext InContext);
	/** Left click on RowButton (e.g. highlight). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player Row") void OnRowClicked(const FAPPlayerRowData& InData);

	/** Clears Panel and adds one RowClass widget per entry. */
	static void FillPanel(UUserWidget* Owner, UPanelWidget* Panel, TSubclassOf<UAPPlayerRowWidget> RowClass, const TArray<FAPPlayerRowData>& Rows, EAPPlayerMenuContext InContext);

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** Bust icon tinted with OnlineColor / OfflineColor. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> OnlineImage;
	/** Class weapon icon (character table WeaponIcon). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> WeaponIconImage;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> HeadImage;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LevelText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CombatPowerText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MessageText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GuildRankText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> JoinDateText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ContributionText;
	/** Contribution ranking position ("1"). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RankingText;
	/** Sent request: "X" = cancel the request. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CancelButton;
	/** Received request: "확인" = opens the friend request popup. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ConfirmButton;
	/** Received request: answer directly in the row. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AcceptButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> DeclineButton;
	/** Optional full-row button (left click). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RowButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player Row") FLinearColor OnlineColor = FLinearColor(0.35f, 0.8f, 1.0f, 1.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player Row") FLinearColor OfflineColor = FLinearColor(0.45f, 0.45f, 0.45f, 1.0f);
	/** Offline rows are drawn with this opacity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player Row", meta = (ClampMin = "0.0", ClampMax = "1.0")) float OfflineRowOpacity = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player Row") bool bOpenMenuOnRightClick = true;

private:
	void Apply();
	class UAPSocialComponent* GetSocial() const;
	UFUNCTION() void HandleCancel();
	UFUNCTION() void HandleConfirm();
	UFUNCTION() void HandleAccept();
	UFUNCTION() void HandleDecline();
	UFUNCTION() void HandleRowClicked() { OnRowClicked(RowData); }

	FAPPlayerRowData RowData;
	EAPPlayerMenuContext Context = EAPPlayerMenuContext::UserList;
};
