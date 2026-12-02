// Shared data for the social UI (friends, requests, block list, user list, guild lists).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Arpiel/MMO/Persistence/APSaveTypes.h"
#include "APSocialTypes.generated.h"

/** Where a player row / right-click menu comes from (decides which buttons make sense). */
UENUM(BlueprintType)
enum class EAPPlayerMenuContext : uint8
{
	World           UMETA(DisplayName = "World (right click on a character)"),
	UserList        UMETA(DisplayName = "User List"),
	Friend          UMETA(DisplayName = "Friend"),
	SentRequest     UMETA(DisplayName = "Sent Friend Request"),
	ReceivedRequest UMETA(DisplayName = "Received Friend Request"),
	GuildMember     UMETA(DisplayName = "Guild Member"),
	Contribution    UMETA(DisplayName = "Guild Contribution Ranking"),
	Party           UMETA(DisplayName = "Party Member")
};

/** One row of any player list. Fields that a list does not use stay at their defaults. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPPlayerRowData
{
	GENERATED_BODY()

	/** Character name ("성 이름"). */
	UPROPERTY(BlueprintReadOnly, Category = "Social") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Social") int32 Level = 0;
	/** Character table row: class weapon icon, head portrait ... (see UAPUILibrary). */
	UPROPERTY(BlueprintReadOnly, Category = "Social") FDataTableRowHandle CharacterRow;
	UPROPERTY(BlueprintReadOnly, Category = "Social") bool bOnline = false;
	UPROPERTY(BlueprintReadOnly, Category = "Social") int32 CombatPower = 0;
	/** Friend request comment ("한마디"). */
	UPROPERTY(BlueprintReadOnly, Category = "Social") FString Message;
	UPROPERTY(BlueprintReadOnly, Category = "Social|Guild") EAPGuildRank GuildRank = EAPGuildRank::None;
	/** "2026.11.27" */
	UPROPERTY(BlueprintReadOnly, Category = "Social|Guild") FString JoinedDate;
	UPROPERTY(BlueprintReadOnly, Category = "Social|Guild") int32 Contribution = 0;
	/** Contribution ranking position (1 = top). 0 = not ranked. */
	UPROPERTY(BlueprintReadOnly, Category = "Social|Guild") int32 Ranking = 0;
};

/** Everything the friends window needs, sent by the server on request / on change. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPSocialSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Social") TArray<FAPPlayerRowData> Friends;
	/** Requests I sent that wait for an answer. */
	UPROPERTY(BlueprintReadOnly, Category = "Social") TArray<FAPPlayerRowData> SentRequests;
	/** Requests other players sent me. */
	UPROPERTY(BlueprintReadOnly, Category = "Social") TArray<FAPPlayerRowData> ReceivedRequests;
	UPROPERTY(BlueprintReadOnly, Category = "Social") TArray<FString> BlockedNames;
	/** Bus stops this account has reached on foot (town map warps). */
	UPROPERTY(BlueprintReadOnly, Category = "Social") TArray<FName> UnlockedTownStops;
};

/** One row of the guild list tab. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPGuildListEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString GuildName;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString MasterName;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 Level = 1;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 MemberCount = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 MaxMembers = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") EAPGuildJoinPolicy JoinPolicy = EAPGuildJoinPolicy::Instant;
	/** For the viewer: an application to this guild is waiting. */
	UPROPERTY(BlueprintReadOnly, Category = "Guild") bool bApplied = false;
};

/** My guild header (level, members ...). */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPGuildInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Guild") bool bHasGuild = false;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString GuildName;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString Notice;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 Level = 1;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 Experience = 0;
	/** Experience needed for the next level (0 = max level). */
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 ExperienceToNextLevel = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 MemberCount = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") int32 MaxMembers = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") EAPGuildJoinPolicy JoinPolicy = EAPGuildJoinPolicy::Instant;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") EAPGuildRank MyRank = EAPGuildRank::None;
};
