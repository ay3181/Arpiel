// Friend request popups (see the design sheet):
//   UAPFriendRequestSendPopupWidget    - "ooo 님에게 친구 요청을 보내시겠습니까?" + 한마디 + 전송 / 취소
//   UAPFriendRequestReceivePopupWidget - "OOO님으로부터 친구 요청이 도착했습니다." + 한마디 + 수락 / 거절

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APFriendRequestPopups.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UAPSocialComponent;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPFriendRequestSendPopupWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Friend Request") void SetTargetName(const FString& InTargetName);
	UFUNCTION(BlueprintPure, Category = "Friend Request") FString GetTargetName() const { return TargetName; }
	/** Sends the request with the comment typed in CommentInput and closes. */
	UFUNCTION(BlueprintCallable, Category = "Friend Request") void Send();
	UFUNCTION(BlueprintCallable, Category = "Friend Request") void Cancel();

	UFUNCTION(BlueprintImplementableEvent, Category = "Friend Request") void OnTargetSet(const FString& InTargetName);

protected:
	virtual void NativeConstruct() override;

	/** "ooo 님에게 친구 요청을 보내시겠습니까?" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MessageText;
	/** "한마디" (optional comment). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> CommentInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SendButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CancelButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Friend Request", meta = (ClampMin = "0")) int32 MaxCommentLength = 40;

private:
	UAPSocialComponent* GetSocial() const;
	UFUNCTION() void HandleSend() { Send(); }
	UFUNCTION() void HandleCancel() { Cancel(); }
	FString TargetName;
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPFriendRequestReceivePopupWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Friend Request") void SetRequest(const FString& InFromName, const FString& InComment);
	UFUNCTION(BlueprintPure, Category = "Friend Request") FString GetFromName() const { return FromName; }
	UFUNCTION(BlueprintCallable, Category = "Friend Request") void Respond(bool bAccept);

	UFUNCTION(BlueprintImplementableEvent, Category = "Friend Request") void OnRequestSet(const FString& InFromName, const FString& InComment);

protected:
	virtual void NativeConstruct() override;

	/** "OOO님으로부터\n친구 요청이 도착했습니다." */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MessageText;
	/** The sender's comment (empty when none). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CommentText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AcceptButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> DeclineButton;
	/** Optional "닫기" (answer later from the request list). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;

private:
	UFUNCTION() void HandleAccept() { Respond(true); }
	UFUNCTION() void HandleDecline() { Respond(false); }
	UFUNCTION() void HandleClose() { CloseWindow(); }
	FString FromName;
	FString Comment;
};
