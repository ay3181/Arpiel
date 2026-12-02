// Party UI pieces used by UAPPartyFinderWidget ("파티 UI": 파티 리스트 / 파티 생성).
//   UAPPartyListEntryWidget - one public party row: 파티명 / 방장 닉네임 / 현재 인원/최대 인원 (+ 신청 button)
//   UAPPartyCreateWidget    - 파티명 (default "닉네임의 파티"), 최대 인원, 공개/비공개 radio, 생성 / 닫기

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "APPartyBoardWidgets.generated.h"

class UButton;
class UCheckBox;
class UEditableTextBox;
class USpinBox;
class UTextBlock;
class UAPPartyFinderComponent;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPartyListEntryWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Party") void SetListing(const FAPPartyListing& InListing);
	UFUNCTION(BlueprintPure, Category = "Party") FAPPartyListing GetListing() const { return Listing; }
	/** "가입 신청" (or cancel when already applied). */
	UFUNCTION(BlueprintCallable, Category = "Party") void ToggleApply();

	UFUNCTION(BlueprintImplementableEvent, Category = "Party") void OnListingSet(const FAPPartyListing& InListing);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PartyNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LeaderNameText;
	/** "현재 인원/최대 인원" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MemberCountText;
	/** Dungeon of the listing (hidden when "any content"). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DungeonText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ApplyButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ApplyButtonText;

private:
	UFUNCTION() void HandleApply() { ToggleApply(); }
	FAPPartyListing Listing;
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPartyCreateWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Fills the defaults ("{닉네임}의 파티", max = Project Settings MaxPartySize, public). */
	UFUNCTION(BlueprintCallable, Category = "Party") void ResetForm();
	UFUNCTION(BlueprintCallable, Category = "Party") void SetPublic(bool bInPublic);
	UFUNCTION(BlueprintPure, Category = "Party") bool IsPublic() const { return bPublic; }
	/** Dungeon the party is for (party finder opened from a dungeon window). None = any content. */
	UFUNCTION(BlueprintCallable, Category = "Party") void SetDungeon(FName InDungeonId) { DungeonId = InDungeonId; }
	/**
	 * "생성": public parties are posted on the party list (you become the leader); private parties are not listed -
	 * invite players with the right-click menu (the party forms on the first accepted invite).
	 */
	UFUNCTION(BlueprintCallable, Category = "Party") void CreateParty();
	UFUNCTION(BlueprintCallable, Category = "Party") void Close();

	UFUNCTION(BlueprintImplementableEvent, Category = "Party") void OnPartyCreated(const FString& PartyName, int32 MaxMembers, bool bInPublic);
	/** Broadcast to the owning party window. */
	DECLARE_MULTICAST_DELEGATE(FOnClosed);
	FOnClosed OnCreateWindowClosed;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> PartyNameInput;
	/** Max members as editable text ("4") ... */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> MaxMembersInput;
	/** ... or as a SpinBox. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USpinBox> MaxMembersSpinBox;
	/** Radio pair: 공개 / 비공개. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UCheckBox> PublicCheckBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UCheckBox> PrivateCheckBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CreateButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ErrorText;

	/** Collapse this widget on close (embedded panel) instead of removing it (popup). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party") bool bCollapseOnClose = true;

private:
	UAPPartyFinderComponent* GetPartyFinder() const;
	int32 ReadMaxMembers() const;
	UFUNCTION() void HandlePublicChecked(bool bIsChecked) { SetPublic(bIsChecked ? true : bPublic); }
	UFUNCTION() void HandlePrivateChecked(bool bIsChecked) { SetPublic(bIsChecked ? false : bPublic); }
	UFUNCTION() void HandleCreate() { CreateParty(); }
	UFUNCTION() void HandleClose() { Close(); }
	bool bPublic = true;
	FName DungeonId;
};
