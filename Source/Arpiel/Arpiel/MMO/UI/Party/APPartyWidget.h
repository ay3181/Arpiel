// Party window / party frames base. OnPartyRefreshed gives the member list (leader first) a few times per second.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APPartyWidget.generated.h"

class AAPPlayerState;
class UImage;
class UPanelWidget;
class UProgressBar;
class UTextBlock;
class UTexture2D;
class UUniformGridPanel;
class UWidget;
class UAPSocialComponent;
class UButton;
class UEditableTextBox;

/**
 * One party member frame: 두상 / LV.0 이름 / HP / MP / 버프·디버프 (2-row grid). Used by the game-screen party HUD
 * (UAPPartyHUDWidget) and inside the party window. Right click opens the player menu.
 */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPartyMemberWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Party") void SetMember(AAPPlayerState* InMember);
	UFUNCTION(BlueprintPure, Category = "Party") AAPPlayerState* GetMember() const { return Member.Get(); }

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LevelText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> HealthBar;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> ManaBar;
	/** Class head shot (character table HeadPortrait). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> HeadImage;
	/** Optional "LV.12 이름" in one text. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LevelNameText;
	/** Leader crown / mark (visible for the party leader only). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> LeaderMark;
	/** Buff / debuff icons, filled row by row (BuffColumns per row, BuffRows rows). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UUniformGridPanel> BuffGrid;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party|Buffs", meta = (ClampMin = "1")) int32 BuffColumns = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party|Buffs", meta = (ClampMin = "1")) int32 BuffRows = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party|Buffs") FVector2D BuffIconSize = FVector2D(24.0f, 24.0f);
	UFUNCTION(BlueprintImplementableEvent, Category = "Party") void OnMemberUpdated(AAPPlayerState* InMember, bool bIsLeader, bool bIsDead);

	/**
	 * Icons to show in BuffGrid. There is no buff system yet: override in the WBP (or C++) and return the icons of
	 * the member's active buffs first, then debuffs.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Party|Buffs") TArray<UTexture2D*> CollectBuffIcons(AAPPlayerState* InMember) const;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

public:
	/** Rebuilds BuffGrid with these icons (also callable from Blueprint). */
	UFUNCTION(BlueprintCallable, Category = "Party|Buffs") void SetBuffIcons(const TArray<UTexture2D*>& Icons);

private:
	TWeakObjectPtr<AAPPlayerState> Member;
	FDataTableRowHandle ShownCharacterRow;
	TArray<TWeakObjectPtr<UTexture2D>> ShownBuffIcons;
};

/**
 * Game-screen party frames (left side of the HUD). Creates one MemberWidgetClass per party member in MemberPanel.
 * Hidden while not in a party.
 */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPartyHUDWidget : public UAPUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** VerticalBox that receives the member frames. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> MemberPanel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party") TSubclassOf<UAPPartyMemberWidget> MemberWidgetClass;
	/** Show my own frame in the list too (the main HUD already shows my HP/MP). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party") bool bIncludeSelf = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party") bool bHideWhenNotInParty = true;

	UFUNCTION(BlueprintImplementableEvent, Category = "Party") void OnPartyFramesRebuilt(const TArray<AAPPlayerState*>& Members);

private:
	void RefreshMembers();
	FTimerHandle RefreshTimer;
	void Rebuild(const TArray<AAPPlayerState*>& Members);
	TArray<TWeakObjectPtr<AAPPlayerState>> LastMembers;
	float RefreshElapsed = 0.0f;
	bool bBuiltOnce = false;
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPartyWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Party") void InviteByName(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Party") void LeaveParty();
	UFUNCTION(BlueprintCallable, Category = "Party") void Kick(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Party") void PromoteToLeader(const FString& Name);
	UFUNCTION(BlueprintPure, Category = "Party") bool IsLocalPlayerLeader() const;

	/** Rebuild member rows here (only fired when the member set or leader changed). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Party") void OnPartyRefreshed(const TArray<AAPPlayerState*>& Members);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> MemberPanel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party") TSubclassOf<UAPPartyMemberWidget> MemberWidgetClass;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> InviteNameInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> InviteButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> LeaveButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MemberCountText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> EmptyText;

private:
	UFUNCTION() void HandleInvite();
	UFUNCTION() void HandleClose() { CloseWindow(); }
	bool bBuiltOnce = false;
	UAPSocialComponent* GetSocial() const;
	TArray<TWeakObjectPtr<AAPPlayerState>> LastMembers;
	TWeakObjectPtr<AAPPlayerState> LastLeader;
	float RefreshElapsed = 0.0f;
};
