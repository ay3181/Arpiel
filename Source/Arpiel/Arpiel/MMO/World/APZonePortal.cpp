#include "Arpiel/MMO/World/APZonePortal.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APGameMode.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

AAPZonePortal::AAPZonePortal()
{
	PrimaryActorTick.bCanEverTick = false;
	// Portal actors are passed to server RPCs by the interaction and confirmation flows.
	// They must be network-addressable so clients' actor references resolve on the server.
	bReplicates = true;
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetBoxExtent(FVector(100.0f, 100.0f, 150.0f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetRootComponent(TriggerBox);
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AAPZonePortal::HandleOverlap);
}

void AAPZonePortal::HandleOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (!HasAuthority() || !bTravelOnOverlap || PopupWidgetClass || !DungeonId.IsNone()) return;
	if (const APawn* Pawn = Cast<APawn>(OtherActor))
	{
		UsePortal(Pawn->GetPlayerState<AAPPlayerState>());
	}
}

bool AAPZonePortal::CanInteract(const APawn* Player) const
{
	return IsValid(Player) && FVector::DistSquared2D(GetActorLocation(), Player->GetActorLocation()) <= FMath::Square(InteractionRange);
}

bool AAPZonePortal::UsePortal(AAPPlayerState* Player)
{
	if (!HasAuthority() || !Player) return false;
	if (!DungeonId.IsNone())
	{
		UAPMMOLibrary::Notify(Player, TEXT("던전 입구입니다. 상호작용해서 입장 창을 열어 주세요."));
		return false;
	}
	if (TargetMap.IsNull())
	{
		UAPMMOLibrary::Notify(Player, TEXT("포탈 목적지 맵(Target Map)이 지정되지 않았습니다."));
		return false;
	}
	if (Player->GetCharacterLevel() < RequiredLevel)
	{
		UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("레벨 %d 이상만 입장할 수 있습니다."), RequiredLevel));
		return false;
	}
	AAPGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AAPGameMode>() : nullptr;
	return GameMode && GameMode->TravelPlayerToZone(Player, TargetMap, TargetServerAddress, bRequirePartyLeader);
}
