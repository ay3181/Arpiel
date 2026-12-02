#include "Arpiel/Character/NPC/APNPCBase.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Arpiel/UI/GameScreen/Common/APActorNameplateComponent.h"
#include "Arpiel/UI/GameScreen/Common/APActorNameplateWidget.h"
#include "UObject/ConstructorHelpers.h"

APNPCBase::APNPCBase()
{
	PrimaryActorTick.bCanEverTick = false;
	CapsuleComponent = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsuleComponent"));
	SetRootComponent(CapsuleComponent);
	CapsuleComponent->InitCapsuleSize(42.0f, 88.0f);
	CapsuleComponent->SetCollisionProfileName(TEXT("Pawn"));

	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh0"));
	Mesh->SetupAttachment(CapsuleComponent);
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
	Mesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	NameplateComponent = CreateDefaultSubobject<UAPActorNameplateComponent>(TEXT("NPCNameplate"));
	NameplateComponent->SetupAttachment(CapsuleComponent);
	NameplateComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 85.0f));
	static ConstructorHelpers::FClassFinder<UAPActorNameplateWidget> NameplateWidget(
		TEXT("/Game/Arpiel/UI/GameScreen/Object/WBP_NameTagWidget"));
	if (NameplateWidget.Succeeded())
	{
		NameplateComponent->SetWidgetClass(NameplateWidget.Class);
	}

	bReplicates = true;
}

void APNPCBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (NameplateComponent)
	{
		const FText NameplateText = !DisplayName.IsEmpty()
			? DisplayName
			: (GetNpcId().IsNone() ? FText::FromString(GetActorNameOrLabel()) : FText::FromName(GetNpcId()));
		NameplateComponent->SetDisplayName(NameplateText);
	}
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
