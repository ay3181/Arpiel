// Party window / party frames base. OnPartyRefreshed gives the member list (leader first) a few times per second.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APPartyWidget.generated.h"

class AAPPlayerState;
class UProgressBar;
class UTextBlock;
class UAPSocialComponent;

/** One party member row: name / level / HP / MP. Use as an entry inside the party WBP. */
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
	UFUNCTION(BlueprintImplementableEvent, Category = "Party") void OnMemberUpdated(AAPPlayerState* InMember, bool bIsLeader, bool bIsDead);

private:
	TWeakObjectPtr<AAPPlayerState> Member;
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

private:
	UAPSocialComponent* GetSocial() const;
	TArray<TWeakObjectPtr<AAPPlayerState>> LastMembers;
	TWeakObjectPtr<AAPPlayerState> LastLeader;
	float RefreshElapsed = 0.0f;
};
