#include "Arpiel/MMO/Social/APChatComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Character/Player/PlayerCharacter.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Arpiel/MMO/Social/APSocialDirectorySubsystem.h"
#include "Arpiel/MMO/Economy/APTradeComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

UAPChatComponent::UAPChatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

APlayerController* UAPChatComponent::GetOwningController() const { return Cast<APlayerController>(GetOwner()); }
AAPPlayerState* UAPChatComponent::GetOwningPlayerState() const { const APlayerController* PC = GetOwningController(); return PC ? PC->GetPlayerState<AAPPlayerState>() : nullptr; }

void UAPChatComponent::SendChatMessage(EAPChatChannel Channel, const FString& Message, const FString& WhisperTarget)
{
	const FString Trimmed = Message.TrimStartAndEnd();
	if (Trimmed.IsEmpty() || Channel == EAPChatChannel::System) return;
	ServerSendChatMessage(Channel, Trimmed.Left(GetDefault<UAPMMOSettings>()->MaxChatMessageLength), WhisperTarget);
}

void UAPChatComponent::SubmitChatLine(const FString& Line, EAPChatChannel DefaultChannel)
{
	FString Text = Line.TrimStartAndEnd();
	if (Text.IsEmpty()) return;
	if (!Text.StartsWith(TEXT("/")))
	{
		SendChatMessage(DefaultChannel, Text, FString());
		return;
	}

	FString Command, Rest;
	if (!Text.Split(TEXT(" "), &Command, &Rest)) { Command = Text; Rest.Reset(); }
	Command = Command.ToLower();
	Rest.TrimStartAndEndInline();

	if (Command == TEXT("/s") || Command == TEXT("/say")) { SendChatMessage(EAPChatChannel::Say, Rest, FString()); return; }
	if (Command == TEXT("/p") || Command == TEXT("/party")) { SendChatMessage(EAPChatChannel::Party, Rest, FString()); return; }
	if (Command == TEXT("/g") || Command == TEXT("/guild")) { SendChatMessage(EAPChatChannel::Guild, Rest, FString()); return; }
	if (Command == TEXT("/world") || Command == TEXT("/y")) { SendChatMessage(EAPChatChannel::World, Rest, FString()); return; }
	if (Command == TEXT("/w") || Command == TEXT("/whisper") || Command == TEXT("/r"))
	{
		FString Target, Body;
		if (Command == TEXT("/r")) { Target = LastWhisperSender; Body = Rest; }
		else if (!Rest.Split(TEXT(" "), &Target, &Body)) { Target = Rest; Body.Reset(); }
		if (!Target.IsEmpty() && !Body.IsEmpty()) SendChatMessage(EAPChatChannel::Whisper, Body, Target);
		return;
	}
	// Everything else (party/guild/friend/trade commands) is executed on the server.
	ServerExecuteCommand(Command, Rest.Left(64));
}

bool UAPChatComponent::PassesSpamFilter()
{
	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	RecentSendTimes.RemoveAll([Now, Settings](float Time) { return Now - Time > Settings->ChatSpamWindowSeconds; });
	if (RecentSendTimes.Num() >= Settings->ChatSpamMessageLimit) return false;
	RecentSendTimes.Add(Now);
	return true;
}

void UAPChatComponent::ServerSendChatMessage_Implementation(EAPChatChannel Channel, const FString& Message, const FString& WhisperTarget)
{
	if (!PassesSpamFilter())
	{
		SendSystemMessage(GetOwningController(), TEXT("메시지를 너무 빠르게 보내고 있습니다."));
		return;
	}
	RouteMessage(Channel, Message.Left(GetDefault<UAPMMOSettings>()->MaxChatMessageLength), WhisperTarget);
}

void UAPChatComponent::RouteMessage(EAPChatChannel Channel, const FString& Message, const FString& WhisperTarget)
{
	AAPPlayerState* Sender = GetOwningPlayerState();
	if (!Sender || Message.IsEmpty() || Channel == EAPChatChannel::System) return;

	FAPChatMessage Chat;
	Chat.Channel = Channel;
	Chat.SenderName = Sender->GetCharacterName();
	Chat.Message = Message;
	Chat.ServerTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	auto Deliver = [&Chat](const AAPPlayerState* Receiver)
	{
		APlayerController* Controller = UAPMMOLibrary::GetController(Receiver);
		if (UAPChatComponent* Component = Controller ? Controller->FindComponentByClass<UAPChatComponent>() : nullptr) Component->DeliverMessage(Chat);
	};

	switch (Channel)
	{
	case EAPChatChannel::Say:
	{
		const APawn* SenderPawn = Sender->GetPawn();
		const float Radius = GetDefault<UAPMMOSettings>()->SayChatRadius;
		for (const AAPPlayerState* Receiver : UAPMMOLibrary::GetAllPlayers(this))
		{
			const APawn* Pawn = Receiver->GetPawn();
			if (Receiver == Sender || (SenderPawn && Pawn && FVector::DistSquared(SenderPawn->GetActorLocation(), Pawn->GetActorLocation()) <= FMath::Square(Radius))) Deliver(Receiver);
		}
		break;
	}
	case EAPChatChannel::Party:
		if (!Sender->IsInParty()) { SendSystemMessage(GetOwningController(), TEXT("파티에 속해 있지 않습니다.")); return; }
		for (const AAPPlayerState* Receiver : UAPMMOLibrary::GetPartyMembers(this, Sender->GetPartyId())) Deliver(Receiver);
		break;
	case EAPChatChannel::Guild:
		if (!Sender->IsInGuild()) { SendSystemMessage(GetOwningController(), TEXT("길드에 가입되어 있지 않습니다.")); return; }
		for (const AAPPlayerState* Receiver : UAPMMOLibrary::GetOnlineGuildMembers(this, Sender->GetGuildName())) Deliver(Receiver);
		break;
	case EAPChatChannel::World:
		for (const AAPPlayerState* Receiver : UAPMMOLibrary::GetAllPlayers(this)) Deliver(Receiver);
		break;
	case EAPChatChannel::Whisper:
	{
		const AAPPlayerState* Target = UAPMMOLibrary::FindPlayerByName(this, WhisperTarget);
		if (!Target) { SendSystemMessage(GetOwningController(), FString::Printf(TEXT("'%s' 님은 접속 중이 아닙니다."), *WhisperTarget)); return; }
		if (UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this); Directory && Directory->IsBlocking(Target->GetAccountId(), Sender->GetCharacterName()))
		{
			SendSystemMessage(GetOwningController(), FString::Printf(TEXT("%s 님에게 귓속말을 보낼 수 없습니다."), *Target->GetCharacterName()));
			return;
		}
		Chat.TargetName = Target->GetCharacterName();
		Deliver(Target);
		if (Target != Sender)
		{
			FAPChatMessage Echo = Chat;
			Echo.bOutgoingWhisper = true;
			DeliverMessage(Echo);
		}
		break;
	}
	default:
		break;
	}
}

void UAPChatComponent::ServerExecuteCommand_Implementation(const FString& Command, const FString& Argument)
{
	ExecuteCommand(Command, Argument);
}

void UAPChatComponent::ExecuteCommand(const FString& Command, const FString& Argument)
{
	APlayerController* Controller = GetOwningController();
	UAPSocialComponent* Social = Controller ? Controller->FindComponentByClass<UAPSocialComponent>() : nullptr;
	UAPTradeComponent* Trade = Controller ? Controller->FindComponentByClass<UAPTradeComponent>() : nullptr;
	if (!Social) return;

	if (Command == TEXT("/invite")) Social->InviteToParty(Argument);
	else if (Command == TEXT("/leave")) Social->LeaveParty();
	else if (Command == TEXT("/kick")) Social->KickFromParty(Argument);
	else if (Command == TEXT("/leader")) Social->PromotePartyLeader(Argument);
	else if (Command == TEXT("/gcreate")) Social->CreateGuild(Argument);
	else if (Command == TEXT("/ginvite")) Social->InviteToGuild(Argument);
	else if (Command == TEXT("/gleave")) Social->LeaveGuild();
	else if (Command == TEXT("/gkick")) Social->KickFromGuild(Argument);
	else if (Command == TEXT("/gpromote")) Social->ChangeGuildRank(Argument, true);
	else if (Command == TEXT("/gdemote")) Social->ChangeGuildRank(Argument, false);
	else if (Command == TEXT("/gnotice")) Social->SetGuildNotice(Argument);
	else if (Command == TEXT("/friend")) Social->AddFriend(Argument);
	else if (Command == TEXT("/unfriend")) Social->RemoveFriend(Argument);
	else if (Command == TEXT("/block") || Command == TEXT("/차단")) Social->BlockPlayer(Argument);
	else if (Command == TEXT("/unblock") || Command == TEXT("/차단해제")) Social->UnblockPlayer(Argument);
	else if (Command == TEXT("/accept")) Social->RespondToInvite(true);
	else if (Command == TEXT("/decline")) Social->RespondToInvite(false);
	else if (Command == TEXT("/trade") && Trade) Trade->RequestTrade(Argument);
	else if (Command == TEXT("/who"))
	{
		TArray<FString> Names;
		for (const AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(this)) Names.Add(FString::Printf(TEXT("%s(Lv.%d)"), *Player->GetCharacterName(), Player->GetCharacterLevel()));
		SendSystemMessage(Controller, FString::Printf(TEXT("접속자 %d명: %s"), Names.Num(), *FString::Join(Names, TEXT(", "))));
	}
	else if (Command == TEXT("/emotes") || Command == TEXT("/감정표현"))
	{
		const APlayerCharacter* Character = Controller ? Cast<APlayerCharacter>(Controller->GetPawn()) : nullptr;
		TArray<FString> Names;
		if (Character) for (const FName& Name : Character->GetEmoteNames()) Names.Add(TEXT("/") + Name.ToString());
		SendSystemMessage(Controller, Names.IsEmpty() ? TEXT("등록된 감정표현이 없습니다.") : FString::Printf(TEXT("감정표현: %s"), *FString::Join(Names, TEXT(" "))));
	}
	else
	{
		// "/인사" -> the emote named 인사 on this character's Blueprint.
		APlayerCharacter* Character = Controller ? Cast<APlayerCharacter>(Controller->GetPawn()) : nullptr;
		const FName EmoteName(*Command.RightChop(1));
		if (Character && Character->HasEmote(EmoteName))
		{
			if (!Character->PlayEmote(EmoteName)) SendSystemMessage(Controller, TEXT("지금은 감정표현을 할 수 없습니다."));
		}
		else
		{
			SendSystemMessage(Controller, FString::Printf(TEXT("알 수 없는 명령어: %s  (/감정표현 으로 목록 보기)"), *Command));
		}
	}
}

void UAPChatComponent::DeliverMessage(const FAPChatMessage& Message)
{
	const APlayerController* Controller = GetOwningController();
	if (Controller && Controller->IsLocalController())
	{
		// Listen-server host: no RPC needed.
		ClientReceiveMessage_Implementation(Message);
	}
	else
	{
		ClientReceiveMessage(Message);
	}
}

void UAPChatComponent::ClientReceiveMessage_Implementation(const FAPChatMessage& Message)
{
	// Hide everything sent by players on my block list (system lines and my own echoes always pass).
	if (Message.Channel != EAPChatChannel::System && !Message.bOutgoingWhisper && !Message.SenderName.IsEmpty())
	{
		const APlayerController* Controller = GetOwningController();
		const UAPSocialComponent* Social = Controller ? Controller->FindComponentByClass<UAPSocialComponent>() : nullptr;
		if (Social && Social->IsBlocked(Message.SenderName)) return;
	}
	if (Message.Channel == EAPChatChannel::Whisper && !Message.bOutgoingWhisper) LastWhisperSender = Message.SenderName;
	AddToHistory(Message);
	OnChatMessageReceived.Broadcast(Message);
}

void UAPChatComponent::AddToHistory(const FAPChatMessage& Message)
{
	History.Add(Message);
	const int32 Limit = GetDefault<UAPMMOSettings>()->ChatHistorySize;
	if (History.Num() > Limit) History.RemoveAt(0, History.Num() - Limit);
}

void UAPChatComponent::SendSystemMessage(APlayerController* Target, const FString& Text)
{
	if (!Target || Text.IsEmpty()) return;
	if (UAPChatComponent* Component = Target->FindComponentByClass<UAPChatComponent>())
	{
		FAPChatMessage Message;
		Message.Channel = EAPChatChannel::System;
		Message.Message = Text;
		Message.ServerTime = Target->GetWorld() ? Target->GetWorld()->GetTimeSeconds() : 0.0f;
		Component->DeliverMessage(Message);
	}
}

void UAPChatComponent::BroadcastSystemMessage(const UObject* WorldContextObject, const FString& Text)
{
	for (const AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(WorldContextObject))
	{
		SendSystemMessage(UAPMMOLibrary::GetController(Player), Text);
	}
}
