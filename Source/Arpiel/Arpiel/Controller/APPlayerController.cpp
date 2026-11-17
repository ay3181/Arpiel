#include "Arpiel/Controller/APPlayerController.h"

#include "Arpiel/Character/NPC/APNPCBase.h"
#include "Arpiel/Character/Player/PlayerCharacter.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Object/APTreasureChest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Arpiel/UI/Inventory/APInventoryWidget.h"
#include "Arpiel/Item/APQuickslotComponent.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"

namespace PlayerInputAssets
{
	const TCHAR* MappingContext = TEXT("/Game/Arpiel/Input/IMC_Player.IMC_Player");
	const TCHAR* BasicAttack = TEXT("/Game/Arpiel/Input/IA_Attack.IA_Attack");
	const TCHAR* CameraZoom = TEXT("/Game/Arpiel/Input/IA_CameraZoom.IA_CameraZoom");
	const TCHAR* ClickMove = TEXT("/Game/Arpiel/Input/IA_ClickMove.IA_ClickMove");
	const TCHAR* Inventory = TEXT("/Game/Arpiel/Input/UI/IA_Inventory.IA_Inventory");
	const TCHAR* ShowStatus = TEXT("/Game/Arpiel/Input/UI/IA_ShowStatus.IA_ShowStatus");
	const TCHAR* CharacterWidget = TEXT("/Game/Arpiel/Blueprints/UI/GameScreen/CharacterStatus/WBP_Character");
}

AAPPlayerController::AAPPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MappingContextAsset(PlayerInputAssets::MappingContext);
	static ConstructorHelpers::FObjectFinder<UInputAction> BasicAttackAsset(PlayerInputAssets::BasicAttack);
	static ConstructorHelpers::FObjectFinder<UInputAction> CameraZoomAsset(PlayerInputAssets::CameraZoom);
	static ConstructorHelpers::FObjectFinder<UInputAction> ClickMoveAsset(PlayerInputAssets::ClickMove);
	static ConstructorHelpers::FObjectFinder<UInputAction> InventoryAsset(PlayerInputAssets::Inventory);
	static ConstructorHelpers::FObjectFinder<UInputAction> ShowStatusAsset(PlayerInputAssets::ShowStatus);
	static ConstructorHelpers::FClassFinder<UUserWidget> CharacterWidgetAsset(PlayerInputAssets::CharacterWidget);

	PlayerMappingContext = MappingContextAsset.Object;
	BasicAttackAction = BasicAttackAsset.Object;
	CameraZoomAction = CameraZoomAsset.Object;
	ClickMoveAction = ClickMoveAsset.Object;
	InventoryAction = InventoryAsset.Object;
	ShowStatusAction = ShowStatusAsset.Object;
	CharacterWidgetClass = CharacterWidgetAsset.Class;
}

void AAPPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (PlayerMappingContext)
		{
			InputSubsystem->AddMappingContext(PlayerMappingContext, 0);
		}
	}
}

void AAPPlayerController::BeginPlayingState()
{
	Super::BeginPlayingState();

	RefreshGameScreen();
}

void AAPPlayerController::RefreshGameScreen()
{
	const TSubclassOf<UAPUserWidget> DesiredGameScreenClass = GetGameScreenClass();
	if (!DesiredGameScreenClass)
	{
		return;
	}

	if (IsValid(GameScreenWidget) && GameScreenWidget->IsA(*DesiredGameScreenClass))
	{
		return;
	}

	if (IsValid(GameScreenWidget))
	{
		GameScreenWidget->RemoveFromParent();
		GameScreenWidget = nullptr;
	}

	GameScreenWidget = CreateWidget<UAPUserWidget>(this, DesiredGameScreenClass);
	if (IsValid(GameScreenWidget))
	{
		GameScreenWidget->AddToViewport(GameScreenZOrder);
	}
}

void AAPPlayerController::ToggleInventory()
{
	UAPUIManagerSubsystem* UIManager = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (!UIManager || !InventoryWidgetClass)
	{
		return;
	}

	InventoryWidget = Cast<UAPInventoryWidget>(UIManager->ToggleWidget(InventoryWidgetClass, InventoryZOrder));
}

void AAPPlayerController::ToggleCharacterWindow()
{
	if (IsValid(CharacterWidget) && CharacterWidget->IsInViewport())
	{
		CharacterWidget->RemoveFromParent();
		CharacterWidget = nullptr;
		return;
	}
	OpenCharacterWindow();
}

void AAPPlayerController::OpenCharacterWindow()
{
	if (IsValid(CharacterWidget) && CharacterWidget->IsInViewport())
	{
		return;
	}
	if (!CharacterWidgetClass)
	{
		return;
	}
	CharacterWidget = CreateWidget<UUserWidget>(this, CharacterWidgetClass);
	if (IsValid(CharacterWidget))
	{
		CharacterWidget->AddToViewport(CharacterWindowZOrder);
	}
}

void AAPPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);
	EnhancedInputComponent->BindAction(BasicAttackAction, ETriggerEvent::Started, this, &AAPPlayerController::BeginBasicAttackInput);
	EnhancedInputComponent->BindAction(BasicAttackAction, ETriggerEvent::Triggered, this, &AAPPlayerController::BasicAttack);
	EnhancedInputComponent->BindAction(BasicAttackAction, ETriggerEvent::Completed, this, &AAPPlayerController::EndBasicAttackInput);
	EnhancedInputComponent->BindAction(BasicAttackAction, ETriggerEvent::Canceled, this, &AAPPlayerController::EndBasicAttackInput);
	EnhancedInputComponent->BindAction(CameraZoomAction, ETriggerEvent::Triggered, this, &AAPPlayerController::HandleCameraZoom);
	EnhancedInputComponent->BindAction(ClickMoveAction, ETriggerEvent::Started, this, &AAPPlayerController::MoveToCursor);
	EnhancedInputComponent->BindAction(ClickMoveAction, ETriggerEvent::Triggered, this, &AAPPlayerController::MoveToCursor);
	EnhancedInputComponent->BindAction(InventoryAction, ETriggerEvent::Started, this, &AAPPlayerController::ToggleInventoryInput);
	EnhancedInputComponent->BindAction(ShowStatusAction, ETriggerEvent::Started, this, &AAPPlayerController::ToggleCharacterWindowInput);
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ThisClass::UseQuickslot1);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ThisClass::UseQuickslot2);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ThisClass::UseQuickslot3);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ThisClass::UseQuickslot4);
}

void AAPPlayerController::HandleCameraZoom(const FInputActionValue& Value)
{
	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->ZoomCamera(Value.Get<float>());
	}
}

void AAPPlayerController::MoveToCursor(const FInputActionValue& Value)
{
	if (const APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn()); PlayerCharacter && !PlayerCharacter->CanMove())
	{
		return;
	}

	FHitResult HitResult;
	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel1), false, HitResult))
	{
		UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, HitResult.ImpactPoint);
	}
}

void AAPPlayerController::BeginBasicAttackInput(const FInputActionValue& Value)
{
	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->SetBasicAttackInputHeld(true);
	}

	BasicAttack(Value);
}

void AAPPlayerController::EndBasicAttackInput(const FInputActionValue&)
{
	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->SetBasicAttackInputHeld(false);
	}
}

void AAPPlayerController::ToggleInventoryInput(const FInputActionValue&)
{
	ToggleInventory();
}

void AAPPlayerController::ToggleCharacterWindowInput(const FInputActionValue&)
{
	ToggleCharacterWindow();
}
void AAPPlayerController::UseQuickslot1() { UseQuickslot(0); }
void AAPPlayerController::UseQuickslot2() { UseQuickslot(1); }
void AAPPlayerController::UseQuickslot3() { UseQuickslot(2); }
void AAPPlayerController::UseQuickslot4() { UseQuickslot(3); }
void AAPPlayerController::UseQuickslot(int32 QuickslotIndex)
{
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
		if (UAPQuickslotComponent* Quickslots = APState->GetQuickslots()) Quickslots->UseSlot(QuickslotIndex);
}

void AAPPlayerController::BasicAttack(const FInputActionValue& Value)
{
	if (!GetWorld() || GetWorld()->GetTimeSeconds() < NextBasicAttackTime)
	{
		return;
	}

	APawn* PlayerPawn = GetPawn();
	FHitResult ChestHit;
	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ChestHit))
	{
		if (AAPTreasureChest* Chest = Cast<AAPTreasureChest>(ChestHit.GetActor()))
		{
			Chest->Interact(PlayerPawn);
			return; // A chest click never becomes an attack or a movement command.
		}
	}

	FHitResult HitResult;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	const bool bHasTarget = GetHitResultUnderCursorForObjects(ObjectTypes, false, HitResult);
	AActor* Target = bHasTarget ? HitResult.GetActor() : nullptr;
	if (Target == PlayerPawn)
	{
		Target = nullptr;
	}

	if (APNPCBase* NPC = Cast<APNPCBase>(Target))
	{
		NPC->Interact(PlayerPawn);
		return;
	}

	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(PlayerPawn);
	if (!PlayerPawn || !PlayerCharacter || !PlayerCharacter->CanAttack())
	{
		return;
	}

	FVector AimLocation;
	const bool bAimAtTarget = Target != nullptr;
	if (bAimAtTarget)
	{
		// For a selected monster, shoot at the actual cursor hit point instead
		// of the virtual projectile-height plane. Otherwise a quarter-view
		// camera can make a visually aligned shot pass beside its collision.
		AimLocation = HitResult.ImpactPoint.IsNearlyZero()
			? Target->GetActorLocation()
			: FVector(HitResult.ImpactPoint.X, HitResult.ImpactPoint.Y, HitResult.ImpactPoint.Z);
	}
	else if (!GetCursorAimLocationAtHeight(PlayerCharacter->GetBasicAttackProjectileAimHeight(), AimLocation))
	{
		return;
	}

	PlayerCharacter->SetAttackAimLocation(AimLocation);
	NextBasicAttackTime = GetWorld()->GetTimeSeconds() + BasicAttackCooldown;
	PlayerCharacter->BeginBasicAttack(Target);
	PlayerCharacter->FireBasicAttackProjectile(AimLocation, !bAimAtTarget);
}

void AAPPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// Keep turning toward the mouse during a swing and between swings while the attack input is held.
	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn());
	FVector AimLocation;
	if (PlayerCharacter && (PlayerCharacter->IsAttacking() || PlayerCharacter->IsBasicAttackInputHeld())
		&& GetCursorAimLocationAtHeight(PlayerCharacter->GetBasicAttackProjectileAimHeight(), AimLocation))
	{
		PlayerCharacter->SetAttackAimLocation(AimLocation);
	}
}

TSubclassOf<UAPUserWidget> AAPPlayerController::GetGameScreenClass() const
{
	const AAPGameState* APGameState = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	return APGameState && APGameState->IsInDungeon() ? DungeonHUDClass : TownHUDClass;
}

bool AAPPlayerController::GetCursorAimLocation(FVector& OutLocation) const
{
	FHitResult HitResult;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	if (GetHitResultUnderCursorForObjects(ObjectTypes, false, HitResult) && HitResult.GetActor() && HitResult.GetActor() != GetPawn())
	{
		OutLocation = HitResult.GetActor()->GetActorLocation();
		return true;
	}

	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel1), false, HitResult)
		|| GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, HitResult))
	{
		OutLocation = HitResult.ImpactPoint;
		return true;
	}

	return false;
}

bool AAPPlayerController::GetCursorAimLocationAtHeight(float AimHeight, FVector& OutLocation) const
{
	FVector RayOrigin;
	FVector RayDirection;
	if (!DeprojectMousePositionToWorld(RayOrigin, RayDirection) || FMath::IsNearlyZero(RayDirection.Z))
	{
		return false;
	}

	const float RayDistance = (AimHeight - RayOrigin.Z) / RayDirection.Z;
	if (RayDistance < 0.0f)
	{
		return false;
	}

	OutLocation = RayOrigin + RayDirection * RayDistance;
	return true;
}

void AAPPlayerController::DebugSkill(FName SkillId)
{
	AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	APawn* PlayerPawn = GetPawn();
	UWorld* World = GetWorld();
	FAPSkillDataRow Skill;
	if (!APPlayerState || !PlayerPawn || !World || !APPlayerState->GetSkillData(SkillId, Skill))
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 4.0f, FColor::Red, FString::Printf(TEXT("[DebugSkill] '%s' not found (SkillDataTable assigned on PlayerState?)"), *SkillId.ToString()));
		return;
	}

	// Resolve the cast point BEFORE committing, so a failed aim never spends mana/cooldown.
	FVector Center;
	if (!GetSkillTargetLocation(Skill.Range, Center))
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 4.0f, FColor::Yellow, TEXT("[DebugSkill] No ground under the cursor"));
		return;
	}

	const float Cost = APPlayerState->GetSkillManaCost(SkillId);
	if (!APPlayerState->TryCommitSkill(SkillId))
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 4.0f, FColor::Yellow, FString::Printf(TEXT("[DebugSkill] %s not ready: cooldown %.1fs, mana %.0f/%.0f"),
			*SkillId.ToString(), APPlayerState->GetSkillCooldownRemaining(SkillId), APPlayerState->GetMana(), Cost));
		return;
	}

	const int32 HitCount = FMath::Max(1, Skill.HitCount);
	const float Interval = FMath::Max(0.0f, Skill.HitInterval);
	const float Radius = Skill.AreaRadius;
	const int32 MaxTargets = Skill.MaxTargets;

	// Visualize: area circle + cast line from the player.
	const float DebugDuration = Interval * (HitCount - 1) + 1.0f;
	DrawDebugCircle(World, Center + FVector(0.0f, 0.0f, 5.0f), Radius, 48, FColor::Orange, false, DebugDuration, 0, 3.0f,
		FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
	DrawDebugLine(World, PlayerPawn->GetActorLocation(), Center, FColor::Cyan, false, 1.0f, 0, 1.5f);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 6.0f, FColor::Cyan, FString::Printf(
			TEXT("[DebugSkill] %s cast | dist %.0f/%.0f | radius %.0f | %d hit(s) every %.2fs | mana -%.0f (%.0f left) | CD %.1fs"),
			*SkillId.ToString(), FVector::Dist2D(PlayerPawn->GetActorLocation(), Center), Skill.Range, Radius, HitCount, Interval,
			Cost, APPlayerState->GetMana(), APPlayerState->GetSkillCooldown(SkillId)));
	}

	auto DoHit = [this, SkillId, Center, Radius, MaxTargets, HitCount](int32 HitIndex)
	{
		float Total = 0.0f;
		FString HitLog;
		const int32 NumHit = ApplySkillAreaHit(SkillId, Center, Radius, MaxTargets, Total, HitLog);
		if (UWorld* HitWorld = GetWorld())
		{
			DrawDebugCircle(HitWorld, Center + FVector(0.0f, 0.0f, 8.0f), Radius, 48, NumHit > 0 ? FColor::Red : FColor::White, false, 0.25f, 0, 6.0f,
				FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), false);
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 6.0f, NumHit > 0 ? FColor::Green : FColor::Silver, FString::Printf(
				TEXT("[DebugSkill] %s hit %d/%d | %d enemy(s):%s | total %.0f"),
				*SkillId.ToString(), HitIndex + 1, HitCount, NumHit, HitLog.IsEmpty() ? TEXT(" -") : *HitLog, Total));
		}
	};

	if (Interval <= 0.0f)
	{
		for (int32 Hit = 0; Hit < HitCount; ++Hit)
		{
			DoHit(Hit);
		}
		return;
	}

	DoHit(0);
	for (int32 Hit = 1; Hit < HitCount; ++Hit)
	{
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [DoHit, Hit]() { DoHit(Hit); }), Interval * Hit, false);
	}
}

bool AAPPlayerController::SnapToGround(FVector& InOutLocation) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(APSkillGroundSnap), false, GetPawn());
	FHitResult Hit;
	const FVector Start = InOutLocation + FVector(0.0f, 0.0f, 500.0f);
	const FVector End = InOutLocation - FVector(0.0f, 0.0f, 2000.0f);
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_GameTraceChannel1, Params))
	{
		InOutLocation = Hit.ImpactPoint;
		return true;
	}
	return false;
}

bool AAPPlayerController::GetSkillTargetLocation(float MaxRange, FVector& OutLocation) const
{
	const APawn* PlayerPawn = GetPawn();
	if (!PlayerPawn)
	{
		return false;
	}

	// Same ground channel as click-to-move, so the point is always on the floor (not on an enemy's capsule).
	FVector Target;
	FHitResult HitResult;
	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel1), false, HitResult))
	{
		Target = HitResult.ImpactPoint;
	}
	else
	{
		// Cursor over the void/sky: use the plane at our feet.
		const float FeetZ = PlayerPawn->GetActorLocation().Z - PlayerPawn->GetSimpleCollisionHalfHeight();
		if (!GetCursorAimLocationAtHeight(FeetZ, Target))
		{
			return false;
		}
	}

	if (MaxRange > 0.0f)
	{
		const FVector Origin = PlayerPawn->GetActorLocation();
		FVector2D Offset(Target.X - Origin.X, Target.Y - Origin.Y);
		if (Offset.SizeSquared() > FMath::Square(MaxRange))
		{
			// Out of range: pull the point back to max range along the same direction, then put it back on the floor.
			Offset = Offset.GetSafeNormal() * MaxRange;
			Target.X = Origin.X + Offset.X;
			Target.Y = Origin.Y + Offset.Y;
			SnapToGround(Target);
		}
	}

	OutLocation = Target;
	return true;
}

int32 AAPPlayerController::ApplySkillAreaHit(FName SkillId, const FVector& Center, float Radius, int32 MaxTargets, float& OutTotalDamage, FString& OutLog)
{
	OutTotalDamage = 0.0f;
	OutLog.Reset();

	AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	const UWorld* World = GetWorld();
	if (!APPlayerState || !World || Radius <= 0.0f)
	{
		return 0;
	}

	// Vertical capsule so the area is a "cylinder" on the floor: enemies of any height whose capsule touches the circle get hit.
	const float HalfHeight = Radius + 200.0f;
	const FVector QueryCenter = Center + FVector(0.0f, 0.0f, 100.0f);
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(APSkillArea), false, GetPawn());
	World->OverlapMultiByObjectType(Overlaps, QueryCenter, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeCapsule(Radius, HalfHeight), Params);

	TArray<AEnemyBase*> Enemies;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AEnemyBase* Enemy = Cast<AEnemyBase>(Overlap.GetActor());
		if (Enemy && !Enemy->IsDead())
		{
			Enemies.AddUnique(Enemy); // one enemy can have several overlapping components
		}
	}

	Enemies.Sort([&Center](const AEnemyBase& A, const AEnemyBase& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Center) < FVector::DistSquared2D(B.GetActorLocation(), Center);
	});
	if (MaxTargets > 0 && Enemies.Num() > MaxTargets)
	{
		Enemies.SetNum(MaxTargets);
	}

	for (AEnemyBase* Enemy : Enemies)
	{
		bool bCritical = false;
		const float Dealt = APPlayerState->ApplySkillHit(SkillId, Enemy, bCritical);
		OutTotalDamage += Dealt;
		OutLog += FString::Printf(TEXT(" %s %.0f%s"), *Enemy->GetEnemyDisplayName().ToString(), Dealt, bCritical ? TEXT("!") : TEXT(""));
	}
	return Enemies.Num();
}

void AAPPlayerController::DebugRefillMana()
{
	if (AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		APPlayerState->RestoreMana(APPlayerState->GetMaxMana());
	}
}
