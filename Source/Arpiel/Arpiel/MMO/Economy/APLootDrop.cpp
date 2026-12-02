#include "Arpiel/MMO/Economy/APLootDrop.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

namespace APLoot
{
	/** "Bag full" chat line at most every few seconds per player. */
	static TMap<TWeakObjectPtr<AAPPlayerState>, double> LastFullNotice;

	static void NotifyBagFull(AAPPlayerState* Player, double Now)
	{
		if (LastFullNotice.Num() > 64)
		{
			for (auto It = LastFullNotice.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
		}
		double& Last = LastFullNotice.FindOrAdd(TWeakObjectPtr<AAPPlayerState>(Player), -1000.0);
		if (Now - Last < 3.0) return;
		Last = Now;
		UAPMMOLibrary::Notify(Player, TEXT("가방이 가득 차서 아이템을 획득할 수 없습니다."));
	}

	static float Arc(float Alpha) { return 4.0f * Alpha * (1.0f - Alpha); }
}

AAPLootDrop::AAPLootDrop()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bOnlyRelevantToOwner = true; // personal: only the receiver's connection gets this actor
	SetReplicateMovement(false);

	ClickVolume = CreateDefaultSubobject<USphereComponent>(TEXT("ClickVolume"));
	ClickVolume->InitSphereRadius(40.0f);
	// No collision: clicks go through to the floor (walk onto the item to pick it up).
	ClickVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(ClickVolume);

	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(ClickVolume);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Visual);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAPLootDrop::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAPLootDrop, Items);
	DOREPLIFETIME(AAPLootDrop, Gold);
	DOREPLIFETIME_CONDITION(AAPLootDrop, LaunchOrigin, COND_InitialOnly);
}

void AAPLootDrop::BeginPlay()
{
	Super::BeginPlay();
	SpawnTime = GetWorld()->GetTimeSeconds();
	if (HasAuthority()) SetLifeSpan(GetDefault<UAPMMOSettings>()->LootLifetimeSeconds);

	if (!IsVisibleLocally())
	{
		// Listen server: somebody else's drop. Dedicated server: nothing to draw.
		Visual->SetVisibility(false, true);
		if (GetNetMode() == NM_DedicatedServer || GetNetMode() == NM_ListenServer) SetActorTickInterval(0.1f);
		return;
	}
	Phase = EVisualPhase::Pop;
	PhaseTime = 0.0f;
	const FVector Start = FVector(LaunchOrigin).IsNearlyZero() ? GetActorLocation() : FVector(LaunchOrigin);
	Visual->SetRelativeLocation(Start - GetActorLocation());
	OnLootUpdated();
}

void AAPLootDrop::InitPersonalLoot(const FAPItemSlot& InItem, int32 InGold, AAPPlayerState* InReceiver, const FVector& InLaunchOrigin)
{
	if (!HasAuthority()) return;
	Items.Reset();
	if (!InItem.IsEmpty()) Items.Add(InItem);
	APItemSlots::SyncRefs(Items);
	Items.RemoveAll([](const FAPItemSlot& Slot) { return Slot.IsEmpty(); });
	Gold = FMath::Max(0, InGold);
	Receiver = InReceiver;
	LaunchOrigin = InLaunchOrigin;
	if (Items.IsEmpty() && Gold <= 0) { Destroy(); return; }
	if (IsVisibleLocally())
	{
		Visual->SetRelativeLocation(InLaunchOrigin - GetActorLocation());
		OnLootUpdated();
	}
}

AAPLootDrop* AAPLootDrop::SpawnPersonalDrop(UWorld* World, TSubclassOf<AAPLootDrop> DropClass, AAPPlayerState* Receiver,
	const FAPItemSlot& Item, int32 InGold, const FVector& Origin, ULevel* Level, const AActor* IgnoreActor)
{
	APlayerController* ReceiverController = UAPMMOLibrary::GetController(Receiver);
	if (!World || !ReceiverController || (Item.IsEmpty() && InGold <= 0)) return nullptr;
	if (!DropClass) DropClass = GetDefault<UAPMMOSettings>()->DefaultLootDropClass.LoadSynchronous();
	if (!DropClass) DropClass = AAPLootDrop::StaticClass();

	// Random landing spot around Origin, snapped to the floor.
	const FVector2D Offset2D = FMath::RandPointInCircle(GetDefault<UAPMMOSettings>()->LootScatterRadius);
	FVector Landing = Origin + FVector(Offset2D.X, Offset2D.Y, 0.0f);
	FHitResult Floor;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(APLootFloor), false, IgnoreActor);
	if (const APawn* ReceiverPawn = Receiver->GetPawn()) Query.AddIgnoredActor(ReceiverPawn);
	if (World->LineTraceSingleByChannel(Floor, Landing + FVector(0.0f, 0.0f, 200.0f), Landing - FVector(0.0f, 0.0f, 600.0f), ECC_WorldStatic, Query))
	{
		Landing = Floor.ImpactPoint + FVector(0.0f, 0.0f, 20.0f);
	}

	FActorSpawnParameters Params;
	Params.Owner = ReceiverController; // + bOnlyRelevantToOwner: only this player receives the drop
	Params.OverrideLevel = Level;       // e.g. a dungeon copy: the drop goes away with it
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AAPLootDrop* Drop = World->SpawnActor<AAPLootDrop>(DropClass, Landing, FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Params);
	if (Drop) Drop->InitPersonalLoot(Item, InGold, Receiver, Origin);
	return Drop;
}

void AAPLootDrop::OnRep_Loot()
{
	APItemSlots::ResolveRefs(Items, this);
	OnLootUpdated();
}

FAPItemSlot AAPLootDrop::GetItem() const
{
	return Items.Num() > 0 ? Items[0] : FAPItemSlot();
}

UTexture2D* AAPLootDrop::GetItemIcon() const
{
	return Items.Num() > 0 && Items[0].Item ? Items[0].Item->Icon.Get() : nullptr;
}

bool AAPLootDrop::IsVisibleLocally() const
{
	switch (GetNetMode())
	{
	case NM_DedicatedServer: return false;
	case NM_ListenServer:
	{
		const APlayerController* OwnerController = Cast<APlayerController>(GetOwner());
		return OwnerController && OwnerController->IsLocalController();
	}
	default: return true; // standalone, or a client (only the owner receives it)
	}
}

bool AAPLootDrop::CanBePickedUpBy(const AAPPlayerState* Player) const
{
	if (!Player || Player->IsDead() || bCollected) return false;
	if (HasAuthority() && Receiver.IsValid()) return Receiver.Get() == Player;
	return Player->GetOwner() != nullptr && Player->GetOwner() == GetOwner();
}

// ------------------------------------------------------------------ server pickup

bool AAPLootDrop::GiveToReceiver(AAPPlayerState* Player)
{
	if (Gold > 0) { Player->AddGold(Gold); Gold = 0; }
	UAPInventoryComponent* Inventory = Player->GetInventory();
	for (int32 Index = Items.Num() - 1; Index >= 0 && Inventory; --Index)
	{
		FAPItemSlot& Slot = Items[Index];
		if (!Slot.Item) { Items.RemoveAt(Index); continue; }
		if (Slot.Item->IsEquipment())
		{
			if (Inventory->AddEquipmentItem(Slot)) Items.RemoveAt(Index);
			continue;
		}
		int32 Added = 0;
		Inventory->AddItem(Slot.Item, Slot.Quantity, Added);
		Slot.Quantity -= Added;
		if (Slot.Quantity <= 0) Items.RemoveAt(Index);
	}
	ForceNetUpdate();
	return Items.IsEmpty() && Gold <= 0;
}

void AAPLootDrop::CollectBy(AAPPlayerState* Player)
{
	bCollected = true;
	MulticastCollected(Player ? Player->GetPawn() : nullptr);
	SetLifeSpan(CollectDuration + 0.5f); // let the owner's client finish the fly-in
}

bool AAPLootDrop::TryPickup(AAPPlayerState* Player)
{
	if (!HasAuthority() || !CanBePickedUpBy(Player)) return false;
	const APawn* Pawn = Player->GetPawn();
	if (!Pawn || FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) > GetDefault<UAPMMOSettings>()->LootPickupRange) return false;
	if (GiveToReceiver(Player))
	{
		CollectBy(Player);
		return true;
	}
	MulticastBounced();
	APLoot::NotifyBagFull(Player, GetWorld()->GetTimeSeconds());
	return false;
}

void AAPLootDrop::UpdateAutoPickup(float DeltaSeconds)
{
	AAPPlayerState* Player = Receiver.Get();
	if (!Player || bCollected) return;
	if (GetWorld()->GetTimeSeconds() - SpawnTime < PopDuration) return; // let it land first

	const APawn* Pawn = Player->GetPawn();
	const float Radius = GetDefault<UAPMMOSettings>()->LootAutoPickupRadius;
	const bool bInside = Pawn && !Player->IsDead()
		&& FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) <= Radius
		&& FMath::Abs(Pawn->GetActorLocation().Z - GetActorLocation().Z) <= 250.0f;

	if (!bInside)
	{
		bReceiverInside = false;
		return;
	}
	if (!bReceiverInside)
	{
		// Just stepped on it.
		bReceiverInside = true;
		RetryElapsed = 0.0f;
		if (GiveToReceiver(Player)) { CollectBy(Player); return; }
		MulticastBounced();
		APLoot::NotifyBagFull(Player, GetWorld()->GetTimeSeconds());
		return;
	}
	// Still standing on it: quietly retry in case room was made.
	RetryElapsed += DeltaSeconds;
	if (RetryElapsed >= 0.5f)
	{
		RetryElapsed = 0.0f;
		const bool bHadContent = Items.Num() > 0 || Gold > 0;
		if (bHadContent && GiveToReceiver(Player)) CollectBy(Player);
	}
}

// ------------------------------------------------------------------ owner-side visuals

void AAPLootDrop::MulticastCollected_Implementation(AActor* Collector)
{
	if (!IsVisibleLocally()) return;
	Phase = EVisualPhase::Collect;
	PhaseTime = 0.0f;
	CollectStart = Visual->GetComponentLocation();
	CollectTarget = Collector;
	OnLootCollected(Collector);
}

void AAPLootDrop::MulticastBounced_Implementation()
{
	if (!IsVisibleLocally() || Phase == EVisualPhase::Collect || Phase == EVisualPhase::Done) return;
	Phase = EVisualPhase::Bounce;
	PhaseTime = 0.0f;
	OnLootBounced();
}

void AAPLootDrop::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority()) UpdateAutoPickup(DeltaSeconds);
	if (IsVisibleLocally()) UpdateVisual(DeltaSeconds);
}

void AAPLootDrop::UpdateVisual(float DeltaSeconds)
{
	PhaseTime += DeltaSeconds;
	IdleTime += DeltaSeconds;
	const float IdleZ = IdleBobHeight * (1.0f + FMath::Sin(IdleTime * 2.0f * PI * 0.6f));
	Visual->AddRelativeRotation(FRotator(0.0f, IdleSpinDegreesPerSecond * DeltaSeconds, 0.0f));

	switch (Phase)
	{
	case EVisualPhase::Pop:
	{
		// Flies out of the enemy and lands on its spot.
		const float Alpha = FMath::Clamp(PhaseTime / PopDuration, 0.0f, 1.0f);
		const FVector Start = FVector(LaunchOrigin).IsNearlyZero() ? GetActorLocation() : FVector(LaunchOrigin);
		const FVector Offset = FMath::Lerp(Start - GetActorLocation(), FVector(0.0f, 0.0f, IdleZ), Alpha);
		Visual->SetRelativeLocation(Offset + FVector(0.0f, 0.0f, PopHeight * APLoot::Arc(Alpha)));
		if (Alpha >= 1.0f) Phase = EVisualPhase::Idle;
		break;
	}
	case EVisualPhase::Idle:
		Visual->SetRelativeLocation(FVector(0.0f, 0.0f, IdleZ));
		break;

	case EVisualPhase::Bounce:
	{
		// Bag full: hop and land again.
		const float Alpha = FMath::Clamp(PhaseTime / BounceDuration, 0.0f, 1.0f);
		Visual->SetRelativeLocation(FVector(0.0f, 0.0f, IdleZ + BounceHeight * APLoot::Arc(Alpha)));
		if (Alpha >= 1.0f) Phase = EVisualPhase::Idle;
		break;
	}
	case EVisualPhase::Collect:
	{
		// Jumps up and into the character's center, shrinking away.
		const float Alpha = FMath::Clamp(PhaseTime / CollectDuration, 0.0f, 1.0f);
		const AActor* Target = CollectTarget.Get();
		const FVector End = Target ? Target->GetActorLocation() : CollectStart;
		const FVector Location = FMath::Lerp(CollectStart, End, Alpha * Alpha) + FVector(0.0f, 0.0f, CollectArcHeight * APLoot::Arc(Alpha));
		Visual->SetWorldLocation(Location);
		Visual->SetRelativeScale3D(FVector(FMath::Lerp(1.0f, 0.15f, Alpha)));
		if (Alpha >= 1.0f)
		{
			Visual->SetVisibility(false, true);
			Phase = EVisualPhase::Done;
		}
		break;
	}
	case EVisualPhase::Done:
		break;
	}
}
