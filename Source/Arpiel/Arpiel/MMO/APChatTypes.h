#pragma once

#include "CoreMinimal.h"
#include "APChatTypes.generated.h"

UENUM(BlueprintType)
enum class EAPChatChannel : uint8
{
	System  UMETA(DisplayName = "System"),
	Say     UMETA(DisplayName = "Say (nearby)"),
	Party   UMETA(DisplayName = "Party"),
	Guild   UMETA(DisplayName = "Guild"),
	Whisper UMETA(DisplayName = "Whisper"),
	World   UMETA(DisplayName = "World")
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPChatMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Chat") EAPChatChannel Channel = EAPChatChannel::System;
	/** Character name of the sender (empty for System). */
	UPROPERTY(BlueprintReadOnly, Category = "Chat") FString SenderName;
	/** Whisper target (for the sender's own echo) - empty otherwise. */
	UPROPERTY(BlueprintReadOnly, Category = "Chat") FString TargetName;
	UPROPERTY(BlueprintReadOnly, Category = "Chat") FString Message;
	/** Server world time in seconds when the message was routed. */
	UPROPERTY(BlueprintReadOnly, Category = "Chat") float ServerTime = 0.0f;
	/** True on the sender's copy of their own whisper. */
	UPROPERTY(BlueprintReadOnly, Category = "Chat") bool bOutgoingWhisper = false;
};
