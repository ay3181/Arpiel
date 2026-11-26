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
#include "Arpiel/UI/Skill/APSkillBookWidget.h"
#include "Arpiel/UI/GameScreen/APDungeonResultWidget.h"
#include "Arpiel/Gameplay/APSkillQuickslotComponent.h"
#include "Arpiel/Gameplay/Skill/APSkillActor.h"
#include "Arpiel/Item/APQuickslotComponent.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
AAPPlayerController::AAPPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

void AAPPlayerController::CopyConfiguredDefaultsFrom(const AAPPlayerController& Source)
{
	PlayerMappingContext = Source.PlayerMappingContext;
	BasicAttackAction = Source.BasicAttackAction;
	CameraZoomAction = Source.CameraZoomAction;
	ClickMoveAction = Source.ClickMoveAction;
	InventoryAction = Source.InventoryAction;
	ShowStatusAction = Source.ShowStatusAction;
	SkillBookAction = Source.SkillBookAction;
	Quickslot1Action = Source.Quickslot1Action;
	Quickslot2Action = Source.Quickslot2Action;
	Quickslot3Action = Source.Quickslot3Action;
	Quickslot4Action = Source.Quickslot4Action;
	SkillQuickslot1Action = Source.SkillQuickslot1Action;
	SkillQuickslot2Action = Source.SkillQuickslot2Action;
	SkillQuickslot3Action = Source.SkillQuickslot3Action;
	SkillQuickslot4Action = Source.SkillQuickslot4Action;
	SkillQuickslot5Action = Source.SkillQuickslot5Action;
	SkillQuickslot6Action = Source.SkillQuickslot6Action;
	SkillQuickslot7Action = Source.SkillQuickslot7Action;
	SkillQuickslot8Action = Source.SkillQuickslot8Action;
	UltimateSkillAction = Source.UltimateSkillAction;
	TownHUDClass = Source.TownHUDClass;
	DungeonHUDClass = Source.DungeonHUDClass;
	GameScreenZOrder = Source.GameScreenZOrder;
	DungeonResultWidgetClass = Source.DungeonResultWidgetClass;
	DungeonResultZOrder = Source.DungeonResultZOrder;
	InventoryWidgetClass = Source.InventoryWidgetClass;
	InventoryZOrder = Source.InventoryZOrder;
	SkillBookWidgetClass = Source.SkillBookWidgetClass;
	SkillBookZOrder = Source.SkillBookZOrder;
	CharacterWidgetClass = Source.CharacterWidgetClass;
	CharacterWindowZOrder = Source.CharacterWindowZOrder;
	BasicAttackCooldown = Source.BasicAttackCooldown;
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

void AAPPlayerController::ToggleSkillWindow()
{
	UAPUIManagerSubsystem* UIManager = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (UIManager && SkillBookWidgetClass) SkillBookWidget = Cast<UAPSkillBookWidget>(UIManager->ToggleWidget(SkillBookWidgetClass, SkillBookZOrder));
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
	if (BasicAttackAction)
	{
		EnhancedInputComponent->BindAction(BasicAttackAction, ETriggerEvent::Started, this, &ThisClass::BeginBasicAttackInput);
		EnhancedInputComponent->BindAction(BasicAttackAction, ETriggerEvent::Triggered, this, &ThisClass::BasicAttack);
		EnhancedInputComponent->BindAction(BasicAttackAction, ETriggerEvent::Completed, this, &ThisClass::EndBasicAttackInput);
		EnhancedInputComponent->BindAction(BasicAttackAction, ETriggerEvent::Canceled, this, &ThisClass::EndBasicAttackInput);
	}
	if (CameraZoomAction) EnhancedInputComponent->BindAction(CameraZoomAction, ETriggerEvent::Triggered, this, &ThisClass::HandleCameraZoom);
	if (ClickMoveAction)
	{
		EnhancedInputComponent->BindAction(ClickMoveAction, ETriggerEvent::Started, this, &ThisClass::MoveToCursor);
		EnhancedInputComponent->BindAction(ClickMoveAction, ETriggerEvent::Triggered, this, &ThisClass::MoveToCursor);
	}
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ThisClass::InteractWithTreasureChest);
	// Skill aiming: left click casts, right click / Esc cancels. These legacy key bindings must not consume
	// the key, otherwise the Enhanced Input actions on the same mouse buttons (move / attack) would stop working.
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &ThisClass::HandleRightMouseReleased).bConsumeInput = false;
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ThisClass::HandleLeftMousePressed).bConsumeInput = false;
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &ThisClass::HandleLeftMouseReleased).bConsumeInput = false;
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ThisClass::HandleCancelKeyPressed).bConsumeInput = false;
	if (InventoryAction) EnhancedInputComponent->BindAction(InventoryAction, ETriggerEvent::Started, this, &ThisClass::ToggleInventoryInput);
	if (ShowStatusAction) EnhancedInputComponent->BindAction(ShowStatusAction, ETriggerEvent::Started, this, &ThisClass::ToggleCharacterWindowInput);
	if (SkillBookAction) EnhancedInputComponent->BindAction(SkillBookAction, ETriggerEvent::Started, this, &ThisClass::ToggleSkillWindowInput);
	if (Quickslot1Action) EnhancedInputComponent->BindAction(Quickslot1Action, ETriggerEvent::Started, this, &ThisClass::UseQuickslot, 0);
	if (Quickslot2Action) EnhancedInputComponent->BindAction(Quickslot2Action, ETriggerEvent::Started, this, &ThisClass::UseQuickslot, 1);
	if (Quickslot3Action) EnhancedInputComponent->BindAction(Quickslot3Action, ETriggerEvent::Started, this, &ThisClass::UseQuickslot, 2);
	if (Quickslot4Action) EnhancedInputComponent->BindAction(Quickslot4Action, ETriggerEvent::Started, this, &ThisClass::UseQuickslot, 3);
	if (SkillQuickslot1Action) EnhancedInputComponent->BindAction(SkillQuickslot1Action, ETriggerEvent::Started, this, &ThisClass::UseSkillQuickslot, 0);
	if (SkillQuickslot2Action) EnhancedInputComponent->BindAction(SkillQuickslot2Action, ETriggerEvent::Started, this, &ThisClass::UseSkillQuickslot, 1);
	if (SkillQuickslot3Action) EnhancedInputComponent->BindAction(SkillQuickslot3Action, ETriggerEvent::Started, this, &ThisClass::UseSkillQuickslot, 2);
	if (SkillQuickslot4Action) EnhancedInputComponent->BindAction(SkillQuickslot4Action, ETriggerEvent::Started, this, &ThisClass::UseSkillQuickslot, 3);
	if (SkillQuickslot5Action) EnhancedInputComponent->BindAction(SkillQuickslot5Action, ETriggerEvent::Started, this, &ThisClass::UseSkillQuickslot, 4);
	if (SkillQuickslot6Action) EnhancedInputComponent->BindAction(SkillQuickslot6Action, ETriggerEvent::Started, this, &ThisClass::UseSkillQuickslot, 5);
	if (SkillQuickslot7Action) EnhancedInputComponent->BindAction(SkillQuickslot7Action, ETriggerEvent::Started, this, &ThisClass::UseSkillQuickslot, 6);
	if (SkillQuickslot8Action) EnhancedInputComponent->BindAction(SkillQuickslot8Action, ETriggerEvent::Started, this, &ThisClass::UseSkillQuickslot, 7);
	if (UltimateSkillAction) EnhancedInputComponent->BindAction(UltimateSkillAction, ETriggerEvent::Started, this, &ThisClass::UseUltimateSkill);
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
	if (IsMouseReservedForSkill())
	{
		return;
	}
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

void AAPPlayerController::InteractWithTreasureChest()
{
	// Right click while aiming = cancel the skill (and nothing else for this click).
	if (IsAimingSkill())
	{
		CancelSkillAiming();
		bSuppressRightMouseUntilRelease = true;
		return;
	}

	if (const APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn()); PlayerCharacter && !PlayerCharacter->CanMove())
	{
		return;
	}

	FHitResult ChestHit;
	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ChestHit))
	{
		if (AAPTreasureChest* Chest = Cast<AAPTreasureChest>(ChestHit.GetActor()))
		{
			Chest->Interact(GetPawn());
		}
	}
}

void AAPPlayerController::BeginBasicAttackInput(const FInputActionValue& Value)
{
	if (IsMouseReservedForSkill())
	{
		return;
	}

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
void AAPPlayerController::ToggleSkillWindowInput(const FInputActionValue&)
{
	ToggleSkillWindow();
}
void AAPPlayerController::UseQuickslot(const FInputActionValue&, const int32 QuickslotIndex)
{
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
		if (UAPQuickslotComponent* Quickslots = APState->GetQuickslots()) Quickslots->UseSlot(QuickslotIndex);
}
void AAPPlayerController::UseSkillQuickslot(const FInputActionValue&, const int32 QuickslotIndex)
{
	if (AAPPlayerState* State = GetPlayerState<AAPPlayerState>()) if (UAPSkillQuickslotComponent* Quickslots = State->GetSkillQuickslots()) if (const FName SkillId = Quickslots->GetSkill(QuickslotIndex); !SkillId.IsNone()) BeginSkillAiming(SkillId);
}
void AAPPlayerController::UseUltimateSkill(const FInputActionValue&)
{
	if (AAPPlayerState* State = GetPlayerState<AAPPlayerState>()) if (UAPSkillQuickslotComponent* Quickslots = State->GetSkillQuickslots()) if (const FName SkillId = Quickslots->GetUltimateSkill(); !SkillId.IsNone()) BeginSkillAiming(SkillId);
}

void AAPPlayerController::BeginSkillAiming(FName SkillId)
{
	if (SkillId.IsNone())
	{
		return;
	}

	// Same key again = cancel.
	if (AimingSkillId == SkillId)
	{
		CancelSkillAiming();
		return;
	}

	AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	if (!APPlayerState || !GetPawn())
	{
		return;
	}

	// Don't enter aiming for a skill that can't be cast anyway.
	if (!APPlayerState->CanUseSkill(SkillId))
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow, FString::Printf(TEXT("[Skill] %s not ready: cooldown %.1fs, mana %.0f/%.0f"),
				*SkillId.ToString(), APPlayerState->GetSkillCooldownRemaining(SkillId), APPlayerState->GetMana(), APPlayerState->GetSkillManaCost(SkillId)));
		}
		return;
	}

	// Stop a held basic attack so it doesn't keep firing while aiming.
	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->SetBasicAttackInputHeld(false);
	}

	// Another skill key while aiming simply switches to that skill.
	AimingSkillId = SkillId;
}

void AAPPlayerController::CancelSkillAiming()
{
	AimingSkillId = NAME_None;
}

void AAPPlayerController::ConfirmSkillAiming()
{
	const FName SkillId = AimingSkillId;
	AimingSkillId = NAME_None;
	if (!SkillId.IsNone())
	{
		// DebugSkill reads the mouse point right now, which is exactly where the preview was drawn.
		DebugSkill(SkillId);
	}
}

void AAPPlayerController::HandleLeftMousePressed()
{
	if (!IsAimingSkill())
	{
		return;
	}
	bSuppressLeftMouseUntilRelease = true;
	ConfirmSkillAiming();
}

void AAPPlayerController::HandleLeftMouseReleased()
{
	bSuppressLeftMouseUntilRelease = false;
}

void AAPPlayerController::HandleRightMouseReleased()
{
	bSuppressRightMouseUntilRelease = false;
}

void AAPPlayerController::HandleCancelKeyPressed()
{
	CancelSkillAiming();
}

bool AAPPlayerController::IsMouseReservedForSkill() const
{
	return IsAimingSkill() || bSuppressLeftMouseUntilRelease || bSuppressRightMouseUntilRelease;
}

void AAPPlayerController::DrawSkillAimPreview()
{
	AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	APawn* PlayerPawn = GetPawn();
	FAPSkillDataRow Skill;
	if (!APPlayerState || !PlayerPawn || !APPlayerState->GetSkillData(AimingSkillId, Skill))
	{
		CancelSkillAiming();
		return;
	}

	// Mana dropped, died, etc. while aiming.
	if (!APPlayerState->CanUseSkill(AimingSkillId))
	{
		CancelSkillAiming();
		return;
	}

	FVector Target;
	if (!GetSkillTargetLocation(Skill.Range, Target))
	{
		return;
	}

	const AAPSkillActor* Previewer = Skill.SkillActorClass
		? Skill.SkillActorClass->GetDefaultObject<AAPSkillActor>()
		: GetDefault<AAPSkillActor>();
	if (Previewer)
	{
		Previewer->DrawAimPreview(GetWorld(), PlayerPawn, Target, Skill);
	}
}

void AAPPlayerController::BasicAttack(const FInputActionValue& Value)
{
	if (IsMouseReservedForSkill())
	{
		return;
	}

	if (!GetWorld() || GetWorld()->GetTimeSeconds() < NextBasicAttackTime)
	{
		return;
	}

	APawn* PlayerPawn = GetPawn();
	FHitResult ChestHit;
	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ChestHit)
		&& Cast<AAPTreasureChest>(ChestHit.GetActor()))
	{
		// Right-click opens the chest through InteractWithTreasureChest; do not
		// also fire a basic attack if the same mouse button is mapped to one.
		return;
	}

	FHitResult HitResult;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_GameTraceChannel2));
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
	if (IsLocalController() && !IsValid(DungeonResultWidget)) OpenDungeonResult();

	// The aim preview follows the mouse every frame until left click (cast) or right click / Esc (cancel).
	if (IsAimingSkill())
	{
		DrawSkillAimPreview();
	}

	// Keep turning toward the mouse during a swing and between swings while the attack input is held.
	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn());
	FVector AimLocation;
	if (PlayerCharacter && (PlayerCharacter->IsAttacking() || PlayerCharacter->IsBasicAttackInputHeld())
		&& GetCursorAimLocationAtHeight(PlayerCharacter->GetBasicAttackProjectileAimHeight(), AimLocation))
	{
		PlayerCharacter->SetAttackAimLocation(AimLocation);
	}
}

UAPDungeonResultWidget* AAPPlayerController::OpenDungeonResult()
{
	if (!IsLocalController() || !DungeonResultWidgetClass) return nullptr;
	const AAPGameState* State = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	if (!State) return nullptr;
	const FAPDungeonResult Result = State->GetDungeonResult();
	if (!Result.bFinished) return nullptr;

	if (!IsValid(DungeonResultWidget))
	{
		DungeonResultWidget = CreateWidget<UAPDungeonResultWidget>(this, DungeonResultWidgetClass);
	}
	if (IsValid(DungeonResultWidget))
	{
		DungeonResultWidget->SetResult(Result);
		if (!DungeonResultWidget->IsInViewport()) DungeonResultWidget->AddToViewport(DungeonResultZOrder);
	}
	return DungeonResultWidget;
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
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_GameTraceChannel2));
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

	// Skills with their own actor (flower field, crane, ...) run their logic there.
	if (Skill.SkillActorClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = PlayerPawn;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AAPSkillActor* SkillActor = World->SpawnActor<AAPSkillActor>(Skill.SkillActorClass, PlayerPawn->GetActorLocation(), FRotator::ZeroRotator, SpawnParams))
		{
			SkillActor->InitSkill(SkillId, APPlayerState, Center);
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 4.0f, FColor::Cyan, FString::Printf(TEXT("[DebugSkill] %s cast (actor %s) | mana -%.0f (%.0f left) | CD %.1fs"),
				*SkillId.ToString(), *Skill.SkillActorClass->GetName(), Cost, APPlayerState->GetMana(), APPlayerState->GetSkillCooldown(SkillId)));
		}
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

	// Vertical capsule so the area is a "cylinder" on the floor: enemies of any height whose hit capsule touches the circle get hit.
	const float HalfHeight = Radius + 200.0f;
	const FVector QueryCenter = Center + FVector(0.0f, 0.0f, 100.0f);
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(APSkillArea), false, GetPawn());
	World->OverlapMultiByObjectType(Overlaps, QueryCenter, FQuat::Identity, FCollisionObjectQueryParams(ECC_GameTraceChannel2),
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
