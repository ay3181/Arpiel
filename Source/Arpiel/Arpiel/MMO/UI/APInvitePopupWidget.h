// "X invited you to a party/guild/trade" popup base.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/APSocialComponent.h"
#include "APInvitePopupWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPInvitePopupWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void ShowInvite(EAPInviteType InInviteType, const FString& InInviterName, const FString& InContext);
	UFUNCTION(BlueprintCallable, Category = "Invite") void Respond(bool bAccept);
	UFUNCTION(BlueprintPure, Category = "Invite") EAPInviteType GetInviteType() const { return InviteType; }
	/** Default text such as "타마데 치유 님이 파티에 초대했습니다." */
	UFUNCTION(BlueprintPure, Category = "Invite") FText GetInviteMessage() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Invite") void OnInviteShown(EAPInviteType InInviteType, const FString& InInviterName, const FString& InContext);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MessageText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AcceptButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> DeclineButton;

private:
	UFUNCTION() void HandleAccept() { Respond(true); }
	UFUNCTION() void HandleDecline() { Respond(false); }
	EAPInviteType InviteType = EAPInviteType::None;
	FString InviterName;
	FString Context;
	float RemainingSeconds = 0.0f;
};
