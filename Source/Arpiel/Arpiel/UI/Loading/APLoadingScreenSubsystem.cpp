#include "Arpiel/UI/Loading/APLoadingScreenSubsystem.h"

#include "AsyncLoadingScreen.h"
#include "AsyncLoadingScreenLibrary.h"
#include "Framework/Application/SlateApplication.h"
#include "ContentStreaming.h"
#include "Engine/World.h"
#include "LoadingScreenSettings.h"
#include "MoviePlayer.h"
#include "ShaderPipelineCache.h"
#include "UObject/UObjectGlobals.h"

#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogAPLoadingScreen, Log, All);

bool UAPLoadingScreenSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

void UAPLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// The movie player is disabled in the editor process (PIE), so there is nothing to hold open there.
	if (!IsMoviePlayerEnabled())
	{
		return;
	}

	PreLoadMapHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UAPLoadingScreenSubsystem::HandlePreLoadMap);
	PostWorldInitHandle = FWorldDelegates::OnPostWorldInitialization.AddUObject(this, &UAPLoadingScreenSubsystem::HandlePostWorldInit);
	MovieFinishedHandle = GetMoviePlayer()->OnMoviePlaybackFinished().AddUObject(this, &UAPLoadingScreenSubsystem::HandleMoviePlaybackFinished);
}

void UAPLoadingScreenSubsystem::Deinitialize()
{
	StopWaiting();
	FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadMapHandle);
	FWorldDelegates::OnPostWorldInitialization.Remove(PostWorldInitHandle);
	if (MovieFinishedHandle.IsValid() && IsMoviePlayerEnabled())
	{
		GetMoviePlayer()->OnMoviePlaybackFinished().Remove(MovieFinishedHandle);
	}
	Super::Deinitialize();
}

void UAPLoadingScreenSubsystem::AddLoadingBlocker(const FName BlockerName)
{
	LoadingBlockers.Add(BlockerName);
}

void UAPLoadingScreenSubsystem::RemoveLoadingBlocker(const FName BlockerName)
{
	LoadingBlockers.Remove(BlockerName);
}

void UAPLoadingScreenSubsystem::HandlePreLoadMap(const FString& MapName)
{
	StopWaiting();
	bLoadingScreenActive = UAsyncLoadingScreenLibrary::GetIsEnableLoadingScreen();
	LoadingScreenStartTime = FPlatformTime::Seconds();
}

void UAPLoadingScreenSubsystem::HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS)
{
	// Only the game world being loaded behind an active loading screen.
	if (!bLoadingScreenActive || bWaitingForWorld || !World || !World->IsGameWorld() || !FSlateApplication::IsInitialized())
	{
		return;
	}

	// The first map is covered by the Startup screen (already playing), later maps by the Default screen.
	const ULoadingScreenSettings* Settings = GetDefault<ULoadingScreenSettings>();
	const bool bStartup = FAsyncLoadingScreenModule::IsAvailable() && FAsyncLoadingScreenModule::Get().IsStartupLoadingScreen();
	const FALoadingScreenSettings& Active = bStartup ? Settings->StartupLoadingScreen : Settings->DefaultLoadingScreen;
	bEngineTicksBehindScreen = Active.bAllowEngineTick;
	ActiveMinDisplayTime = Active.MinimumLoadingScreenDisplayTime;

	bWaitingForWorld = true;
	bBlockingPassDone = false;
	PostLoadTime = FPlatformTime::Seconds();
	StableSinceTime = 0.0;
	LoadingWorld = World;

	// Registered while LoadMap is still running, so it is in place before the movie player's PostLoadMap
	// handler enters its wait loop (that handler runs before ours would). Slate is ticked on the game thread
	// in that loop every frame even with engine ticking off, so the timeout can always fire.
	PostTickHandle = FSlateApplication::Get().OnPostTick().AddUObject(this, &UAPLoadingScreenSubsystem::TickReadiness);
	WorldBeginPlayHandle = World->OnWorldBeginPlay.AddUObject(this, &UAPLoadingScreenSubsystem::HandleWorldBeginPlay);
}

void UAPLoadingScreenSubsystem::HandleWorldBeginPlay()
{
	if (UWorld* World = LoadingWorld.Get())
	{
		World->OnWorldBeginPlay.Remove(WorldBeginPlayHandle);
	}
	WorldBeginPlayHandle.Reset();

	// Standalone/listen server: BeginPlay runs inside LoadMap, while the loading screen still animates on its own thread.
	if (bWaitingForWorld && !bEngineTicksBehindScreen && !bBlockingPassDone)
	{
		FinishPendingWorkBlocking();
		PostLoadTime = FPlatformTime::Seconds();
	}
}

void UAPLoadingScreenSubsystem::HandleMoviePlaybackFinished()
{
	// Closed by StopMovie, a key press, or the movie player itself.
	bLoadingScreenActive = false;
	StopWaiting();
}

bool UAPLoadingScreenSubsystem::IsWorldReady(FString& OutReason) const
{
	if (IsAsyncLoading())
	{
		OutReason = TEXT("async package loading");
		return false;
	}
	if (!LoadingBlockers.IsEmpty())
	{
		OutReason = FString::Printf(TEXT("%d Blueprint blocker(s)"), LoadingBlockers.Num());
		return false;
	}
	if (const int32 Wanting = IStreamingManager::Get().GetNumWantingResources(); Wanting > 0)
	{
		OutReason = FString::Printf(TEXT("%d streaming resource(s)"), Wanting);
		return false;
	}
	if (const uint32 Pso = FShaderPipelineCache::NumPrecompilesRemaining(); Pso > 0)
	{
		OutReason = FString::Printf(TEXT("%u PSO precompile(s)"), Pso);
		return false;
	}
#if WITH_EDITOR
	// Uncooked runs (Play in Standalone Game) compile shaders and assets on demand.
	if (GShaderCompilingManager && GShaderCompilingManager->GetNumRemainingJobs() > 0)
	{
		OutReason = FString::Printf(TEXT("%d shader job(s)"), GShaderCompilingManager->GetNumRemainingJobs());
		return false;
	}
	if (const int32 Assets = FAssetCompilingManager::Get().GetNumRemainingAssets(); Assets > 0)
	{
		OutReason = FString::Printf(TEXT("%d asset compilation(s)"), Assets);
		return false;
	}
#endif
	return true;
}

void UAPLoadingScreenSubsystem::FinishPendingWorkBlocking()
{
	bBlockingPassDone = true;
	const double StartTime = FPlatformTime::Seconds();

	FlushAsyncLoading();
#if WITH_EDITOR
	// Uncooked runs (Play in Standalone Game) compile on demand; finish it now instead of popping in later.
	FAssetCompilingManager::Get().FinishAllCompilation();
	if (GShaderCompilingManager)
	{
		GShaderCompilingManager->FinishAllCompilation();
	}
#endif
	// Pull in full-resolution textures/meshes for the loaded level before it is shown.
	IStreamingManager::Get().StreamAllResources(StreamingTimeLimit);

	UE_LOG(LogAPLoadingScreen, Log, TEXT("Finished pending loading work in %.2fs."), FPlatformTime::Seconds() - StartTime);
}

void UAPLoadingScreenSubsystem::TickReadiness(float DeltaTime)
{
	if (!bWaitingForWorld || !IsInGameThread())
	{
		return;
	}

	if (!bEngineTicksBehindScreen && !bBlockingPassDone)
	{
		// Network clients begin play only after replication, which cannot happen without engine tick.
		// Run the pass from here instead (the screen pauses its animation meanwhile).
		const UWorld* World = LoadingWorld.Get();
		if (World && !World->HasBegunPlay() && World->GetNetMode() != NM_Client)
		{
			return; // Still inside LoadMap; BeginPlay will run the pass.
		}
		FinishPendingWorkBlocking();
		PostLoadTime = FPlatformTime::Seconds();
	}

	const double Now = FPlatformTime::Seconds();
	FString Reason;
	// Without engine ticking the blocking pass already ran; only PSO precompiles (background threads) are left.
	bool bReady = true;
	if (bEngineTicksBehindScreen)
	{
		bReady = IsWorldReady(Reason);
	}
	else if (const uint32 Pso = FShaderPipelineCache::NumPrecompilesRemaining(); Pso > 0)
	{
		bReady = false;
		Reason = FString::Printf(TEXT("%u PSO precompile(s)"), Pso);
	}
	StableSinceTime = bReady ? (StableSinceTime > 0.0 ? StableSinceTime : Now) : 0.0;

	// StopMovie() bypasses the plugin's own minimum display time, so honour it here.
	const bool bMinTimeMet = ActiveMinDisplayTime <= 0.0f || (Now - LoadingScreenStartTime) >= ActiveMinDisplayTime;
	const bool bStable = bReady && (Now - StableSinceTime) >= StableTimeRequired;
	const bool bTimedOut = MaxWaitTime > 0.0f && (Now - PostLoadTime) >= MaxWaitTime;

	if ((bStable && bMinTimeMet) || bTimedOut)
	{
		if (bTimedOut && !bReady)
		{
			UE_LOG(LogAPLoadingScreen, Warning, TEXT("Loading screen timed out after %.1fs, still waiting on %s."), MaxWaitTime, *Reason);
		}
		else
		{
			UE_LOG(LogAPLoadingScreen, Log, TEXT("World ready %.2fs after LoadMap; closing loading screen."), Now - PostLoadTime);
		}

		StopWaiting();
		UAsyncLoadingScreenLibrary::StopLoadingScreen();
	}
}

void UAPLoadingScreenSubsystem::StopWaiting()
{
	bWaitingForWorld = false;
	if (UWorld* World = LoadingWorld.Get())
	{
		World->OnWorldBeginPlay.Remove(WorldBeginPlayHandle);
	}
	WorldBeginPlayHandle.Reset();
	LoadingWorld.Reset();
	if (PostTickHandle.IsValid())
	{
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().OnPostTick().Remove(PostTickHandle);
		}
		PostTickHandle.Reset();
	}
}
