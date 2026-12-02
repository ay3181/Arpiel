// Player chat: channels, whispers and slash commands. Lives on AAPPlayerController.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/MMO/Social/APChatTypes.h"
#include "APChatComponent.generated.h"

class APlayerController;
class AAPPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnChatMessageReceived, const FAPChatMessage&, Message);

/**
 * Client: SendChatMessage / SubmitChatLine (parses "/w name text", "/p", "/g", "/s", "/world", "/invite name", ...).
 * Server: validates, rate-limits and routes to the recipients' components (ClientReceiveMessage).
 *
 * Slash commands (also usable from the chat box):
 *   /s text  /p text  /g text  /world text  /w Name text  /r text (reply to last whisper)
 *   /invite Name  /leave  /kick Name  /leader Name               (party)
 *   /gcreate GuildName  /ginvite Name  /gleave  /gkick Name  /gpromote Name  /gdemote Name  /gnotice text  (guild)
 *   /friend Name (friend request)  /unfriend Name  /block Name  /unblock Name  /trade Name  /accept  /decline  /who
 *   /감정표현 (/emotes)  and any emote registered on the character Blueprint, e.g. /인사
 */
UCLASS(ClassGroup = (MMO), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPChatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAPChatComponent();

	/** Sends a message on a channel. WhisperTarget is only used for EAPChatChannel::Whisper. */
	UFUNCTION(BlueprintCallable, Category = "Chat")
	void SendChatMessage(EAPChatChannel Channel, const FString& Message, const FString& WhisperTarget);

	/** Parses one line typed into the chat box (slash commands included) using DefaultChannel for plain text. */
	UFUNCTION(BlueprintCallable, Category = "Chat")
	void SubmitChatLine(const FString& Line, EAPChatChannel DefaultChannel = EAPChatChannel::Say);

	UFUNCTION(BlueprintPure, Category = "Chat")
	TArray<FAPChatMessage> GetHistory() const { return History; }

	UFUNCTION(BlueprintPure, Category = "Chat")
	FString GetLastWhisperSender() const { return LastWhisperSender; }

	/** Fired on the owning client for every received message (including system notices). */
	UPROPERTY(BlueprintAssignable, Category = "Chat")
	FAPOnChatMessageReceived OnChatMessageReceived;

	/** Server: deliver a message to this component's player. */
	void DeliverMessage(const FAPChatMessage& Message);

	/** Server helper: a System line to one player. */
	static void SendSystemMessage(APlayerController* Target, const FString& Text);
	/** Server helper: a System line to every player in the world. */
	static void BroadcastSystemMessage(const UObject* WorldContextObject, const FString& Text);

protected:
	UFUNCTION(Server, Reliable)
	void ServerSendChatMessage(EAPChatChannel Channel, const FString& Message, const FString& WhisperTarget);

	UFUNCTION(Server, Reliable)
	void ServerExecuteCommand(const FString& Command, const FString& Argument);

	UFUNCTION(Client, Reliable)
	void ClientReceiveMessage(const FAPChatMessage& Message);

private:
	APlayerController* GetOwningController() const;
	AAPPlayerState* GetOwningPlayerState() const;
	bool PassesSpamFilter();
	void AddToHistory(const FAPChatMessage& Message);
	void RouteMessage(EAPChatChannel Channel, const FString& Message, const FString& WhisperTarget);
	void ExecuteCommand(const FString& Command, const FString& Argument);

	UPROPERTY(Transient)
	TArray<FAPChatMessage> History;

	/** Server: recent send times for the spam filter. */
	TArray<float> RecentSendTimes;
	FString LastWhisperSender;
};
