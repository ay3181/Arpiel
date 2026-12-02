#include "Arpiel/Object/APDestructibleObject.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/MMO/Dungeon/APInstanceSubsystem.h"
#include "Components/SceneComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Net/UnrealNetwork.h"

AAPDestructibleObject::AAPDestructibleObject()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(true);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	FractureCollection = CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("FractureCollection"));
	FractureCollection->SetupAttachment(Root);
	FractureCollection->SetIsReplicated(true);
}

void AAPDestructibleObject::BeginPlay()
{
	Super::BeginPlay();
	// CurrentHealth is runtime state; each placed Blueprint instance starts at
	// the MaxHealth selected in its class defaults.
	if (HasAuthority() && !bDestroyed)
	{
		CurrentHealth = MaxHealth;
	}
}

float AAPDestructibleObject::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (!HasAuthority() || bDestroyed || DamageAmount <= 0.0f) return 0.0f;
	const float AppliedDamage = FMath::Min(DamageAmount, CurrentHealth);
	CurrentHealth = FMath::Max(0.0f, CurrentHealth - DamageAmount);
	OnDamaged(CurrentHealth, MaxHealth);
	if (CurrentHealth <= 0.0f)
	{
		FVector HitLocation = GetActorLocation();
		if (DamageEvent.GetTypeID() == FPointDamageEvent::ClassID)
		{
			HitLocation = static_cast<const FPointDamageEvent&>(DamageEvent).HitInfo.ImpactPoint;
		}
		DestroyShared(EventInstigator, HitLocation);
	}
	return AppliedDamage;
}

void AAPDestructibleObject::DestroyShared(AController* DestroyingController, const FVector& HitLocation)
{
	if (bDestroyed) return;
	bDestroyed = true;
	if (AAPGameState* GameState = GetWorld()->GetGameState<AAPGameState>()) GameState->RegisterDestructibleDestroyed(this);
	if (HasAuthority()) UAPInstanceSubsystem::NotifyDestructibleDestroyed(this);
	SetActorEnableCollision(false);
	if (AAPPlayerState* PlayerState = DestroyingController ? DestroyingController->GetPlayerState<AAPPlayerState>() : nullptr) PlayerState->AddGold(GoldReward);
	PlayFracture(DestroyingController, HitLocation);
	MulticastPlayFracture(DestroyingController);
	ForceNetUpdate();
}

void AAPDestructibleObject::PlayFracture(AController* DestroyingController, const FVector& HitLocation)
{
	if (bFracturePlayed) return;
	bFracturePlayed = true;
	if (FractureCollection) FractureCollection->ApplyExternalStrain(0, HitLocation, FractureRadius, 1, 1.0f, FractureStrain);
	OnDestroyed(DestroyingController);
}

void AAPDestructibleObject::OnRep_Destroyed()
{
	if (bDestroyed) { SetActorEnableCollision(false); PlayFracture(nullptr, GetActorLocation()); }
}

void AAPDestructibleObject::MulticastPlayFracture_Implementation(AController* DestroyingController)
{
	PlayFracture(DestroyingController, GetActorLocation());
}

void AAPDestructibleObject::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAPDestructibleObject, CurrentHealth);
	DOREPLIFETIME(AAPDestructibleObject, bDestroyed);
}
