// Region map of the dungeon entry window. Make one WBP per region from UAPDungeonRegionMapWidget
// (map image + UAPDungeonMapButtonWidget children, each with its DungeonId set in the Details panel),
// then put that WBP class into the region row (FAPDungeonRegionRow::MapWidgetClass).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APDungeonMapWidgets.generated.h"

class UButton;
class UTextBlock;
class UWidget;
class UAPDungeonEntryWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPDungeonMapButtonClicked, FName, DungeonId);

/** One dungeon pin on a region map. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPDungeonMapButtonWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Row name of the dungeon table. Set it on each placed pin (Details panel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon", meta = (ExposeOnSpawn = "true"))
	FName DungeonId;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon") FAPDungeonMapButtonClicked OnDungeonButtonClicked;

	UFUNCTION(BlueprintCallable, Category = "Dungeon") void SetSelected(bool bInSelected);
	/** Locked = below the first difficulty's required level (still clickable to read the info). */
	UFUNCTION(BlueprintPure, Category = "Dungeon") bool IsLocked() const;
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void RefreshButton();

	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon") void OnButtonStateChanged(bool bIsSelected, bool bIsLocked);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> MapButton;
	/** Dungeon name under the pin. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;
	/** Lock icon (visible while locked). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> LockedImage;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> SelectedHighlight;

private:
	UFUNCTION() void HandleClicked();
	bool bSelected = false;
};

/** Region map: finds its UAPDungeonMapButtonWidget children and reports clicks to the entry window. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPDungeonRegionMapWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void SetOwnerEntry(UAPDungeonEntryWidget* InOwner);
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void SetSelectedDungeon(FName InDungeonId);
	UFUNCTION(BlueprintPure, Category = "Dungeon") TArray<UAPDungeonMapButtonWidget*> GetDungeonButtons() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon") void OnMapDungeonSelected(FName InDungeonId);

protected:
	virtual void NativeConstruct() override;

private:
	UFUNCTION() void HandleButtonClicked(FName InDungeonId);
	TWeakObjectPtr<UAPDungeonEntryWidget> OwnerEntry;
	FName SelectedDungeon;
};
