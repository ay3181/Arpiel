#include "Arpiel/UI/GameScreen/Minimap/APMinimapCaptureComponent.h"

#include "Arpiel/UI/GameScreen/Minimap/APMinimapWidget.h"
#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/NPC/APNPCBase.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"

UAPMinimapCaptureComponent::UAPMinimapCaptureComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	ProjectionType = ECameraProjectionMode::Orthographic;
	OrthoWidth = 4000.0f;
	CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	bCaptureEveryFrame = true;
	bCaptureOnMovement = false;
	bAlwaysPersistRenderingState = true;

	SetRelativeLocation(FVector(0.0f, 0.0f, 3000.0f));
	SetUsingAbsoluteRotation(true);
}

void UAPMinimapCaptureComponent::BeginPlay()
{
	Super::BeginPlay();
	InitializeForLocalPlayer();
}

void UAPMinimapCaptureComponent::InitializeForLocalPlayer()
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled() || MinimapWidget)
	{
		return;
	}

	bCaptureEveryFrame = true;
	SetComponentTickEnabled(true);
	HideActorComponents(OwnerPawn);
	UpdateCaptureRotation();

	if (MinimapWidgetClass && TextureTarget)
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController()))
		{
			MinimapWidget = CreateWidget<UAPMinimapWidget>(PlayerController, MinimapWidgetClass);
			if (MinimapWidget)
			{
				MinimapWidget->SetMapTexture(TextureTarget.Get());
				MinimapWidget->AddToViewport(WidgetZOrder);
				InitializePlacedActorMarkers();
			}
		}
	}
}

void UAPMinimapCaptureComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MinimapWidget)
	{
		MinimapWidget->RemoveFromParent();
		MinimapWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void UAPMinimapCaptureComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateCaptureRotation();
	MarkerSyncElapsed += DeltaTime;
	if (MinimapWidget && MarkerSyncElapsed >= 1.0f)
	{
		MarkerSyncElapsed = 0.0f;
		SyncDynamicMarkers();
	}
	if (MinimapWidget)
	{
		MinimapWidget->RefreshActorMarkers(GetOwner()->GetActorLocation(), GetOwner()->GetActorForwardVector(), GetRightVector(), GetUpVector(), OrthoWidth);
	}
}

void UAPMinimapCaptureComponent::InitializePlacedActorMarkers()
{
	UWorld* World = GetWorld();
	if (!World || !MinimapWidget)
	{
		return;
	}

	TArray<AActor*> Enemies;
	for (TActorIterator<AEnemyBase> It(World); It; ++It)
	{
		Enemies.Add(*It);
	}

	TArray<AActor*> NPCs;
	for (TActorIterator<APNPCBase> It(World); It; ++It)
	{
		NPCs.Add(*It);
	}

	MinimapWidget->InitializeActorMarkers(Enemies, NPCs);
}

void UAPMinimapCaptureComponent::UpdateCaptureRotation()
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	const float CaptureYaw = bRotateMapWithOwner ? OwnerActor->GetActorRotation().Yaw : 0.0f;
	SetWorldRotation(FRotator(-90.0f, CaptureYaw, 0.0f));
}

void UAPMinimapCaptureComponent::SyncDynamicMarkers()
{
	UWorld* World = GetWorld();
	if (!World || !MinimapWidget)
	{
		return;
	}

	TArray<AActor*> Enemies;
	for (TActorIterator<AEnemyBase> It(World); It; ++It)
	{
		if (!It->IsDead()) Enemies.Add(*It);
	}

	TArray<AActor*> Players;
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		if (*It != GetOwner() && It->GetPlayerState() && !Cast<AEnemyBase>(*It)) Players.Add(*It);
	}

	MinimapWidget->SyncDynamicMarkers(Enemies, Players);
}
