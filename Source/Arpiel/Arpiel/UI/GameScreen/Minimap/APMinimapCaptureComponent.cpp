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
	// The Blueprint render target is only a template. Never render into the shared asset.
	bCaptureEveryFrame = false;
	bCaptureOnMovement = false;
	bAlwaysPersistRenderingState = true;

	SetRelativeLocation(FVector(0.0f, 0.0f, 3000.0f));
	SetUsingAbsoluteRotation(true);
}

void UAPMinimapCaptureComponent::BeginPlay()
{
	// Blueprint defaults may still point at the shared asset and request per-frame capture.
	bCaptureEveryFrame = false;
	Super::BeginPlay();
	InitializeForLocalPlayer();
}

void UAPMinimapCaptureComponent::InitializeForLocalPlayer()
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}
	if (MinimapWidget)
	{
		// Already set up (PossessedBy can run before BeginPlay, and BeginPlay resets
		// bCaptureEveryFrame). Make sure the capture keeps running.
		bCaptureEveryFrame = true;
		SetComponentTickEnabled(true);
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController());
	if (!TextureTarget || !MinimapWidgetClass || !PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	// Several PIE windows can share the same asset in one process. Give every local pawn
	// its own render target so another window cannot overwrite this player's map.
	UTextureRenderTarget2D* TemplateTarget = TextureTarget.Get();
	UTextureRenderTarget2D* LocalTarget = NewObject<UTextureRenderTarget2D>(this, NAME_None, RF_Transient);
	LocalTarget->ClearColor = TemplateTarget->ClearColor;
	LocalTarget->AddressX = TemplateTarget->AddressX;
	LocalTarget->AddressY = TemplateTarget->AddressY;
	LocalTarget->InitCustomFormat(FMath::Max(1, TemplateTarget->SizeX), FMath::Max(1, TemplateTarget->SizeY),
		TemplateTarget->GetFormat(), TemplateTarget->bForceLinearGamma);
	TextureTarget = LocalTarget;
	bCaptureEveryFrame = true;
	SetComponentTickEnabled(true);
	HideActorComponents(OwnerPawn);
	UpdateCaptureRotation();

	MinimapWidget = CreateWidget<UAPMinimapWidget>(PlayerController, MinimapWidgetClass);
	if (MinimapWidget)
	{
		MinimapWidget->SetMapTexture(TextureTarget.Get());
		MinimapWidget->AddToViewport(WidgetZOrder);
		InitializePlacedActorMarkers();
	}
}

void UAPMinimapCaptureComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MinimapWidget)
	{
		MinimapWidget->CloseWindow();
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
