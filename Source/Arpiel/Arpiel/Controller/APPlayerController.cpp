#include "Arpiel/Controller/APPlayerController.h"

#include "Arpiel/Character/NPC/APNPCBase.h"
#include "Arpiel/Character/Player/PlayerCharacter.h"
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
}

AAPPlayerController::AAPPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MappingContextAsset(PlayerInputAssets::MappingContext);
	static ConstructorHelpers::FObjectFinder<UInputAction> BasicAttackAsset(PlayerInputAssets::BasicAttack);
	static ConstructorHelpers::FObjectFinder<UInputAction> CameraZoomAsset(PlayerInputAssets::CameraZoom);
	static ConstructorHelpers::FObjectFinder<UInputAction> ClickMoveAsset(PlayerInputAssets::ClickMove);

	PlayerMappingContext = MappingContextAsset.Object;
	BasicAttackAction = BasicAttackAsset.Object;
	CameraZoomAction = CameraZoomAsset.Object;
	ClickMoveAction = ClickMoveAsset.Object;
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

void AAPPlayerController::BasicAttack(const FInputActionValue& Value)
{
	if (!GetWorld() || GetWorld()->GetTimeSeconds() < NextBasicAttackTime)
	{
		return;
	}

	FHitResult HitResult;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	const bool bHasTarget = GetHitResultUnderCursorForObjects(ObjectTypes, false, HitResult);
	AActor* Target = bHasTarget ? HitResult.GetActor() : nullptr;
	APawn* PlayerPawn = GetPawn();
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
