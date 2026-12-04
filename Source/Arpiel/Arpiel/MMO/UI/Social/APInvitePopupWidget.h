// Party / guild / trade invite popup ("알림 형태": title + message + 수락 / 거절, declined after 10 s).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/Common/APNotificationPopupWidget.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "APInvitePopupWidget.generated.h"

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPInvitePopupWidget : public UAPNotificationPopupWidget
{
	GENERATED_BODY()

public:
	void ShowInvite(EAPInviteType InInviteType, const FString& InInviterName, const FString& InContext);
	UFUNCTION(BlueprintPure, Category = "Invite") EAPInviteType GetInviteType() const { return InviteType; }
	UFUNCTION(BlueprintPure, Category = "Invite") FString GetInviterName() const { return InviterName; }
	/** "파티 초대" / "길드 초대" / "거래 요청" */
	UFUNCTION(BlueprintPure, Category = "Invite") FText GetInviteTitle() const;
	/** Default text such as "타마데 치요 님이 파티에 초대했습니다." */
	UFUNCTION(BlueprintPure, Category = "Invite") FText GetInviteMessage() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Invite") void OnInviteShown(EAPInviteType InInviteType, const FString& InInviterName, const FString& InContext);

protected:
	virtual void HandleResponse(bool bAccept) override;

private:
	EAPInviteType InviteType = EAPInviteType::None;
	FString InviterName;
	FString Context;
};
