// "파티 UI" (party finder board). Tabs: 0 = 파티 리스트 (public parties), 1 = 파티 생성 (UAPPartyCreateWidget).
// Rows are created automatically when ListingPanel + ListingEntryClass are set; otherwise build them in OnListingsUpdated.
// Toggle: BP_PlayerController > Party Finder Action.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "APPartyFinderWidget.generated.h"

class UAPPartyFinderComponent;
class UAPPartyCreateWidget;
class UAPPartyListEntryWidget;
class UButton;
class UPanelWidget;
class UTextBlock;
class UWidgetSwitcher;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPartyFinderWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Party Finder") UAPPartyFinderComponent* GetPartyFinder() const;
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void RefreshListings();
	/** Post (or update) your listing: solo or party leader. DungeonId None = any content. */
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void CreateListing(const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel, int32 MaxMembers = 0);
	/** 0 = party list, 1 = create party. */
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void SetTab(int32 TabIndex);
	UFUNCTION(BlueprintPure, Category = "Party Finder") int32 GetTab() const { return ActiveTab; }
	/** Show only listings for this dungeon (None = all). Set by the dungeon window's "파티 찾기". */
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void SetDungeonFilter(FName DungeonId);
	UFUNCTION(BlueprintPure, Category = "Party Finder") FName GetDungeonFilter() const { return DungeonFilter; }
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void RemoveMyListing();
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void Apply(int32 ListingId);
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void CancelApplication(int32 ListingId);
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void AcceptApplicant(const FString& ApplicantName);
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void DeclineApplicant(const FString& ApplicantName);
	UFUNCTION(BlueprintPure, Category = "Party Finder") TArray<FAPPartyListing> GetListings() const;
	UFUNCTION(BlueprintPure, Category = "Party Finder") TArray<FAPPartyApplicant> GetApplicants() const;
	UFUNCTION(BlueprintPure, Category = "Party Finder") bool HasMyListing() const;
	/** For dungeon pickers in the WBP: every row of the dungeon table. */
	UFUNCTION(BlueprintPure, Category = "Party Finder") TArray<FName> GetDungeonIds() const;

	/** Rebuild the board rows here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Party Finder") void OnListingsUpdated(const TArray<FAPPartyListing>& Listings);
	/** Leader: rebuild the applicant rows here (accept / decline buttons). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Party Finder") void OnApplicantsUpdated(const TArray<FAPPartyApplicant>& Applicants);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RefreshButton;
	/** Children: 0 = list, 1 = create. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> TabSwitcher;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ListTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CreateTabButton;
	/** "파티 생성" button on the list tab (opens the create tab / panel). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CreatePartyButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	/** ScrollBox for the public party rows. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> ListingPanel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> EmptyText;
	/** Embedded create form (WBP_PartyCreate placed in the window). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPPartyCreateWidget> CreatePanel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party Finder") TSubclassOf<UAPPartyListEntryWidget> ListingEntryClass;
	/** Seconds between automatic refreshes while open (0 = manual only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Party Finder", meta = (ClampMin = "0.0"))
	float AutoRefreshSeconds = 5.0f;

private:
	UFUNCTION() void HandleListingsUpdated(const TArray<FAPPartyListing>& Listings);
	UFUNCTION() void HandleListTab() { SetTab(0); }
	UFUNCTION() void HandleCreateTab() { SetTab(1); }
	UFUNCTION() void HandleCloseClicked() { CloseWindow(); }
	void HandleCreatePanelClosed();
	int32 ActiveTab = 0;
	FName DungeonFilter;
	UFUNCTION() void HandleApplicantsUpdated(const TArray<FAPPartyApplicant>& Applicants) { OnApplicantsUpdated(Applicants); }
	UFUNCTION() void HandleRefreshClicked() { RefreshListings(); }
	float RefreshElapsed = 0.0f;
};
