// Party finder board window (child WBP designs the list rows). Toggle: BP_PlayerController > Party Finder Action.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/APDungeonTypes.h"
#include "APPartyFinderWidget.generated.h"

class UAPPartyFinderComponent;
class UButton;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPartyFinderWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Party Finder") UAPPartyFinderComponent* GetPartyFinder() const;
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void RefreshListings();
	/** Post (or update) your listing: solo or party leader. DungeonId None = any content. */
	UFUNCTION(BlueprintCallable, Category = "Party Finder") void CreateListing(const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel);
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
	/** Seconds between automatic refreshes while open (0 = manual only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Party Finder", meta = (ClampMin = "0.0"))
	float AutoRefreshSeconds = 5.0f;

private:
	UFUNCTION() void HandleListingsUpdated(const TArray<FAPPartyListing>& Listings) { OnListingsUpdated(Listings); }
	UFUNCTION() void HandleApplicantsUpdated(const TArray<FAPPartyApplicant>& Applicants) { OnApplicantsUpdated(Applicants); }
	UFUNCTION() void HandleRefreshClicked() { RefreshListings(); }
	float RefreshElapsed = 0.0f;
};
