#include "Arpiel/Character/NPC/APNPCBase.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

APNPCBase::APNPCBase()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
	GetCharacterMovement()->bOrientRotationToMovement = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

bool APNPCBase::Interact(APawn* Player)
{
	if (!CanInteract(Player))
	{
		return false;
	}

	InteractingPlayer = Player;
	if (bFaceInteractingPlayer)
	{
		FacePlayer(Player);
	}

	OnConversationStarted(Player);
	return true;
}

void APNPCBase::EndInteraction(APawn* Player)
{
	if (!Player || Player != InteractingPlayer)
	{
		return;
	}

	APawn* PreviousPlayer = InteractingPlayer;
	InteractingPlayer = nullptr;
	OnConversationEnded(PreviousPlayer);
}

bool APNPCBase::CanInteract(const APawn* Player) const
{
	if (!bInteractionEnabled || !Player || InteractingPlayer)
	{
		return false;
	}

	return FVector::DistSquared2D(GetActorLocation(), Player->GetActorLocation()) <= FMath::Square(InteractionRange);
}

FText APNPCBase::GetInteractionPrompt() const
{
	return InteractionPrompt.IsEmpty() ? NSLOCTEXT("NPC", "TalkPrompt", "Talk") : InteractionPrompt;
}

void APNPCBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (InteractingPlayer)
	{
		APawn* PreviousPlayer = InteractingPlayer;
		InteractingPlayer = nullptr;
		OnConversationEnded(PreviousPlayer);
	}

	Super::EndPlay(EndPlayReason);
}

void APNPCBase::FacePlayer(const APawn* Player)
{
	FVector Direction = Player->GetActorLocation() - GetActorLocation();
	Direction.Z = 0.0f;
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.0f, Direction.Rotation().Yaw, 0.0f));
	}
}
