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
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Arpiel/UI/Phone/APPhoneWidget.h"
#include "Arpiel/UI/Settings/APClientSettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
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
#include "Arpiel/Core/APGameMode.h"
#include "Arpiel/MMO/Social/APChatComponent.h"
#include "Arpiel/MMO/Economy/APLootDrop.h"
#include "Arpiel/MMO/Progression/APQuestComponent.h"
#include "Arpiel/MMO/Economy/APShopNPC.h"
#include "Arpiel/MMO/Dungeon/APDungeonNPC.h"
#include "Arpiel/MMO/Dungeon/APInstanceSubsystem.h"
#include "Arpiel/MMO/Party/APPartyFinderComponent.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Arpiel/MMO/UI/Dungeon/APDungeonWidgets.h"
#include "Arpiel/MMO/World/APZonePortal.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/UI/Chat/APChatWidget.h"
#include "Arpiel/MMO/UI/Dungeon/APRespawnWidget.h"
#include "Arpiel/MMO/UI/Economy/APTradeWidget.h"
#include "Arpiel/MMO/UI/Economy/APShopWidget.h"
#include "Arpiel/MMO/UI/Social/APInvitePopupWidget.h"
#include "Arpiel/MMO/UI/Social/APPlayerContextMenuWidget.h"
#include "Arpiel/MMO/UI/Social/APFriendRequestPopups.h"
#include "Arpiel/MMO/UI/Chat/APWhisperWindowWidget.h"
#include "Arpiel/MMO/UI/Party/APPartyFinderWidget.h"
#include "Arpiel/MMO/UI/World/APTownMapWidget.h"
#include "Arpiel/MMO/Social/APSocialDirectorySubsystem.h"
#include "Arpiel/MMO/World/APTownBus.h"
#include "Arpiel/MMO/World/APTownTypes.h"
#include "Arpiel/UI/Character/APCharacterWidget.h"
#include "Arpiel/UI/Story/APQuestDialogueWidget.h"
#include "Arpiel/UI/Story/APQuestDialogueData.h"
#include "Arpiel/Gameplay/APStoryDialogueController.h"
#include "Arpiel/Core/APGameInstance.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Arpiel/UI/Common/APNotificationPopupWidget.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Blueprint/WidgetLayoutLibrary.h"

namespace APNPCDialogueMode
{
	constexpr uint8 Menu = 0;
	/** "대화": DT_NPCDialogue group. */
	constexpr uint8 GeneralScript = 1;
	/** DT_QuestDialogue Offer rows (sub quest offer, or main quest final lines). */
	constexpr uint8 QuestOfferLines = 2;
	/** DT_QuestDialogue Report rows (sub quest report). */
	constexpr uint8 QuestReportLines = 3;
	/** Accept (and, for sub quests, Decline) shown. */
	constexpr uint8 QuestOfferPrompt = 4;
	/** Main quest script playing in WBP_StoryDialogue; the NPC widget is hidden. */
	constexpr uint8 QuestStory = 5;
	constexpr uint8 WaitingForQuest = 6;
}

namespace APQuestStoryFollowUp
{
	constexpr uint8 None = 0;
	/** After the offer script: DT_QuestDialogue Offer rows, then Accept only. */
	constexpr uint8 OfferLines = 1;
	/** After the report script: turn in and end the conversation. */
	constexpr uint8 FinishReport = 2;
}

AAPPlayerController::AAPPlayerController()
{
	bShowMouseCursor = true;
	bEnableMouseOverEvents = true; // Fires ActorBeginCursorOver / ActorEndCursorOver (enemy focus mark)
	DefaultMouseCursor = EMouseCursor::Default;
	ChatComponent = CreateDefaultSubobject<UAPChatComponent>(TEXT("Chat"));
	SocialComponent = CreateDefaultSubobject<UAPSocialComponent>(TEXT("Social"));
	TradeComponent = CreateDefaultSubobject<UAPTradeComponent>(TEXT("Trade"));
	PartyFinderComponent = CreateDefaultSubobject<UAPPartyFinderComponent>(TEXT("PartyFinder"));
	static ConstructorHelpers::FObjectFinder<UDataTable> NPCDialogueTableAsset(TEXT("/Game/Arpiel/DataTable/Dialogue/DT_NPCDialogue.DT_NPCDialogue"));
	if (NPCDialogueTableAsset.Succeeded()) NPCDialogueTable = NPCDialogueTableAsset.Object;
	static ConstructorHelpers::FObjectFinder<UDataTable> NPCCharacterTableAsset(TEXT("/Game/Arpiel/DataTable/Dialogue/DT_StoryCharacter.DT_StoryCharacter"));
	if (NPCCharacterTableAsset.Succeeded()) NPCDialogueCharacterTable = NPCCharacterTableAsset.Object;
	static ConstructorHelpers::FClassFinder<UAPQuestDialogueWidget> NPCDialogueWidgetAsset(TEXT("/Game/Arpiel/UI/GameScreen/Dialogue/WBP_QuestDialogueWidget"));
	if (NPCDialogueWidgetAsset.Succeeded()) NPCDialogueWidgetClass = NPCDialogueWidgetAsset.Class;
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
	ChatFocusAction = Source.ChatFocusAction;
	PartyWindowAction = Source.PartyWindowAction;
	GuildWindowAction = Source.GuildWindowAction;
	FriendsWindowAction = Source.FriendsWindowAction;
	QuestLogAction = Source.QuestLogAction;
	SettingsAction = Source.SettingsAction;
	ChatWidgetClass = Source.ChatWidgetClass;
	ChatZOrder = Source.ChatZOrder;
	PartyWidgetClass = Source.PartyWidgetClass;
	GuildWidgetClass = Source.GuildWidgetClass;
	FriendsWidgetClass = Source.FriendsWidgetClass;
	PhoneWidgetClass = Source.PhoneWidgetClass;
	SettingsWidgetClass = Source.SettingsWidgetClass;
	SettingsSoundMix = Source.SettingsSoundMix;
	MasterSoundClass = Source.MasterSoundClass;
	MusicSoundClass = Source.MusicSoundClass;
	EffectsSoundClass = Source.EffectsSoundClass;
	VoiceSoundClass = Source.VoiceSoundClass;
	QuestLogWidgetClass = Source.QuestLogWidgetClass;
	MMOWindowZOrder = Source.MMOWindowZOrder;
	RespawnWidgetClass = Source.RespawnWidgetClass;
	TradeWidgetClass = Source.TradeWidgetClass;
	DefaultShopWidgetClass = Source.DefaultShopWidgetClass;
	InvitePopupWidgetClass = Source.InvitePopupWidgetClass;
	PopupZOrder = Source.PopupZOrder;
	DungeonEntryWidgetClass = Source.DungeonEntryWidgetClass;
	DungeonReadyCheckWidgetClass = Source.DungeonReadyCheckWidgetClass;
	PartyFinderWidgetClass = Source.PartyFinderWidgetClass;
	NPCDialogueTable = Source.NPCDialogueTable;
	NPCDialogueCharacterTable = Source.NPCDialogueCharacterTable;
	NPCDialogueWidgetClass = Source.NPCDialogueWidgetClass;
	NPCDialogueZOrder = Source.NPCDialogueZOrder;
	PartyFinderAction = Source.PartyFinderAction;
	PlayerContextMenuWidgetClass = Source.PlayerContextMenuWidgetClass;
	ProfileViewWidgetClass = Source.ProfileViewWidgetClass;
	FriendRequestSendPopupClass = Source.FriendRequestSendPopupClass;
	FriendRequestReceivePopupClass = Source.FriendRequestReceivePopupClass;
	WhisperWindowWidgetClass = Source.WhisperWindowWidgetClass;
	NotificationPopupWidgetClass = Source.NotificationPopupWidgetClass;
	TownMapWidgetClass = Source.TownMapWidgetClass;
}

void AAPPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController()) ApplySoundSettings();

	if (IsLocalController())
	{
		if (SocialComponent)
		{
			SocialComponent->OnInviteReceived.AddUniqueDynamic(this, &ThisClass::HandleInviteReceived);
			SocialComponent->OnGuildApplicationReceived.AddUniqueDynamic(this, &ThisClass::HandleGuildApplicationReceived);
			SocialComponent->OnFriendRequestReceived.AddUniqueDynamic(this, &ThisClass::HandleFriendRequestReceived);
		}
		if (TradeComponent) TradeComponent->OnTradeUpdated.AddUniqueDynamic(this, &ThisClass::HandleTradeUpdated);
		if (PartyFinderComponent) PartyFinderComponent->OnApplicantsUpdated.AddUniqueDynamic(this, &ThisClass::HandlePartyApplicantsUpdated);
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (PlayerMappingContext)
		{
			if (UAPClientSettingsSubsystem* Preferences = GetGameInstance()->GetSubsystem<UAPClientSettingsSubsystem>())
			{
				Preferences->ApplyKeyOverrides(PlayerMappingContext);
			}
			InputSubsystem->AddMappingContext(PlayerMappingContext, 0);
		}
	}
}

void AAPPlayerController::BeginPlayingState()
{
	Super::BeginPlayingState();

	BindPlayerStateEvents();
	RefreshGameScreen();
}

void AAPPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	BindPlayerStateEvents();
}

void AAPPlayerController::BindPlayerStateEvents()
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	if (!IsLocalController() || !APState || BoundPlayerState.Get() == APState) return;
	if (AAPPlayerState* Previous = BoundPlayerState.Get()) Previous->OnInstanceChanged.Remove(InstanceChangedHandle);
	BoundPlayerState = APState;
	InstanceChangedHandle = APState->OnInstanceChanged.AddUObject(this, &ThisClass::HandleInstanceChanged);
	HandleInstanceChanged();
}

void AAPPlayerController::HandleInstanceChanged()
{
	if (!IsLocalController()) return;
	// Town <-> dungeon: show only the level we are in, and swap the town / dungeon game screen.
	if (UAPInstanceSubsystem* Instances = UAPInstanceSubsystem::Get(this)) Instances->RefreshLocalIsolation();
	RefreshGameScreen();
	const AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	if (APState && !APState->IsInDungeonInstance() && IsValid(DungeonResultWidget)) DungeonResultWidget->CloseWindow();
}

void AAPPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearNPCDialogue(true);
	if (IsValid(QuestStoryController))
	{
		QuestStoryController->Destroy();
		QuestStoryController = nullptr;
	}
	const TArray<UUserWidget*> OwnedWidgets = { ChatWidget.Get(), RespawnWidget.Get(), TradeWidget.Get(), ShopWidget.Get(), InvitePopupWidget.Get(), ActivePortalPopup.Get(), DungeonEntryWidget.Get(), DungeonReadyCheckWidget.Get(),
		PlayerContextMenu.Get(), ProfileViewWidget.Get(), FriendRequestPopup.Get(), WhisperWindow.Get(), NotificationPopupWidget.Get(), TownMapWidget.Get() };
	NotificationQueue.Reset();
	if (AAPPlayerState* Previous = BoundPlayerState.Get()) Previous->OnInstanceChanged.Remove(InstanceChangedHandle);
	for (UUserWidget* Widget : OwnedWidgets)
	{
		if (UAPUserWidget* APWidget = Cast<UAPUserWidget>(Widget); IsValid(APWidget)) APWidget->CloseWindow();
	}
	Super::EndPlay(EndPlayReason);
}

void AAPPlayerController::RefreshGameScreen()
{
	if (!IsLocalController()) return;

	if (ChatWidgetClass && !IsValid(ChatWidget))
	{
		ChatWidget = CreateWidget<UAPChatWidget>(this, ChatWidgetClass);
		if (IsValid(ChatWidget)) ChatWidget->AddToViewport(ChatZOrder);
	}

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
		GameScreenWidget->CloseWindow();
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
		if (UAPUserWidget* APWidget = Cast<UAPUserWidget>(CharacterWidget)) APWidget->CloseWindow();
		else CharacterWidget->RemoveFromParent();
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
	if (!IsLocalController()) return;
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
	InputComponent->BindKey(EKeys::Z, IE_Pressed, this, &ThisClass::InteractNearest).bConsumeInput = false;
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
	if (ChatFocusAction) EnhancedInputComponent->BindAction(ChatFocusAction, ETriggerEvent::Started, this, &ThisClass::FocusChatInput);
	if (PartyWindowAction) EnhancedInputComponent->BindAction(PartyWindowAction, ETriggerEvent::Started, this, &ThisClass::TogglePartyWindowInput);
	if (GuildWindowAction) EnhancedInputComponent->BindAction(GuildWindowAction, ETriggerEvent::Started, this, &ThisClass::ToggleGuildWindowInput);
	if (FriendsWindowAction) EnhancedInputComponent->BindAction(FriendsWindowAction, ETriggerEvent::Started, this, &ThisClass::ToggleFriendsWindowInput);
	if (QuestLogAction) EnhancedInputComponent->BindAction(QuestLogAction, ETriggerEvent::Started, this, &ThisClass::ToggleQuestLogInput);
	if (SettingsAction) EnhancedInputComponent->BindAction(SettingsAction, ETriggerEvent::Started, this, &ThisClass::OpenPhoneSettingsInput);
	if (PartyFinderAction) EnhancedInputComponent->BindAction(PartyFinderAction, ETriggerEvent::Started, this, &ThisClass::TogglePartyFinderInput);
}

void AAPPlayerController::HandleCameraZoom(const FInputActionValue& Value)
{
	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn()))
	{
		float ZoomInput = Value.Get<float>();
		if (const UAPClientSettingsSubsystem* Preferences = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPClientSettingsSubsystem>() : nullptr)
		{
			ZoomInput *= Preferences->GetCameraZoomSensitivity() * (Preferences->IsCameraZoomInverted() ? -1.0f : 1.0f);
		}
		PlayerCharacter->ZoomCamera(ZoomInput);
	}
}

void AAPPlayerController::MoveToCursor(const FInputActionValue& Value)
{
	if (IsValid(ActivePortalPopup) && ActivePortalPopup->IsInViewport()) return;
	FHitResult PortalHit;
	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, PortalHit))
	{
		if (const AAPZonePortal* Portal = Cast<AAPZonePortal>(PortalHit.GetActor()); Portal && Portal->PopupWidgetClass && Portal->CanInteract(GetPawn())) return;
	}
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

	// Right click on another player: player menu (profile / friend / whisper / trade / block).
	if (TryOpenPlayerMenuUnderCursor())
	{
		return;
	}

	if (const APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn()); PlayerCharacter && !PlayerCharacter->CanMove())
	{
		return;
	}

	FHitResult InteractionHit;
	if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, InteractionHit))
	{
		Interact(InteractionHit.GetActor());
	}
}

void AAPPlayerController::Interact(AActor* Target)
{
	APawn* PlayerPawn = GetPawn();
	if (!IsLocalController() || !IsValid(Target) || !PlayerPawn || Target == PlayerPawn || IsAimingSkill()) return;
	if (const APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(PlayerPawn); PlayerCharacter && !PlayerCharacter->CanMove()) return;

	if (const APlayerCharacter* OtherPlayer = Cast<APlayerCharacter>(Target))
	{
		if (const AAPPlayerState* OtherState = OtherPlayer->GetPlayerState<AAPPlayerState>()) OpenPlayerContextMenu(OtherState->GetCharacterName(), EAPPlayerMenuContext::World);
		return;
	}
	if (APNPCBase* NPC = Cast<APNPCBase>(Target))
	{
		if (!NPC->Interact(PlayerPawn)) return;
		if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
		{
			if (UAPQuestComponent* Quests = APState->GetQuests()) Quests->NotifyTalkedTo(NPC);
		}
		StartNPCDialogue(NPC);
		return;
	}
	if (AAPTownBus* Bus = Cast<AAPTownBus>(Target))
	{
		// Reaching the stop unlocks it; the map then warps to any unlocked stop.
		if (!Bus->CanInteract(PlayerPawn)) return;
		ServerUseTownBus(Bus);
		OpenTownMap(Bus);
		return;
	}
	if (AAPZonePortal* Portal = Cast<AAPZonePortal>(Target))
	{
		if (!Portal->CanInteract(PlayerPawn)) return;
		if (!Portal->DungeonId.IsNone()) OpenDungeonEntry(Portal->DungeonId, Portal, Portal->DungeonEntryWidgetClass);
		else if (Portal->PopupWidgetClass) OpenPortalPopup(Portal);
		else ServerInteractWorldObject(Portal);
		return;
	}
	if (const AAPTreasureChest* Chest = Cast<AAPTreasureChest>(Target))
	{
		if (Chest->CanInteract(PlayerPawn)) ServerInteractWorldObject(Target);
		return;
	}
	if (Cast<AAPLootDrop>(Target)) ServerInteractWorldObject(Target);
}

void AAPPlayerController::StartNPCDialogue(APNPCBase* NPC)
{
	if (!IsLocalController() || !IsValid(NPC))
	{
		return;
	}
	if (!NPCDialogueWidgetClass || !IsValid(NPCDialogueCharacterTable))
	{
		UE_LOG(LogTemp, Warning, TEXT("NPC dialogue needs WBP_QuestDialogueWidget and DT_StoryCharacter assigned."));
		NPC->EndInteraction(GetPawn());
		return;
	}
	if (IsValid(ActiveNPCDialogueWidget)) ClearNPCDialogue(true);

	UGameInstance* GameInstance = GetGameInstance();
	UAPUIManagerSubsystem* UIManager = IsValid(GameInstance) ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (!IsValid(UIManager))
	{
		NPC->EndInteraction(GetPawn());
		return;
	}

	ActiveDialogueNPC = NPC;
	ActiveNPCDialogueWidget = Cast<UAPQuestDialogueWidget>(UIManager->PushWidget(NPCDialogueWidgetClass, NPCDialogueZOrder));
	if (!IsValid(ActiveNPCDialogueWidget))
	{
		ActiveDialogueNPC = nullptr;
		NPC->EndInteraction(GetPawn());
		return;
	}

	ActiveNPCDialogueWidget->OnDialogueOptionSelected.AddUniqueDynamic(this, &ThisClass::HandleNPCDialogueChoice);
	ActiveNPCDialogueWidget->OnAdvanceRequested.AddUniqueDynamic(this, &ThisClass::HandleNPCDialogueAdvance);
	ActiveNPCDialogueWidget->OnCloseRequested.AddUniqueDynamic(this, &ThisClass::HandleNPCDialogueClosed);
	ActiveNPCDialogueWidget->OnQuestAccepted.AddUniqueDynamic(this, &ThisClass::HandleNPCQuestAccepted);
	ActiveNPCDialogueWidget->OnQuestDeclined.AddUniqueDynamic(this, &ThisClass::HandleNPCQuestDeclined);
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
	{
		if (UAPQuestComponent* Quests = APState->GetQuests())
		{
			Quests->OnQuestLogChanged.AddUniqueDynamic(this, &ThisClass::HandleNPCQuestLogChanged);
		}
	}

	NPCDialogueRuntimeState = FAPQuestDialogueRuntimeState();
	StartNPCDialogueGroup(NPC->GetInitialDialogueId(), true);
}

void AAPPlayerController::ResetNPCQuestFlow()
{
	ActiveNPCDialogueRows.Reset();
	ActiveNPCDialogueRowIndex = 0;
	ActiveQuestDialogueRows.Reset();
	ActiveQuestDialogueRowIndex = 0;
	ActiveNPCQuestId = NAME_None;
	bActiveQuestIsMain = false;
	bChainedMainOffer = false;
	ActiveNPCDialogueMode = APNPCDialogueMode::Menu;
	bNPCDialogueIsInitialGroup = false;
}

void AAPPlayerController::ShowNPCInteractionMenu()
{
	if (!IsValid(ActiveDialogueNPC) || !IsValid(ActiveNPCDialogueWidget)) return;

	ResetNPCQuestFlow();
	TArray<FAPNPCDialogueChoice> TurnInChoices;
	TArray<FAPNPCDialogueChoice> AvailableQuestChoices;
	TArray<FAPNPCDialogueChoice> ExtraChoices;
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
	{
		if (UAPQuestComponent* Quests = APState->GetQuests())
		{
			// Main-story quests are listed before sub quests in each group.
			auto AddQuestChoices = [Quests](const TArray<FName>& QuestIds, const EAPNPCDialogueChoiceType ChoiceType, TArray<FAPNPCDialogueChoice>& OutChoices)
			{
				for (const EAPQuestType WantedType : { EAPQuestType::Main, EAPQuestType::Sub })
				{
					for (const FName QuestId : QuestIds)
					{
						FAPQuestRow Quest;
						if (!Quests->GetQuestData(QuestId, Quest) || Quest.QuestType != WantedType) continue;
						FAPNPCDialogueChoice& Choice = OutChoices.AddDefaulted_GetRef();
						Choice.ChoiceType = ChoiceType;
						Choice.TargetId = QuestId;
						if (ChoiceType == EAPNPCDialogueChoiceType::QuestReport)
						{
							Choice.ChoiceText = FText::Format(NSLOCTEXT("NPCDialogue", "ReportQuestChoice", "보고: {0}"), Quest.Title);
						}
						else if (Quest.QuestType == EAPQuestType::Main)
						{
							Choice.ChoiceText = FText::Format(NSLOCTEXT("NPCDialogue", "OfferMainQuestChoice", "중요 부탁: {0}"), Quest.Title);
						}
						else
						{
							Choice.ChoiceText = FText::Format(NSLOCTEXT("NPCDialogue", "OfferQuestChoice", "부탁: {0}"), Quest.Title);
						}
					}
				}
			};
			AddQuestChoices(Quests->GetTurnInQuestsForNpc(ActiveDialogueNPC->GetNpcId()), EAPNPCDialogueChoiceType::QuestReport, TurnInChoices);
			AddQuestChoices(Quests->GetAvailableQuestsFromNpc(ActiveDialogueNPC->GetNpcId()), EAPNPCDialogueChoiceType::QuestOffer, AvailableQuestChoices);
		}
	}
	if (Cast<AAPShopNPC>(ActiveDialogueNPC))
	{
		FAPNPCDialogueChoice& Choice = ExtraChoices.AddDefaulted_GetRef();
		Choice.ChoiceText = NSLOCTEXT("NPCDialogue", "OpenShopChoice", "상점 이용");
		Choice.ChoiceType = EAPNPCDialogueChoiceType::OpenShop;
	}
	if (Cast<AAPDungeonNPC>(ActiveDialogueNPC))
	{
		FAPNPCDialogueChoice& Choice = ExtraChoices.AddDefaulted_GetRef();
		Choice.ChoiceText = NSLOCTEXT("NPCDialogue", "OpenDungeonChoice", "던전 입장");
		Choice.ChoiceType = EAPNPCDialogueChoiceType::OpenDungeon;
	}

	ActiveNPCDialogueWidget->SetNPCInteractionChoices(ActiveDialogueNPC->ChooseRandomDialogueId(), TurnInChoices, AvailableQuestChoices, ExtraChoices);

}

// ---------------------------------------------------------------- "대화" (DT_NPCDialogue)

void AAPPlayerController::StartNPCDialogueGroup(const FName DialogueId, const bool bIsInitialDialogue)
{
	if (!IsValid(ActiveNPCDialogueWidget)) return;

	ActiveNPCDialogueRows.Reset();
	if (!DialogueId.IsNone() && IsValid(NPCDialogueTable) && NPCDialogueTable->GetRowStruct() == FAPNPCDialogueRow::StaticStruct())
	{
		TArray<FAPNPCDialogueRow*> Rows;
		NPCDialogueTable->GetAllRows(TEXT("Start NPC dialogue group"), Rows);
		for (const FAPNPCDialogueRow* Row : Rows)
		{
			if (Row && Row->DialogueId == DialogueId) ActiveNPCDialogueRows.Add(Row);
		}
		ActiveNPCDialogueRows.Sort([](const FAPNPCDialogueRow& A, const FAPNPCDialogueRow& B) { return A.Order < B.Order; });
	}
	if (ActiveNPCDialogueRows.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("NPC dialogue group '%s' has no rows in DT_NPCDialogue."), *DialogueId.ToString());
		ShowNPCInteractionMenu();
		return;
	}

	ActiveNPCDialogueMode = APNPCDialogueMode::GeneralScript;
	ActiveNPCDialogueWidget->ClearDialogueChoices();
	ActiveNPCDialogueRowIndex = 0;
	NPCDialogueRuntimeState = FAPQuestDialogueRuntimeState();
	bNPCDialogueIsInitialGroup = bIsInitialDialogue;
	AdvanceNPCDialogue();
}

void AAPPlayerController::AdvanceNPCDialogue()
{
	if (!IsValid(ActiveNPCDialogueWidget)) return;
	if (ActiveNPCDialogueRows.IsValidIndex(ActiveNPCDialogueRowIndex))
	{
		const FAPNPCDialogueRow* Row = ActiveNPCDialogueRows[ActiveNPCDialogueRowIndex++];
		if (Row) PresentNPCDialogueRow(*Row);
		return;
	}
	ShowNPCInteractionMenu();
}

void AAPPlayerController::PresentNPCDialogueRow(const FAPNPCDialogueRow& Row)
{
	if (!IsValid(ActiveNPCDialogueWidget)) return;
	FAPQuestDialogueViewData ViewData;
	if (!UAPQuestDialogueDataLibrary::ResolveNPCDialogueRow(this, Row, NPCDialogueCharacterTable, NPCDialogueRuntimeState, ViewData))
	{
		UE_LOG(LogTemp, Warning, TEXT("NPC dialogue row for group '%s' has no valid NPC character ID."), *Row.DialogueId.ToString());
		ShowNPCInteractionMenu();
		return;
	}
	ActiveNPCDialogueWidget->PresentDialogue(ViewData);
	if (bNPCDialogueIsInitialGroup && ActiveNPCDialogueRowIndex >= ActiveNPCDialogueRows.Num())
	{
		// Keep the TownDay line visible and put the interaction choices beside it.
		ShowNPCInteractionMenu();
	}
}

// ---------------------------------------------------------------- "부탁" / "중요 부탁"

void AAPPlayerController::StartQuestOffer(const FName QuestId, const bool bChainedFromReport)
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	UAPQuestComponent* Quests = APState ? APState->GetQuests() : nullptr;
	FAPQuestRow Quest;
	if (!IsValid(ActiveNPCDialogueWidget) || !Quests || !Quests->GetQuestData(QuestId, Quest))
	{
		ShowNPCInteractionMenu();
		return;
	}

	ActiveNPCQuestId = QuestId;
	bActiveQuestIsMain = Quest.QuestType == EAPQuestType::Main;
	bChainedMainOffer = bChainedFromReport;
	ActiveNPCDialogueWidget->ClearDialogueChoices();

	// Main: story script in WBP_StoryDialogue first, then the final lines below.
	if (bActiveQuestIsMain)
	{
		if (Quest.OfferStorySceneId.IsNone())
		{
			UE_LOG(LogTemp, Warning, TEXT("Main quest '%s' has no OfferStorySceneId. Showing only its final dialogue."), *QuestId.ToString());
		}
		else if (PlayQuestStory(Quest.OfferStorySceneId, APQuestStoryFollowUp::OfferLines))
		{
			return;
		}
	}
	StartQuestDialogueLines(EAPQuestDialoguePhase::Offer);
}

void AAPPlayerController::PresentQuestOffer()
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	UAPQuestComponent* Quests = APState ? APState->GetQuests() : nullptr;
	FAPQuestRow Quest;
	if (!Quests || !Quests->GetQuestData(ActiveNPCQuestId, Quest))
	{
		ShowNPCInteractionMenu();
		return;
	}

	FAPNPCDialogueRow PromptRow;
	PromptRow.NpcCharacterId = NPCDialogueRuntimeState.CurrentNpcCharacterId;
	PromptRow.DialogueText = FText::Format(NSLOCTEXT("NPCDialogue", "QuestOfferPrompt", "{0}\n\n{1}"), Quest.Title, Quest.Description);
	FAPQuestDialogueViewData ViewData;
	if (!UAPQuestDialogueDataLibrary::ResolveNPCDialogueRow(this, PromptRow, NPCDialogueCharacterTable, NPCDialogueRuntimeState, ViewData))
	{
		ViewData = MakeNPCFallbackView(PromptRow.DialogueText);
	}
	PresentQuestOfferChoices(ViewData);
}

void AAPPlayerController::PresentQuestOfferChoices(FAPQuestDialogueViewData ViewData)
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	UAPQuestComponent* Quests = APState ? APState->GetQuests() : nullptr;
	// A chained main offer is shown right after the previous quest's turn-in request, so its
	// prerequisite may not have replicated yet; HandleNPCQuestAccepted checks again on click.
	if (!IsValid(ActiveNPCDialogueWidget) || !Quests || (!bChainedMainOffer && !Quests->CanAcceptQuest(ActiveNPCQuestId)))
	{
		ShowNPCInteractionMenu();
		return;
	}
	if (ViewData.DialogueText.IsEmptyOrWhitespace())
	{
		PresentQuestOffer();
		return;
	}

	ViewData.bShowQuestChoices = true;
	ViewData.bAllowDecline = !bActiveQuestIsMain;
	ActiveNPCDialogueMode = APNPCDialogueMode::QuestOfferPrompt;
	ActiveNPCDialogueWidget->ClearDialogueChoices();
	ActiveNPCDialogueWidget->PresentDialogue(ViewData);
}

// ---------------------------------------------------------------- "보고"

void AAPPlayerController::StartQuestReport(const FName QuestId)
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	UAPQuestComponent* Quests = APState ? APState->GetQuests() : nullptr;
	FAPQuestRow Quest;
	if (!IsValid(ActiveNPCDialogueWidget) || !IsValid(ActiveDialogueNPC) || !Quests || !Quests->GetQuestData(QuestId, Quest))
	{
		ShowNPCInteractionMenu();
		return;
	}

	ActiveNPCQuestId = QuestId;
	bActiveQuestIsMain = Quest.QuestType == EAPQuestType::Main;
	ActiveNPCDialogueWidget->ClearDialogueChoices();

	// Sub: DT_QuestDialogue Report rows, then turn in and end the conversation.
	if (!bActiveQuestIsMain)
	{
		StartQuestDialogueLines(EAPQuestDialoguePhase::Report);
		return;
	}

	// Main, next main quest from the same NPC: "보고" = next "중요 부탁" (no separate report script).
	const FName NextQuestId = Quests->FindNextMainQuestFromNpc(QuestId, ActiveDialogueNPC->GetNpcId());
	if (!NextQuestId.IsNone())
	{
		Quests->TurnInQuest(QuestId, ActiveDialogueNPC);
		StartQuestOffer(NextQuestId, true);
		return;
	}

	// Main, next quest elsewhere (or last one): optional report script, then turn in and end.
	if (!Quest.ReportStorySceneId.IsNone() && PlayQuestStory(Quest.ReportStorySceneId, APQuestStoryFollowUp::FinishReport))
	{
		return;
	}
	FinishQuestReport();
}

void AAPPlayerController::FinishQuestReport()
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	UAPQuestComponent* Quests = APState ? APState->GetQuests() : nullptr;
	if (Quests && IsValid(ActiveDialogueNPC) && !ActiveNPCQuestId.IsNone())
	{
		Quests->TurnInQuest(ActiveNPCQuestId, ActiveDialogueNPC);
	}
	ClearNPCDialogue(true);
}

// ---------------------------------------------------------------- DT_QuestDialogue lines

void AAPPlayerController::StartQuestDialogueLines(const EAPQuestDialoguePhase Phase)
{
	if (!IsValid(ActiveNPCDialogueWidget)) return;

	ActiveQuestDialogueRows.Reset();
	ActiveQuestDialogueRowIndex = 0;
	if (IsValid(QuestDialogueTable) && QuestDialogueTable->GetRowStruct() == FAPQuestDialogueRow::StaticStruct())
	{
		TArray<FAPQuestDialogueRow*> Rows;
		QuestDialogueTable->GetAllRows(TEXT("Start quest dialogue lines"), Rows);
		for (const FAPQuestDialogueRow* Row : Rows)
		{
			if (Row && Row->QuestId == ActiveNPCQuestId && Row->Phase == Phase) ActiveQuestDialogueRows.Add(Row);
		}
		ActiveQuestDialogueRows.Sort([](const FAPQuestDialogueRow& A, const FAPQuestDialogueRow& B) { return A.Order < B.Order; });
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Quest dialogue: assign DT_QuestDialogue (FAPQuestDialogueRow) to Quest Dialogue Table on the player controller."));
	}

	ActiveNPCDialogueMode = Phase == EAPQuestDialoguePhase::Offer ? APNPCDialogueMode::QuestOfferLines : APNPCDialogueMode::QuestReportLines;
	ActiveNPCDialogueWidget->ClearDialogueChoices();
	AdvanceQuestDialogueLines();
}

void AAPPlayerController::AdvanceQuestDialogueLines()
{
	if (!IsValid(ActiveNPCDialogueWidget)) return;
	const bool bOffer = ActiveNPCDialogueMode == APNPCDialogueMode::QuestOfferLines;

	while (ActiveQuestDialogueRows.IsValidIndex(ActiveQuestDialogueRowIndex))
	{
		const FAPQuestDialogueRow* Row = ActiveQuestDialogueRows[ActiveQuestDialogueRowIndex++];
		if (!Row) continue;

		FAPQuestDialogueViewData ViewData;
		if (!UAPQuestDialogueDataLibrary::ResolveQuestDialogueRow(this, *Row, NPCDialogueCharacterTable, NPCDialogueRuntimeState, ViewData))
		{
			ViewData = MakeNPCFallbackView(UAPGameInstance::FormatPlayerNameTokens(this, Row->DialogueText));
		}

		if (bOffer && Row->bShowQuestChoices)
		{
			// The choice row is the last offer line.
			PresentQuestOfferChoices(ViewData);
			return;
		}
		if (ViewData.DialogueText.IsEmptyOrWhitespace()) continue; // An empty text would close the widget.

		ViewData.bShowQuestChoices = false;
		ActiveNPCDialogueWidget->PresentDialogue(ViewData);
		return;
	}

	ActiveQuestDialogueRows.Reset();
	ActiveQuestDialogueRowIndex = 0;
	if (bOffer) PresentQuestOffer(); // No choice row: Title + Description prompt.
	else FinishQuestReport();
}

FAPQuestDialogueViewData AAPPlayerController::MakeNPCFallbackView(const FText& Text) const
{
	FAPQuestDialogueViewData ViewData;
	ViewData.SpeakerName = IsValid(ActiveDialogueNPC) ? ActiveDialogueNPC->GetDisplayName() : FText::GetEmpty();
	ViewData.DialogueText = Text;
	return ViewData;
}

// ---------------------------------------------------------------- Main-quest story scripts (WBP_StoryDialogue)

bool AAPPlayerController::PlayQuestStory(const FName SceneId, const uint8 FollowUp)
{
	if (SceneId.IsNone() || !IsValid(ActiveNPCDialogueWidget) || !GetWorld()) return false;
	if (!IsValid(QuestStoryController))
	{
		if (!QuestStoryControllerClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("Quest story: assign Quest Story Controller Class (a BP of AAPStoryDialogueController with WBP_StoryDialogue) on the player controller."));
			return false;
		}
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		QuestStoryController = GetWorld()->SpawnActor<AAPStoryDialogueController>(QuestStoryControllerClass, FTransform::Identity, SpawnParams);
		if (!IsValid(QuestStoryController)) return false;
	}

	QuestStoryController->OnStoryFinished.AddUniqueDynamic(this, &ThisClass::HandleQuestStoryFinished);
	QuestStoryController->OnStoryCancelled.AddUniqueDynamic(this, &ThisClass::HandleQuestStoryCancelled);
	ActiveNPCDialogueMode = APNPCDialogueMode::QuestStory;
	PendingStoryFollowUp = FollowUp;
	bQuestStoryActive = true;
	ActiveNPCDialogueWidget->ClearDialogueChoices();
	SetNPCDialogueWidgetHidden(true);

	QuestStoryController->StartStoryForPlayer(SceneId, this);

	// The handlers clear bQuestStoryActive when the scene already finished (e.g. it only had an end row).
	if (bQuestStoryActive && !QuestStoryController->IsStoryPlaying())
	{
		UE_LOG(LogTemp, Warning, TEXT("Quest story: scene '%s' could not start. Check the player's story table and the controller's widget/character table."), *SceneId.ToString());
		bQuestStoryActive = false;
		PendingStoryFollowUp = APQuestStoryFollowUp::None;
		UnbindQuestStory();
		SetNPCDialogueWidgetHidden(false);
		return false;
	}
	return true;
}

void AAPPlayerController::UnbindQuestStory()
{
	if (IsValid(QuestStoryController))
	{
		QuestStoryController->OnStoryFinished.RemoveDynamic(this, &ThisClass::HandleQuestStoryFinished);
		QuestStoryController->OnStoryCancelled.RemoveDynamic(this, &ThisClass::HandleQuestStoryCancelled);
	}
}

void AAPPlayerController::SetNPCDialogueWidgetHidden(const bool bShouldHide)
{
	if (!IsValid(ActiveNPCDialogueWidget))
	{
		bNPCDialogueWidgetHidden = false;
		return;
	}
	if (bShouldHide && !bNPCDialogueWidgetHidden)
	{
		SavedNPCDialogueVisibility = ActiveNPCDialogueWidget->GetVisibility();
		ActiveNPCDialogueWidget->SetVisibility(ESlateVisibility::Collapsed);
		bNPCDialogueWidgetHidden = true;
	}
	else if (!bShouldHide && bNPCDialogueWidgetHidden)
	{
		ActiveNPCDialogueWidget->SetVisibility(SavedNPCDialogueVisibility);
		bNPCDialogueWidgetHidden = false;
	}
}

void AAPPlayerController::HandleQuestStoryFinished(FName SceneId)
{
	if (!bQuestStoryActive) return;
	bQuestStoryActive = false;
	UnbindQuestStory();
	const uint8 FollowUp = PendingStoryFollowUp;
	PendingStoryFollowUp = APQuestStoryFollowUp::None;
	if (!IsValid(ActiveNPCDialogueWidget) || !IsValid(ActiveDialogueNPC))
	{
		ClearNPCDialogue(true);
		return;
	}

	SetNPCDialogueWidgetHidden(false);
	if (FollowUp == APQuestStoryFollowUp::OfferLines) StartQuestDialogueLines(EAPQuestDialoguePhase::Offer);
	else if (FollowUp == APQuestStoryFollowUp::FinishReport) FinishQuestReport();
	else ShowNPCInteractionMenu();
}

void AAPPlayerController::HandleQuestStoryCancelled(FName SceneId)
{
	if (!bQuestStoryActive) return;
	bQuestStoryActive = false;
	UnbindQuestStory();
	PendingStoryFollowUp = APQuestStoryFollowUp::None;
	if (!IsValid(ActiveNPCDialogueWidget) || !IsValid(ActiveDialogueNPC))
	{
		ClearNPCDialogue(true);
		return;
	}

	// Closed mid-script: back to the NPC menu (nothing accepted; a chained turn-in already happened,
	// so the next main quest is listed as "중요 부탁").
	SetNPCDialogueWidgetHidden(false);
	ShowNPCInteractionMenu();
}

// ---------------------------------------------------------------- Shared

void AAPPlayerController::RefreshNPCInteractionMenu()
{
	if (IsValid(ActiveDialogueNPC) && IsValid(ActiveNPCDialogueWidget)) ShowNPCInteractionMenu();
}

void AAPPlayerController::ClearNPCDialogue(const bool bCloseWidget)
{
	if (bQuestStoryActive)
	{
		bQuestStoryActive = false;
		UnbindQuestStory();
		if (IsValid(QuestStoryController)) QuestStoryController->CancelStory();
	}
	PendingStoryFollowUp = APQuestStoryFollowUp::None;

	UAPQuestDialogueWidget* Widget = ActiveNPCDialogueWidget;
	APNPCBase* NPC = ActiveDialogueNPC;
	if (IsValid(Widget))
	{
		if (bNPCDialogueWidgetHidden) Widget->SetVisibility(SavedNPCDialogueVisibility);
		Widget->OnDialogueOptionSelected.RemoveDynamic(this, &ThisClass::HandleNPCDialogueChoice);
		Widget->OnAdvanceRequested.RemoveDynamic(this, &ThisClass::HandleNPCDialogueAdvance);
		Widget->OnCloseRequested.RemoveDynamic(this, &ThisClass::HandleNPCDialogueClosed);
		Widget->OnQuestAccepted.RemoveDynamic(this, &ThisClass::HandleNPCQuestAccepted);
		Widget->OnQuestDeclined.RemoveDynamic(this, &ThisClass::HandleNPCQuestDeclined);
	}
	bNPCDialogueWidgetHidden = false;
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>())
	{
		if (UAPQuestComponent* Quests = APState->GetQuests())
		{
			Quests->OnQuestLogChanged.RemoveDynamic(this, &ThisClass::HandleNPCQuestLogChanged);
		}
	}

	ActiveNPCDialogueWidget = nullptr;
	ActiveDialogueNPC = nullptr;
	ResetNPCQuestFlow();
	NPCDialogueRuntimeState = FAPQuestDialogueRuntimeState();
	bWaitingForNPCQuestUpdate = false;

	if (IsValid(NPC)) NPC->EndInteraction(GetPawn());
	if (bCloseWidget && IsValid(Widget))
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UAPUIManagerSubsystem* UIManager = GameInstance->GetSubsystem<UAPUIManagerSubsystem>()) UIManager->CloseWidget(Widget);
		}
	}
}

void AAPPlayerController::HandleNPCDialogueChoice(FAPNPCDialogueChoice Choice)
{
	if (!IsValid(ActiveDialogueNPC) || !IsValid(ActiveNPCDialogueWidget)) return;
	UE_LOG(LogTemp, Log, TEXT("NPC interaction choice received: '%s' (type %d, target '%s')."), *Choice.ChoiceText.ToString(), static_cast<int32>(Choice.ChoiceType), *Choice.TargetId.ToString());
	if (Choice.ChoiceType == EAPNPCDialogueChoiceType::EndConversation) return; // The widget closes itself and calls HandleNPCDialogueClosed.

	if (Choice.ChoiceType == EAPNPCDialogueChoiceType::GeneralDialogue)
	{
		StartNPCDialogueGroup(Choice.TargetId);
		return;
	}
	if (Choice.ChoiceType == EAPNPCDialogueChoiceType::OpenShop)
	{
		AAPShopNPC* Shop = Cast<AAPShopNPC>(ActiveDialogueNPC);
		if (!IsValid(Shop)) return;
		ClearNPCDialogue(true);
		OpenShop(Shop);
		return;
	}
	if (Choice.ChoiceType == EAPNPCDialogueChoiceType::OpenDungeon)
	{
		AAPDungeonNPC* DungeonNpc = Cast<AAPDungeonNPC>(ActiveDialogueNPC);
		if (!IsValid(DungeonNpc)) return;
		ClearNPCDialogue(true);
		if (!DungeonNpc->RegionId.IsNone()) OpenDungeonRegion(DungeonNpc->RegionId, DungeonNpc->DungeonId, DungeonNpc, DungeonNpc->EntryWidgetClass);
		else OpenDungeonEntry(DungeonNpc->DungeonId, DungeonNpc, DungeonNpc->EntryWidgetClass);
		return;
	}

	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	UAPQuestComponent* Quests = APState ? APState->GetQuests() : nullptr;
	if (!Quests) return;
	if (Choice.ChoiceType == EAPNPCDialogueChoiceType::QuestOffer)
	{
		if (!Quests->GetAvailableQuestsFromNpc(ActiveDialogueNPC->GetNpcId()).Contains(Choice.TargetId)) return;
		StartQuestOffer(Choice.TargetId, false);
	}
	else if (Choice.ChoiceType == EAPNPCDialogueChoiceType::QuestReport)
	{
		if (!Quests->GetTurnInQuestsForNpc(ActiveDialogueNPC->GetNpcId()).Contains(Choice.TargetId)) return;
		StartQuestReport(Choice.TargetId);
	}
}

void AAPPlayerController::HandleNPCDialogueAdvance()
{
	if (ActiveNPCDialogueMode == APNPCDialogueMode::GeneralScript)
	{
		AdvanceNPCDialogue();
	}
	else if (ActiveNPCDialogueMode == APNPCDialogueMode::QuestOfferLines ||
		ActiveNPCDialogueMode == APNPCDialogueMode::QuestReportLines)
	{
		AdvanceQuestDialogueLines();
	}
}

void AAPPlayerController::HandleNPCDialogueClosed()
{
	ClearNPCDialogue(false);
}

void AAPPlayerController::HandleNPCQuestAccepted()
{
	if (ActiveNPCDialogueMode != APNPCDialogueMode::QuestOfferPrompt) return;
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	UAPQuestComponent* Quests = APState ? APState->GetQuests() : nullptr;
	if (!Quests || !IsValid(ActiveDialogueNPC) || (!bChainedMainOffer && !Quests->CanAcceptQuest(ActiveNPCQuestId)))
	{
		ShowNPCInteractionMenu();
		return;
	}
	bWaitingForNPCQuestUpdate = true;
	ActiveNPCDialogueMode = APNPCDialogueMode::WaitingForQuest;
	ActiveNPCDialogueWidget->ClearDialogueChoices();
	FAPQuestDialogueViewData ViewData = MakeNPCFallbackView(NSLOCTEXT("NPCDialogue", "QuestOfferProcessing", "퀘스트 수락을 처리하고 있습니다."));
	ActiveNPCDialogueWidget->PresentDialogue(ViewData);
	Quests->AcceptQuest(ActiveNPCQuestId, ActiveDialogueNPC);
}

void AAPPlayerController::HandleNPCQuestDeclined()
{
	if (ActiveNPCDialogueMode != APNPCDialogueMode::QuestOfferPrompt || bActiveQuestIsMain) return; // Main quests: Accept only.
	ShowNPCInteractionMenu();
}

void AAPPlayerController::HandleNPCQuestLogChanged()
{
	if (bWaitingForNPCQuestUpdate)
	{
		bWaitingForNPCQuestUpdate = false;
		AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
		UAPQuestComponent* Quests = APState ? APState->GetQuests() : nullptr;
		if (Quests && Quests->IsQuestActive(ActiveNPCQuestId))
		{
			// Accepting an offer ends the NPC conversation once the server has replicated
			// the newly active quest back to the owning client.
			ClearNPCDialogue(true);
		}
		else
		{
			// The server rejected the request (for example, because the quest became
			// unavailable while the offer was open). Return to the menu so the player
			// is not left on the processing prompt.
			ShowNPCInteractionMenu();
		}
	}
	else if (ActiveNPCDialogueMode == APNPCDialogueMode::Menu)
	{
		RefreshNPCInteractionMenu();
	}
}

void AAPPlayerController::InteractNearest()
{
	if (!IsLocalController() || !GetWorld() || !GetPawn()) return;
	AActor* Nearest = nullptr;
	float NearestDistanceSquared = TNumericLimits<float>::Max();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Candidate = *It;
		const APNPCBase* NPC = Cast<APNPCBase>(Candidate);
		const AAPZonePortal* Portal = Cast<AAPZonePortal>(Candidate);
		const AAPTreasureChest* Chest = Cast<AAPTreasureChest>(Candidate);
		const bool bAvailable = (NPC && NPC->CanInteract(GetPawn()))
			|| (Portal && Portal->CanInteract(GetPawn()))
			|| (Chest && Chest->CanInteract(GetPawn()));
		if (!bAvailable) continue;
		const float DistanceSquared = FVector::DistSquared2D(Candidate->GetActorLocation(), GetPawn()->GetActorLocation());
		if (DistanceSquared < NearestDistanceSquared)
		{
			Nearest = Candidate;
			NearestDistanceSquared = DistanceSquared;
		}
	}
	if (Nearest) Interact(Nearest);
}

void AAPPlayerController::OpenPortalPopup(AAPZonePortal* Portal)
{
	if (!IsLocalController() || !IsValid(Portal) || !Portal->PopupWidgetClass || !Portal->CanInteract(GetPawn())) return;
	if (ActivePortal == Portal && IsValid(ActivePortalPopup) && ActivePortalPopup->IsInViewport()) return;
	ClosePortalPopup();
	ActivePortalPopup = CreateWidget<UUserWidget>(this, Portal->PopupWidgetClass);
	if (!IsValid(ActivePortalPopup)) return;
	ActivePortal = Portal;
	ActivePortalPopup->AddToViewport(PopupZOrder);
}

void AAPPlayerController::ConfirmPortalTravel()
{
	if (!IsLocalController() || !IsValid(ActivePortal) || !IsValid(ActivePortalPopup) || !ActivePortalPopup->IsInViewport()) return;
	if (!ActivePortal->CanInteract(GetPawn())) return;
	ServerConfirmPortalTravel(ActivePortal);
}

void AAPPlayerController::ClosePortalPopup()
{
	if (IsValid(ActivePortalPopup))
	{
		if (UAPUserWidget* APWidget = Cast<UAPUserWidget>(ActivePortalPopup)) APWidget->CloseWindow();
		else ActivePortalPopup->RemoveFromParent();
	}
	ActivePortalPopup = nullptr;
	ActivePortal = nullptr;
}

void AAPPlayerController::ServerConfirmPortalTravel_Implementation(AAPZonePortal* Portal)
{
	if (!IsValid(Portal) || !Portal->CanInteract(GetPawn())) return;
	if (AAPPlayerState* APState = GetPlayerState<AAPPlayerState>()) Portal->UsePortal(APState);
}

void AAPPlayerController::ServerInteractWorldObject_Implementation(AActor* Target)
{
	InteractWorldObjectAuthoritative(Target);
}

void AAPPlayerController::InteractWorldObjectAuthoritative(AActor* Target)
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	if (!Target || !APState || !GetPawn()) return;
	if (AAPTreasureChest* Chest = Cast<AAPTreasureChest>(Target))
	{
		TArray<FDataTableRowHandle> Granted;
		bool bAlreadyOpened = false;
		if (Chest->InteractServer(APState, Granted, bAlreadyOpened) || bAlreadyOpened)
		{
			// The opener's client hides its local copy of the chest (and plays the BP event when items were granted).
			if (IsLocalController()) Chest->ApplyOpenedLocally(GetPawn(), Granted);
			else ClientChestOpened(Chest, Granted);
		}
		return;
	}
	if (AAPLootDrop* Loot = Cast<AAPLootDrop>(Target))
	{
		Loot->TryPickup(APState);
		return;
	}
	if (AAPZonePortal* Portal = Cast<AAPZonePortal>(Target))
	{
		if (!Portal->PopupWidgetClass && Portal->CanInteract(GetPawn())) Portal->UsePortal(APState);
	}
}

void AAPPlayerController::ClientChestOpened_Implementation(AAPTreasureChest* Chest, const TArray<FDataTableRowHandle>& GrantedItems)
{
	if (Chest) Chest->ApplyOpenedLocally(GetPawn(), GrantedItems);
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
	const AAPGameState* GameState = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	const AAPPlayerState* CurrentPlayerState = GetPlayerState<AAPPlayerState>();
	if ((!GameState || !GameState->IsInDungeon()) && (!CurrentPlayerState || !CurrentPlayerState->IsInDungeonInstance()))
	{
		CancelSkillAiming();
		return;
	}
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
		&& (Cast<AAPTreasureChest>(ChestHit.GetActor()) || Cast<AAPLootDrop>(ChestHit.GetActor()) || Cast<AAPZonePortal>(ChestHit.GetActor())))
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

	if (Cast<APNPCBase>(Target)) { Interact(Target); return; }

	const AAPGameState* GameState = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	const AAPPlayerState* CurrentPlayerState = GetPlayerState<AAPPlayerState>();
	if ((!GameState || !GameState->IsInDungeon()) && (!CurrentPlayerState || !CurrentPlayerState->IsInDungeonInstance()))
	{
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

	NextBasicAttackTime = GetWorld()->GetTimeSeconds() + BasicAttackCooldown;
	// Local swing right away; the server spawns the projectile and applies damage.
	PlayerCharacter->RequestBasicAttack(Target, AimLocation, !bAimAtTarget);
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
	const AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	const bool bInDungeon = (APGameState && APGameState->IsInDungeon()) || (APState && APState->IsInDungeonInstance());
	return bInDungeon ? DungeonHUDClass : TownHUDClass;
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

	// Enemy under the cursor (homing skills such as the paper crane lock onto it).
	AActor* CursorTarget = nullptr;
	{
		FHitResult EnemyHit;
		TArray<TEnumAsByte<EObjectTypeQuery>> EnemyTypes;
		EnemyTypes.Add(UEngineTypes::ConvertToObjectType(ECC_GameTraceChannel2));
		if (GetHitResultUnderCursorForObjects(EnemyTypes, false, EnemyHit)) CursorTarget = Cast<AEnemyBase>(EnemyHit.GetActor());
	}

	if (!HasAuthority())
	{
		if (!APPlayerState->CanUseSkill(SkillId))
		{
			if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 4.0f, FColor::Yellow, FString::Printf(TEXT("[Skill] %s not ready: cooldown %.1fs, mana %.0f/%.0f"),
				*SkillId.ToString(), APPlayerState->GetSkillCooldownRemaining(SkillId), APPlayerState->GetMana(), APPlayerState->GetSkillManaCost(SkillId)));
			return;
		}
		ServerCastSkill(SkillId, Center, CursorTarget);
		return;
	}
	CastSkillAuthoritative(SkillId, Center, CursorTarget);
}

void AAPPlayerController::ServerCastSkill_Implementation(FName SkillId, FVector_NetQuantize Center, AActor* TargetActor)
{
	AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	const AAPGameState* GameState = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	if ((!GameState || !GameState->IsInDungeon()) && (!APPlayerState || !APPlayerState->IsInDungeonInstance())) return;
	const APawn* PlayerPawn = GetPawn();
	FAPSkillDataRow Skill;
	if (!APPlayerState || !PlayerPawn || !APPlayerState->GetSkillData(SkillId, Skill)) return;
	// Never trust the client's distance: clamp to the skill's range (+ latency slack) around the server pawn.
	FVector SafeCenter = Center;
	const float MaxRange = Skill.Range > 0.0f ? Skill.Range + 150.0f : 0.0f;
	const FVector Origin = PlayerPawn->GetActorLocation();
	FVector2D Offset(SafeCenter.X - Origin.X, SafeCenter.Y - Origin.Y);
	if (MaxRange > 0.0f && Offset.SizeSquared() > FMath::Square(MaxRange))
	{
		Offset = Offset.GetSafeNormal() * Skill.Range;
		SafeCenter.X = Origin.X + Offset.X;
		SafeCenter.Y = Origin.Y + Offset.Y;
		SnapToGround(SafeCenter);
	}
	CastSkillAuthoritative(SkillId, SafeCenter, TargetActor);
}

void AAPPlayerController::CastSkillAuthoritative(FName SkillId, FVector Center, AActor* TargetActor)
{
	AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	const AAPGameState* GameState = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	if ((!GameState || !GameState->IsInDungeon()) && (!APPlayerState || !APPlayerState->IsInDungeonInstance())) return;
	APawn* PlayerPawn = GetPawn();
	UWorld* World = GetWorld();
	FAPSkillDataRow Skill;
	if (!HasAuthority() || !APPlayerState || !PlayerPawn || !World || !APPlayerState->GetSkillData(SkillId, Skill)) return;
	if (const APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(PlayerPawn); PlayerCharacter && (PlayerCharacter->IsDead() || !PlayerCharacter->CanAttack())) return;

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
			SkillActor->InitSkill(SkillId, APPlayerState, Center, TargetActor);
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
	ServerDebugRefillMana();
}

void AAPPlayerController::ServerDebugRefillMana_Implementation()
{
#if !UE_BUILD_SHIPPING
	if (AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		APPlayerState->RestoreMana(APPlayerState->GetMaxMana());
	}
#endif
}

// ------------------------------------------------------------------ MMO

void AAPPlayerController::Chat(const FString& Line)
{
	if (ChatComponent) ChatComponent->SubmitChatLine(Line, EAPChatChannel::Say);
}

void AAPPlayerController::ToggleMMOWindow(TSubclassOf<UAPUserWidget> WidgetClass)
{
	UAPUIManagerSubsystem* UIManager = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (UIManager && WidgetClass) UIManager->ToggleWidget(WidgetClass, MMOWindowZOrder);
}

void AAPPlayerController::TogglePhoneApp(const FName AppId, TSubclassOf<UAPUserWidget> ContentClass)
{
	if (!PhoneWidgetClass)
	{
		ToggleMMOWindow(ContentClass);
		return;
	}
	UAPUIManagerSubsystem* UIManager = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (!UIManager) return;
	const TSubclassOf<UAPUserWidget> PhoneClass(PhoneWidgetClass.Get());
	UAPPhoneWidget* Phone = Cast<UAPPhoneWidget>(UIManager->FindOpenWidget(PhoneClass));
	if (!Phone)
	{
		Phone = Cast<UAPPhoneWidget>(UIManager->OpenWidget(PhoneClass, MMOWindowZOrder));
	}
	if (!Phone) return;
	ConfigurePhoneApps(Phone);
	Phone->SetAppContentClass(AppId, ContentClass);
	Phone->ShowApp(AppId);
}

void AAPPlayerController::ConfigurePhoneApps(UAPPhoneWidget* Phone) const
{
	if (!Phone) return;
	Phone->SetAppContentClass(TEXT("Party"), PartyWidgetClass);
	Phone->SetAppContentClass(TEXT("Guild"), GuildWidgetClass);
	Phone->SetAppContentClass(TEXT("Friends"), FriendsWidgetClass);
	Phone->SetAppContentClass(TEXT("PartyFinder"), PartyFinderWidgetClass);
	Phone->SetAppContentClass(TEXT("QuestLog"), QuestLogWidgetClass);
	Phone->SetAppContentClass(TEXT("Settings"), SettingsWidgetClass);
}

void AAPPlayerController::OpenPhoneSettings()
{
	TogglePhoneApp(TEXT("Settings"), SettingsWidgetClass);
}

void AAPPlayerController::ApplySoundSettings()
{
	if (!IsLocalController() || !SettingsSoundMix || !GetWorld()) return;
	const UAPClientSettingsSubsystem* Preferences = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPClientSettingsSubsystem>() : nullptr;
	if (!Preferences) return;
	UGameplayStatics::PushSoundMixModifier(GetWorld(), SettingsSoundMix);
	if (MasterSoundClass) UGameplayStatics::SetSoundMixClassOverride(GetWorld(), SettingsSoundMix, MasterSoundClass, Preferences->GetMasterVolume(), 1.0f, 0.0f, true);
	if (MusicSoundClass) UGameplayStatics::SetSoundMixClassOverride(GetWorld(), SettingsSoundMix, MusicSoundClass, Preferences->GetMusicVolume(), 1.0f, 0.0f, true);
	if (EffectsSoundClass) UGameplayStatics::SetSoundMixClassOverride(GetWorld(), SettingsSoundMix, EffectsSoundClass, Preferences->GetEffectsVolume(), 1.0f, 0.0f, true);
	if (VoiceSoundClass) UGameplayStatics::SetSoundMixClassOverride(GetWorld(), SettingsSoundMix, VoiceSoundClass, Preferences->GetVoiceVolume(), 1.0f, 0.0f, true);
}

void AAPPlayerController::OpenPhoneSettingsInput(const FInputActionValue&)
{
	OpenPhoneSettings();
}

void AAPPlayerController::TogglePhone()
{
	if (!PhoneWidgetClass) return;
	UAPUIManagerSubsystem* UIManager = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (UIManager)
	{
		if (UAPPhoneWidget* Phone = Cast<UAPPhoneWidget>(UIManager->ToggleWidget(TSubclassOf<UAPUserWidget>(PhoneWidgetClass.Get()), MMOWindowZOrder)))
		{
			ConfigurePhoneApps(Phone);
		}
	}
}

void AAPPlayerController::TogglePartyWindow() { TogglePhoneApp(TEXT("Party"), PartyWidgetClass); }
void AAPPlayerController::ToggleGuildWindow() { TogglePhoneApp(TEXT("Guild"), GuildWidgetClass); }
void AAPPlayerController::ToggleFriendsWindow() { TogglePhoneApp(TEXT("Friends"), FriendsWidgetClass); }
void AAPPlayerController::ToggleQuestLog() { TogglePhoneApp(TEXT("QuestLog"), QuestLogWidgetClass); }
void AAPPlayerController::TogglePartyFinder() { TogglePhoneApp(TEXT("PartyFinder"), PartyFinderWidgetClass); }
void AAPPlayerController::TogglePartyFinderInput(const FInputActionValue&) { TogglePartyFinder(); }
void AAPPlayerController::FocusChatInput(const FInputActionValue&) { FocusChat(); }
void AAPPlayerController::TogglePartyWindowInput(const FInputActionValue&) { TogglePartyWindow(); }
void AAPPlayerController::ToggleGuildWindowInput(const FInputActionValue&) { ToggleGuildWindow(); }
void AAPPlayerController::ToggleFriendsWindowInput(const FInputActionValue&) { ToggleFriendsWindow(); }
void AAPPlayerController::ToggleQuestLogInput(const FInputActionValue&) { ToggleQuestLog(); }

void AAPPlayerController::FocusChat()
{
	if (IsValid(ChatWidget)) ChatWidget->FocusInput();
}

void AAPPlayerController::OpenShop(AAPShopNPC* Shop)
{
	if (!IsLocalController() || !Shop) return;
	const TSubclassOf<UAPShopWidget> WidgetClass = Shop->ShopWidgetClass ? Shop->ShopWidgetClass : DefaultShopWidgetClass;
	if (!WidgetClass) return;
	if (IsValid(ShopWidget)) ShopWidget->CloseWindow();
	ShopWidget = CreateWidget<UAPShopWidget>(this, WidgetClass);
	if (IsValid(ShopWidget))
	{
		ShopWidget->SetShop(Shop);
		ShopWidget->AddToViewport(MMOWindowZOrder);
	}
}

void AAPPlayerController::OpenDungeonEntry(FName DungeonId, AActor* Source, TSubclassOf<UAPDungeonEntryWidget> WidgetClass)
{
	if (!IsLocalController() || DungeonId.IsNone()) return;
	if (!WidgetClass) WidgetClass = DungeonEntryWidgetClass;
	if (!WidgetClass)
	{
		UAPChatComponent::SendSystemMessage(this, TEXT("[던전] 입장 창(DungeonEntryWidgetClass)이 지정되지 않았습니다."));
		if (APNPCBase* Npc = Cast<APNPCBase>(Source)) Npc->EndInteraction(GetPawn());
		return;
	}
	if (IsValid(DungeonEntryWidget)) DungeonEntryWidget->CloseWindow();
	DungeonEntryWidget = CreateWidget<UAPDungeonEntryWidget>(this, WidgetClass);
	if (IsValid(DungeonEntryWidget))
	{
		DungeonEntryWidget->SetDungeon(DungeonId, Source);
		DungeonEntryWidget->AddToViewport(MMOWindowZOrder);
	}
}

void AAPPlayerController::ServerRequestDungeon_Implementation(FName DungeonId, int32 Difficulty, AActor* Source)
{
	FString Error;
	UAPInstanceSubsystem* Instances = UAPInstanceSubsystem::Get(this);
	if (Instances && !Instances->RequestDungeon(GetPlayerState<AAPPlayerState>(), DungeonId, Difficulty, Source, Error) && !Error.IsEmpty()) UAPMMOLibrary::Notify(this, Error);
}

void AAPPlayerController::ServerRespondDungeonReadyCheck_Implementation(int32 CheckId, bool bAccept)
{
	if (UAPInstanceSubsystem* Instances = UAPInstanceSubsystem::Get(this)) Instances->RespondToReadyCheck(GetPlayerState<AAPPlayerState>(), CheckId, bAccept);
}

void AAPPlayerController::ClientDungeonReadyCheck_Implementation(int32 CheckId, FName DungeonId, int32 Difficulty, const FString& LeaderName, float Seconds)
{
	if (!DungeonReadyCheckWidgetClass)
	{
		// No popup assigned yet: accept so parties still work while testing.
		UAPChatComponent::SendSystemMessage(this, FString::Printf(TEXT("[던전] %s 님의 입장 신청을 자동 수락했습니다. (DungeonReadyCheckWidgetClass 미지정)"), *LeaderName));
		ServerRespondDungeonReadyCheck(CheckId, true);
		return;
	}
	if (IsValid(DungeonReadyCheckWidget)) DungeonReadyCheckWidget->CloseWindow();
	DungeonReadyCheckWidget = CreateWidget<UAPDungeonReadyCheckWidget>(this, DungeonReadyCheckWidgetClass);
	if (IsValid(DungeonReadyCheckWidget))
	{
		DungeonReadyCheckWidget->ShowCheck(CheckId, DungeonId, Difficulty, LeaderName, Seconds);
		DungeonReadyCheckWidget->AddToViewport(PopupZOrder);
	}
}

void AAPPlayerController::ClientDungeonReadyCheckEnded_Implementation(int32 CheckId)
{
	if (IsValid(DungeonReadyCheckWidget) && DungeonReadyCheckWidget->GetCheckId() == CheckId) DungeonReadyCheckWidget->CloseWindow();
}

void AAPPlayerController::ClientShowInstanceResult_Implementation(const FAPDungeonResult& Result)
{
	if (!DungeonResultWidgetClass) return;
	FAPDungeonResult LocalResult = Result;
	APItemSlots::ResolveRefs(LocalResult.RewardItems, this);
	if (!IsValid(DungeonResultWidget)) DungeonResultWidget = CreateWidget<UAPDungeonResultWidget>(this, DungeonResultWidgetClass);
	if (IsValid(DungeonResultWidget))
	{
		DungeonResultWidget->SetResult(LocalResult);
		if (!DungeonResultWidget->IsInViewport()) DungeonResultWidget->AddToViewport(DungeonResultZOrder);
	}
}

void AAPPlayerController::ServerLeaveInstance_Implementation()
{
	if (UAPInstanceSubsystem* Instances = UAPInstanceSubsystem::Get(this)) Instances->LeaveInstance(GetPlayerState<AAPPlayerState>());
}

void AAPPlayerController::ServerInstanceReady_Implementation(FName PackageName)
{
	if (UAPInstanceSubsystem* Instances = UAPInstanceSubsystem::Get(this)) Instances->HandleClientReady(GetPlayerState<AAPPlayerState>(), PackageName);
}

void AAPPlayerController::ClientLoadInstance_Implementation(const TSoftObjectPtr<UWorld>& Map, FName PackageName, const FTransform& Transform)
{
	if (ClientInstanceLevels.Contains(PackageName)) return;
	ULevelStreamingDynamic* Streaming = UAPInstanceSubsystem::LoadInstanceLevel(GetWorld(), Map, PackageName, Transform);
	if (!Streaming)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dungeon] Could not load %s on the client."), *Map.ToString());
		return;
	}
	ClientInstanceLevels.Add(PackageName, Streaming);
	ReportedInstanceLevels.Remove(PackageName);
	GetWorldTimerManager().SetTimer(InstanceLevelPollHandle, this, &ThisClass::PollInstanceLevels, 0.2f, true);
}

void AAPPlayerController::PollInstanceLevels()
{
	bool bWaiting = false;
	for (const TPair<FName, TObjectPtr<ULevelStreamingDynamic>>& Pair : ClientInstanceLevels)
	{
		if (ReportedInstanceLevels.Contains(Pair.Key)) continue;
		if (IsValid(Pair.Value) && Pair.Value->IsLevelVisible())
		{
			ReportedInstanceLevels.Add(Pair.Key);
			ServerInstanceReady(Pair.Key);
		}
		else
		{
			bWaiting = true;
		}
	}
	if (!bWaiting) GetWorldTimerManager().ClearTimer(InstanceLevelPollHandle);
}

void AAPPlayerController::ClientUnloadInstance_Implementation(FName PackageName)
{
	TObjectPtr<ULevelStreamingDynamic> Streaming;
	if (!ClientInstanceLevels.RemoveAndCopyValue(PackageName, Streaming)) return;
	ReportedInstanceLevels.Remove(PackageName);
	// Give the return teleport a moment to arrive so the pawn never stands on a vanishing floor.
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [WeakStreaming = TWeakObjectPtr<ULevelStreamingDynamic>(Streaming.Get())]()
	{
		UAPInstanceSubsystem::UnloadInstanceLevel(WeakStreaming.Get());
	}), 1.0f, false);
}

void AAPPlayerController::TeleportPawnAuthoritative(const FVector& Location, const FRotator& Rotation)
{
	APawn* ControlledPawn = GetPawn();
	if (!HasAuthority() || !ControlledPawn) return;
	StopMovement();
	ControlledPawn->TeleportTo(Location, FRotator(0.0f, Rotation.Yaw, 0.0f), false, true);
	if (!IsLocalController()) ClientTeleportPawn(Location, Rotation);
}

void AAPPlayerController::ClientTeleportPawn_Implementation(FVector Location, FRotator Rotation)
{
	StopMovement();
	if (APawn* ControlledPawn = GetPawn()) ControlledPawn->TeleportTo(Location, FRotator(0.0f, Rotation.Yaw, 0.0f), false, true);
}

void AAPPlayerController::ServerBuyFromShop_Implementation(AAPShopNPC* Shop, int32 EntryIndex, int32 Count)
{
	FString Error;
	if (Shop && !Shop->Buy(GetPlayerState<AAPPlayerState>(), EntryIndex, Count, Error) && !Error.IsEmpty()) UAPMMOLibrary::Notify(this, Error);
}

void AAPPlayerController::ServerSellToShop_Implementation(AAPShopNPC* Shop, EAPItemCategory Category, int32 SlotIndex, int32 Count)
{
	FString Error;
	if (Shop && !Shop->Sell(GetPlayerState<AAPPlayerState>(), Category, SlotIndex, Count, Error) && !Error.IsEmpty()) UAPMMOLibrary::Notify(this, Error);
}

void AAPPlayerController::ServerRequestReturnToTown_Implementation(FName TownLevelName)
{
	if (AAPGameMode* GameMode = GetWorld()->GetAuthGameMode<AAPGameMode>()) GameMode->RequestReturnToTown(this, TownLevelName);
}

FName AAPPlayerController::GetConfiguredTownLevelName() const
{
	const UAPDungeonResultWidget* WidgetDefaults = DungeonResultWidgetClass ? DungeonResultWidgetClass->GetDefaultObject<UAPDungeonResultWidget>() : nullptr;
	return WidgetDefaults ? WidgetDefaults->TownLevelName : NAME_None;
}

void AAPPlayerController::ServerRequestRespawn_Implementation()
{
	const AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	if (!APState || !APState->IsDead()) return;
	if (AAPGameMode* GameMode = GetWorld()->GetAuthGameMode<AAPGameMode>()) GameMode->RespawnPlayer(this);
}

void AAPPlayerController::ClientOnPlayerDied_Implementation(float RespawnDelay)
{
	CancelSkillAiming();
	if (!RespawnWidgetClass) return;
	if (!IsValid(RespawnWidget)) RespawnWidget = CreateWidget<UAPRespawnWidget>(this, RespawnWidgetClass);
	if (IsValid(RespawnWidget))
	{
		RespawnWidget->StartCountdown(RespawnDelay);
		if (!RespawnWidget->IsInViewport()) RespawnWidget->AddToViewport(PopupZOrder);
	}
}

void AAPPlayerController::ClientOnPlayerRespawned_Implementation()
{
	if (IsValid(RespawnWidget)) RespawnWidget->CloseWindow();
}

void AAPPlayerController::HandleInviteReceived(EAPInviteType InviteType, const FString& InviterName, const FString& Context)
{
	if (!InvitePopupWidgetClass) return;
	if (!IsValid(InvitePopupWidget)) InvitePopupWidget = CreateWidget<UAPInvitePopupWidget>(this, InvitePopupWidgetClass);
	if (IsValid(InvitePopupWidget))
	{
		InvitePopupWidget->ShowInvite(InviteType, InviterName, Context);
		if (!InvitePopupWidget->IsInViewport()) InvitePopupWidget->AddToViewport(PopupZOrder);
	}
}

void AAPPlayerController::HandleTradeUpdated(const FAPTradeView& View)
{
	if (View.bActive)
	{
		if (!TradeWidgetClass) return;
		if (!IsValid(TradeWidget)) TradeWidget = CreateWidget<UAPTradeWidget>(this, TradeWidgetClass);
		if (IsValid(TradeWidget))
		{
			if (!TradeWidget->IsInViewport()) TradeWidget->AddToViewport(MMOWindowZOrder);
			TradeWidget->RefreshTrade(View);
		}
	}
	else if (IsValid(TradeWidget))
	{
		TradeWidget->CloseWindow();
	}
}

// ================================================================== social UI

bool AAPPlayerController::TryOpenPlayerMenuUnderCursor()
{
	if (!IsLocalController() || !PlayerContextMenuWidgetClass) return false;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	FHitResult PawnHit;
	if (!GetHitResultUnderCursorForObjects(ObjectTypes, false, PawnHit)) return false;
	const APlayerCharacter* OtherPlayer = Cast<APlayerCharacter>(PawnHit.GetActor());
	if (!OtherPlayer || OtherPlayer == GetPawn()) return false;
	const AAPPlayerState* OtherState = OtherPlayer->GetPlayerState<AAPPlayerState>();
	if (!OtherState) return false;
	OpenPlayerContextMenu(OtherState->GetCharacterName(), EAPPlayerMenuContext::World);
	return true;
}

void AAPPlayerController::OpenPlayerContextMenu(const FString& TargetName, EAPPlayerMenuContext Context)
{
	if (!IsLocalController() || !PlayerContextMenuWidgetClass || TargetName.IsEmpty()) return;
	if (const AAPPlayerState* Self = GetPlayerState<AAPPlayerState>(); Self && UAPMMOLibrary::NamesMatch(Self->GetCharacterName(), TargetName)) return;
	if (IsValid(PlayerContextMenu)) PlayerContextMenu->CloseWindow();
	PlayerContextMenu = CreateWidget<UAPPlayerContextMenuWidget>(this, PlayerContextMenuWidgetClass);
	if (!IsValid(PlayerContextMenu)) return;
	PlayerContextMenu->AddToViewport(PopupZOrder + 5);
	PlayerContextMenu->SetAlignmentInViewport(FVector2D::ZeroVector);
	PlayerContextMenu->SetPositionInViewport(UWidgetLayoutLibrary::GetMousePositionOnViewport(this), false);
	PlayerContextMenu->SetTarget(TargetName, Context);
}

void AAPPlayerController::OpenPlayerProfileByName(const FString& TargetName)
{
	AAPPlayerState* Target = UAPMMOLibrary::FindPlayerByName(this, TargetName);
	if (!Target)
	{
		UAPChatComponent::SendSystemMessage(this, TEXT("접속 중인 캐릭터의 프로필만 볼 수 있습니다."));
		return;
	}
	OpenPlayerProfile(Target);
}

void AAPPlayerController::OpenPlayerProfile(AAPPlayerState* Target)
{
	if (!IsLocalController() || !Target) return;
	if (Target == GetPlayerState<AAPPlayerState>()) { OpenCharacterWindow(); return; }
	TSubclassOf<UAPCharacterWidget> WidgetClass = ProfileViewWidgetClass;
	if (!WidgetClass && CharacterWidgetClass && CharacterWidgetClass->IsChildOf(UAPCharacterWidget::StaticClass())) WidgetClass = *CharacterWidgetClass;
	if (!WidgetClass)
	{
		UAPChatComponent::SendSystemMessage(this, TEXT("[UI] 프로필 창(Profile View Widget Class)이 지정되지 않았습니다."));
		return;
	}
	if (IsValid(ProfileViewWidget)) ProfileViewWidget->CloseWindow();
	ProfileViewWidget = CreateWidget<UAPCharacterWidget>(this, WidgetClass);
	if (!IsValid(ProfileViewWidget)) return;
	ProfileViewWidget->AddToViewport(CharacterWindowZOrder + 1);
	ProfileViewWidget->SetViewedPlayer(Target);
}

void AAPPlayerController::OpenFriendRequestSendPopup(const FString& TargetName)
{
	if (!IsLocalController() || TargetName.TrimStartAndEnd().IsEmpty()) return;
	if (!FriendRequestSendPopupClass)
	{
		// No popup assigned: send the request straight away.
		if (SocialComponent) SocialComponent->SendFriendRequest(TargetName, FString());
		return;
	}
	if (IsValid(FriendRequestPopup)) FriendRequestPopup->CloseWindow();
	UAPFriendRequestSendPopupWidget* Popup = CreateWidget<UAPFriendRequestSendPopupWidget>(this, FriendRequestSendPopupClass);
	FriendRequestPopup = Popup;
	if (!Popup) return;
	Popup->AddToViewport(PopupZOrder);
	Popup->SetTargetName(TargetName);
}

void AAPPlayerController::OpenFriendRequestReceivePopup(const FString& FromName, const FString& Comment)
{
	if (!IsLocalController() || !FriendRequestReceivePopupClass) return;
	if (IsValid(FriendRequestPopup)) FriendRequestPopup->CloseWindow();
	UAPFriendRequestReceivePopupWidget* Popup = CreateWidget<UAPFriendRequestReceivePopupWidget>(this, FriendRequestReceivePopupClass);
	FriendRequestPopup = Popup;
	if (!Popup) return;
	Popup->AddToViewport(PopupZOrder);
	Popup->SetRequest(FromName, Comment);
}

void AAPPlayerController::OpenWhisper(const FString& TargetName)
{
	if (!IsLocalController() || TargetName.IsEmpty()) return;
	if (WhisperWindowWidgetClass)
	{
		if (!IsValid(WhisperWindow) || !WhisperWindow->IsInViewport())
		{
			WhisperWindow = CreateWidget<UAPWhisperWindowWidget>(this, WhisperWindowWidgetClass);
			if (IsValid(WhisperWindow)) WhisperWindow->AddToViewport(MMOWindowZOrder);
		}
		if (IsValid(WhisperWindow)) WhisperWindow->SetPartner(TargetName);
		return;
	}
	if (IsValid(ChatWidget)) ChatWidget->StartWhisper(TargetName);
}

void AAPPlayerController::OpenPartyFinderForDungeon(FName DungeonId)
{
	UAPUIManagerSubsystem* UIManager = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (!UIManager || !PartyFinderWidgetClass) return;
	if (UAPPartyFinderWidget* Finder = Cast<UAPPartyFinderWidget>(UIManager->OpenWidget(PartyFinderWidgetClass, MMOWindowZOrder)))
	{
		Finder->SetDungeonFilter(DungeonId);
		Finder->SetTab(0);
	}
}

void AAPPlayerController::ShowNotificationPopup(const FText& Title, const FText& Message, const FText& AcceptLabel, const FText& DeclineLabel, float TimeoutSeconds, TFunction<void(bool)> Callback)
{
	if (!IsLocalController() || !NotificationPopupWidgetClass) return;
	FAPQueuedNotification& Entry = NotificationQueue.AddDefaulted_GetRef();
	Entry.Title = Title;
	Entry.Message = Message;
	Entry.AcceptLabel = AcceptLabel;
	Entry.DeclineLabel = DeclineLabel;
	Entry.TimeoutSeconds = TimeoutSeconds;
	Entry.Callback = MoveTemp(Callback);
	if (!IsValid(NotificationPopupWidget) || !NotificationPopupWidget->IsWaitingForAnswer()) ShowNextNotificationPopup();
}

void AAPPlayerController::ShowNextNotificationPopup()
{
	if (NotificationQueue.IsEmpty() || !NotificationPopupWidgetClass) return;
	if (!IsValid(NotificationPopupWidget))
	{
		NotificationPopupWidget = CreateWidget<UAPNotificationPopupWidget>(this, NotificationPopupWidgetClass);
		if (!IsValid(NotificationPopupWidget)) return;
		NotificationPopupWidget->OnPopupClosed.AddUObject(this, &ThisClass::HandleNotificationPopupClosed);
	}
	FAPQueuedNotification Entry = MoveTemp(NotificationQueue[0]);
	NotificationQueue.RemoveAt(0);
	if (!NotificationPopupWidget->IsInViewport()) NotificationPopupWidget->AddToViewport(PopupZOrder);
	NotificationPopupWidget->ShowNotification(Entry.Title, Entry.Message, Entry.AcceptLabel, Entry.DeclineLabel, Entry.TimeoutSeconds, MoveTemp(Entry.Callback));
}

void AAPPlayerController::HandleNotificationPopupClosed()
{
	ShowNextNotificationPopup();
}

void AAPPlayerController::HandlePartyApplicantsUpdated(const TArray<FAPPartyApplicant>& Applicants)
{
	TSet<FString> Current;
	for (const FAPPartyApplicant& Applicant : Applicants)
	{
		Current.Add(Applicant.Name);
		if (KnownPartyApplicants.Contains(Applicant.Name)) continue;
		const FString ApplicantName = Applicant.Name;
		TWeakObjectPtr<UAPPartyFinderComponent> WeakFinder(PartyFinderComponent.Get());
		ShowNotificationPopup(
			NSLOCTEXT("Party", "ApplicationTitle", "파티 가입 신청"),
			FText::FromString(FString::Printf(TEXT("%s(LV.%d) 님이 파티 가입을 신청했습니다."), *Applicant.Name, Applicant.Level)),
			NSLOCTEXT("Party", "Accept", "수락"), NSLOCTEXT("Party", "Decline", "거절"),
			GetDefault<UAPMMOSettings>()->InviteTimeoutSeconds,
			[WeakFinder, ApplicantName](bool bAccept)
			{
				if (UAPPartyFinderComponent* Finder = WeakFinder.Get()) Finder->RespondToApplicant(ApplicantName, bAccept);
			});
	}
	KnownPartyApplicants = MoveTemp(Current);
}

void AAPPlayerController::HandleGuildApplicationReceived(const FString& ApplicantName, int32 ApplicantLevel)
{
	TWeakObjectPtr<UAPSocialComponent> WeakSocial(SocialComponent.Get());
	if (!NotificationPopupWidgetClass) return;
	ShowNotificationPopup(
		NSLOCTEXT("Guild", "ApplicationTitle", "길드 가입 신청"),
		FText::FromString(FString::Printf(TEXT("%s(LV.%d) 님이 길드 가입을 요청했습니다."), *ApplicantName, ApplicantLevel)),
		NSLOCTEXT("Guild", "Accept", "수락"), NSLOCTEXT("Guild", "Decline", "거절"),
		GetDefault<UAPMMOSettings>()->InviteTimeoutSeconds,
		[WeakSocial, ApplicantName](bool bAccept)
		{
			if (UAPSocialComponent* Social = WeakSocial.Get()) Social->RespondToGuildApplication(ApplicantName, bAccept);
		});
}

void AAPPlayerController::HandleFriendRequestReceived(const FString& FromName, const FString& Message)
{
	UAPChatComponent::SendSystemMessage(this, FString::Printf(TEXT("%s 님으로부터 친구 요청이 도착했습니다. (친구창 > 받은 친구 요청)"), *FromName));
}

// ================================================================== town bus

void AAPPlayerController::OpenTownMap(AAPTownBus* Bus)
{
	if (!IsLocalController() || !Bus) return;
	const TSubclassOf<UAPTownMapWidget> WidgetClass = Bus->TownMapWidgetClass ? Bus->TownMapWidgetClass : TownMapWidgetClass;
	if (!WidgetClass)
	{
		UAPChatComponent::SendSystemMessage(this, TEXT("[버스] 마을 지도(Town Map Widget Class)가 지정되지 않았습니다."));
		return;
	}
	if (IsValid(TownMapWidget)) TownMapWidget->CloseWindow();
	TownMapWidget = CreateWidget<UAPTownMapWidget>(this, WidgetClass);
	if (!IsValid(TownMapWidget)) return;
	TownMapWidget->AddToViewport(MMOWindowZOrder);
	TownMapWidget->SetCurrentBus(Bus);
}

void AAPPlayerController::ServerUseTownBus_Implementation(AAPTownBus* Bus)
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	if (!APState || !IsValid(Bus) || Bus->StopId.IsNone() || !Bus->CanInteract(GetPawn())) return;
	UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this);
	if (Directory && Directory->UnlockTownStop(APState, Bus->StopId))
	{
		FAPTownStopRow Row;
		const FString StopName = UAPTownLibrary::GetTownStopRow(Bus->StopId, Row) ? Row.DisplayName.ToString() : Bus->StopId.ToString();
		UAPMMOLibrary::Notify(APState, FString::Printf(TEXT("[버스] '%s' 정류장이 열렸습니다. 이제 지도에서 이곳으로 이동할 수 있습니다."), *StopName));
	}
}

void AAPPlayerController::ServerTravelToTownStop_Implementation(AAPTownBus* FromBus, FName StopId)
{
	AAPPlayerState* APState = GetPlayerState<AAPPlayerState>();
	if (!APState || !GetPawn() || StopId.IsNone()) return;
	if (!IsValid(FromBus) || !FromBus->CanInteract(GetPawn())) { UAPMMOLibrary::Notify(APState, TEXT("버스 정류장 근처에서만 이동할 수 있습니다.")); return; }
	UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this);
	if (!Directory || !Directory->IsTownStopUnlocked(APState, StopId)) { UAPMMOLibrary::Notify(APState, TEXT("아직 열리지 않은 지역입니다.")); return; }
	FAPTownStopRow Row;
	const bool bHasRow = UAPTownLibrary::GetTownStopRow(StopId, Row);
	if (bHasRow && APState->GetCharacterLevel() < Row.RequiredLevel)
	{
		UAPMMOLibrary::Notify(APState, FString::Printf(TEXT("레벨 %d 이상만 이동할 수 있습니다."), Row.RequiredLevel));
		return;
	}
	if (AAPTownBus* Destination = AAPTownBus::FindBusInWorld(this, StopId))
	{
		const FTransform Arrival = Destination->GetArrivalTransform();
		TeleportPawnAuthoritative(Arrival.GetLocation(), Arrival.Rotator());
		return;
	}
	if (bHasRow && !Row.Map.IsNull())
	{
		if (AAPGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AAPGameMode>() : nullptr) GameMode->TravelPlayerToZone(APState, Row.Map, FString(), true);
		return;
	}
	UAPMMOLibrary::Notify(APState, TEXT("목적지 정류장을 찾을 수 없습니다."));
}

void AAPPlayerController::OpenDungeonRegion(FName RegionId, FName InitialDungeonId, AActor* Source, TSubclassOf<UAPDungeonEntryWidget> WidgetClass)
{
	if (!IsLocalController() || RegionId.IsNone()) return;
	if (!WidgetClass) WidgetClass = DungeonEntryWidgetClass;
	if (!WidgetClass)
	{
		UAPChatComponent::SendSystemMessage(this, TEXT("[던전] 입장 창(DungeonEntryWidgetClass)이 지정되지 않았습니다."));
		if (APNPCBase* Npc = Cast<APNPCBase>(Source)) Npc->EndInteraction(GetPawn());
		return;
	}
	if (IsValid(DungeonEntryWidget)) DungeonEntryWidget->CloseWindow();
	DungeonEntryWidget = CreateWidget<UAPDungeonEntryWidget>(this, WidgetClass);
	if (IsValid(DungeonEntryWidget))
	{
		DungeonEntryWidget->SetRegion(RegionId, InitialDungeonId, Source);
		DungeonEntryWidget->AddToViewport(MMOWindowZOrder);
	}
}
