#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DataTable.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Arpiel/MMO/Economy/APTradeComponent.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/UI/Story/APNPCDialogueData.h"
#include "Arpiel/UI/Story/APQuestDialogueData.h"
#include "Components/SlateWrapperTypes.h"
#include "APPlayerController.generated.h"

class AActor;
class UInputAction;
class UInputMappingContext;
class UUserWidget;
class UAPUserWidget;
class UAPInventoryWidget;
class UAPSkillBookWidget;
class UAPDungeonResultWidget;
class UAPChatComponent;
class UAPSocialComponent;
class UAPTradeComponent;
class UAPChatWidget;
class UAPRespawnWidget;
class UAPTradeWidget;
class UAPShopWidget;
class UAPInvitePopupWidget;
class AAPShopNPC;
class UAPDungeonEntryWidget;
class UAPDungeonReadyCheckWidget;
class UAPPartyFinderComponent;
class UAPPlayerContextMenuWidget;
class UAPCharacterWidget;
class UAPFriendRequestSendPopupWidget;
class UAPFriendRequestReceivePopupWidget;
class UAPWhisperWindowWidget;
class UAPNotificationPopupWidget;
class UAPPhoneWidget;
class USoundMix;
class USoundClass;
class UAPQuestDialogueWidget;
class AAPStoryDialogueController;
class UDataTable;
class UAPTownMapWidget;
class AAPTownBus;
class ULevelStreamingDynamic;
class AAPTreasureChest;
class AAPLootDrop;
class AAPZonePortal;
class APNPCBase;
struct FInputActionValue;

/** A popup waiting for its turn (one notification popup is shown at a time). */
struct FAPQueuedNotification
{
	FText Title;
	FText Message;
	FText AcceptLabel;
	FText DeclineLabel;
	float TimeoutSeconds = 0.0f;
	TFunction<void(bool)> Callback;
};

/** Owns click-to-move and mouse camera controls for the local player. */
UCLASS()
class ARPIEL_API AAPPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AAPPlayerController();

	/**
	 * Debug (console: DebugSkill SkillId). Casts a skill from the SkillDataTable at the mouse ground point
	 * (clamped to the skill's Range) and hits every enemy inside AreaRadius. No animation; draws a debug circle.
	 */
	UFUNCTION(Exec)
	void DebugSkill(FName SkillId);

	/** Debug (console: DebugRefillMana). */
	UFUNCTION(Exec)
	void DebugRefillMana();

	/** Opens or closes the category-based inventory window. Bind this from an input action or HUD button. */
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|Inventory")
	void ToggleInventory();

	/** Opens or closes the character window. Works with the temporary plain UserWidget WBP as well. */
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|Character")
	void ToggleCharacterWindow();
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|Skill") void ToggleSkillWindow();

	/** True while a skill key was pressed and the player is choosing where to cast it (left click casts). */
	UFUNCTION(BlueprintPure, Category = "Skill")
	bool IsAimingSkill() const { return !AimingSkillId.IsNone(); }

	/** Skill currently being aimed, None if not aiming. Useful for highlighting the quickslot in the HUD. */
	UFUNCTION(BlueprintPure, Category = "Skill")
	FName GetAimingSkillId() const { return AimingSkillId; }

	/** Cancels skill aiming without casting (right click / Esc / same skill key again). */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	void CancelSkillAiming();

	/** Opens the character window unless it is already open; used after equipping from inventory. */
	UFUNCTION(BlueprintCallable, Category = "UI|Character")
	void OpenCharacterWindow();

	/** Opens the finished stage's result WBP. Returns the current widget if it is already open. */
	UFUNCTION(BlueprintCallable, Category = "UI|Dungeon Result")
	UAPDungeonResultWidget* OpenDungeonResult();

	/** Common entry point for NPCs, portals, chests, loot and town buses. */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void Interact(AActor* Target);

	/** Interacts with the closest available actor in range (Z key). */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void InteractNearest();

	/** Opens the popup assigned on a nearby portal. Called by Z or right click. */
	UFUNCTION(BlueprintCallable, Category = "UI|Portal")
	void OpenPortalPopup(AAPZonePortal* Portal);
	/** Bind the popup WBP's confirm button to this function. */
	UFUNCTION(BlueprintCallable, Category = "UI|Portal")
	void ConfirmPortalTravel();
	/** Bind the popup WBP's cancel button to this function. */
	UFUNCTION(BlueprintCallable, Category = "UI|Portal")
	void ClosePortalPopup();

	// ---------------------------------------------------------------- MMO components
	UFUNCTION(BlueprintPure, Category = "MMO") UAPChatComponent* GetChat() const { return ChatComponent; }
	UFUNCTION(BlueprintPure, Category = "MMO") UAPSocialComponent* GetSocial() const { return SocialComponent; }
	UFUNCTION(BlueprintPure, Category = "MMO") UAPTradeComponent* GetTrade() const { return TradeComponent; }
	UFUNCTION(BlueprintPure, Category = "Input") UInputMappingContext* GetPlayerMappingContext() const { return PlayerMappingContext; }

	// ---------------------------------------------------------------- MMO windows (WBPs assigned in BP_PlayerController)
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|MMO") void TogglePartyWindow();
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|MMO") void ToggleGuildWindow();
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|MMO") void ToggleFriendsWindow();
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|MMO") void ToggleQuestLog();
	/** Puts keyboard focus into the chat input (Enter key). */
	UFUNCTION(BlueprintCallable, Category = "UI|MMO") void FocusChat();
	UFUNCTION(BlueprintCallable, Category = "UI|MMO") void OpenShop(AAPShopNPC* Shop);
	/** Dungeon / training entry window for an NPC or portal (WidgetClass empty = DungeonEntryWidgetClass). */
	UFUNCTION(BlueprintCallable, Category = "UI|Dungeon") void OpenDungeonEntry(FName DungeonId, AActor* Source, TSubclassOf<UAPDungeonEntryWidget> WidgetClass);
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|MMO") void TogglePartyFinder();
	UFUNCTION(Exec, BlueprintCallable, Category = "UI|Phone") void TogglePhone();
	/** Opens the phone and selects the Settings app. Bind this to the settings IA. */
	UFUNCTION(BlueprintCallable, Category = "UI|Phone") void OpenPhoneSettings();
	UFUNCTION(BlueprintCallable, Category = "Settings|Sound") void ApplySoundSettings();
	UFUNCTION(BlueprintPure, Category = "MMO") UAPPartyFinderComponent* GetPartyFinder() const { return PartyFinderComponent; }
	UFUNCTION(BlueprintPure, Category = "UI|MMO") UAPChatWidget* GetChatWidget() const { return ChatWidget; }

	/** Console shortcut: "Chat /p hello", "Chat /invite 이름" ... */
	UFUNCTION(Exec) void Chat(const FString& Line);

	// ---------------------------------------------------------------- Social UI (WBPs assigned in BP_PlayerController)
	/** Right-click menu on another player (프로필 보기 / 친구추가 / 귓속말 / 거래요청 / 차단 ...), opened at the mouse. */
	UFUNCTION(BlueprintCallable, Category = "UI|Social") void OpenPlayerContextMenu(const FString& TargetName, EAPPlayerMenuContext Context);
	/** Character window (WBP_CharacterWidget) showing another player's profile. */
	UFUNCTION(BlueprintCallable, Category = "UI|Social") void OpenPlayerProfile(AAPPlayerState* Target);
	UFUNCTION(BlueprintCallable, Category = "UI|Social") void OpenPlayerProfileByName(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "UI|Social") void OpenFriendRequestSendPopup(const FString& TargetName);
	UFUNCTION(BlueprintCallable, Category = "UI|Social") void OpenFriendRequestReceivePopup(const FString& FromName, const FString& Comment);
	/** Whisper window when assigned, otherwise "/w 이름 " in the chat box. */
	UFUNCTION(BlueprintCallable, Category = "UI|Social") void OpenWhisper(const FString& TargetName);
	/** Party list filtered to a dungeon (dungeon window "파티 찾기"). */
	UFUNCTION(BlueprintCallable, Category = "UI|MMO") void OpenPartyFinderForDungeon(FName DungeonId);
	/** Generic popup queue (title / message / two buttons / optional auto-decline seconds). */
	void ShowNotificationPopup(const FText& Title, const FText& Message, const FText& AcceptLabel, const FText& DeclineLabel, float TimeoutSeconds, TFunction<void(bool)> Callback);

	// ---------------------------------------------------------------- Town bus
	UFUNCTION(BlueprintCallable, Category = "UI|Town") void OpenTownMap(AAPTownBus* Bus);
	/** Town map: warp from FromBus to the unlocked stop StopId. */
	UFUNCTION(Server, Reliable) void ServerTravelToTownStop(AAPTownBus* FromBus, FName StopId);
	/** Dungeon window for a whole region (map of all its dungeons). */
	UFUNCTION(BlueprintCallable, Category = "UI|Dungeon") void OpenDungeonRegion(FName RegionId, FName InitialDungeonId, AActor* Source, TSubclassOf<UAPDungeonEntryWidget> WidgetClass);

	// ---------------------------------------------------------------- Server requests
	/** Dungeon entry window "enter" (Source = the NPC / portal it was opened from). */
	UFUNCTION(Server, Reliable) void ServerRequestDungeon(FName DungeonId, int32 Difficulty, AActor* Source);
	UFUNCTION(Server, Reliable) void ServerRespondDungeonReadyCheck(int32 CheckId, bool bAccept);
	UFUNCTION(Server, Reliable) void ServerBuyFromShop(AAPShopNPC* Shop, int32 EntryIndex, int32 Count);
	UFUNCTION(Server, Reliable) void ServerSellToShop(AAPShopNPC* Shop, EAPItemCategory Category, int32 SlotIndex, int32 Count);
	/** Dungeon result "Return to town" in online games. */
	UFUNCTION(Server, Reliable) void ServerRequestReturnToTown(FName TownLevelName);
	/** Destination authored on the server's result widget class. */
	FName GetConfiguredTownLevelName() const;
	/** Respawn widget "revive now" button (respawns at the closest respawn point immediately). */
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "MMO|Respawn") void ServerRequestRespawn();

	// ---------------------------------------------------------------- Server -> client notifications
	UFUNCTION(Client, Reliable) void ClientOnPlayerDied(float RespawnDelay);
	UFUNCTION(Client, Reliable) void ClientOnPlayerRespawned();

	// ---------------------------------------------------------------- Dungeon instances (UAPInstanceSubsystem)
	/** In-dungeon HUD leave button / result window "town" button. */
	UFUNCTION(Server, Reliable) void ServerLeaveInstance();
	/** Client: load the party's private dungeon copy (same package name as the server's). */
	UFUNCTION(Client, Reliable) void ClientLoadInstance(const TSoftObjectPtr<UWorld>& Map, FName PackageName, const FTransform& Transform);
	UFUNCTION(Client, Reliable) void ClientUnloadInstance(FName PackageName);
	UFUNCTION(Server, Reliable) void ServerInstanceReady(FName PackageName);
	/** Party member: the leader wants to enter (accept / decline popup). */
	UFUNCTION(Client, Reliable) void ClientDungeonReadyCheck(int32 CheckId, FName DungeonId, int32 Difficulty, const FString& LeaderName, float Seconds);
	UFUNCTION(Client, Reliable) void ClientDungeonReadyCheckEnded(int32 CheckId);
	/** Personal dungeon result (opens the Dungeon Result widget). */
	UFUNCTION(Client, Reliable) void ClientShowInstanceResult(const FAPDungeonResult& Result);
	/** Server: moves the pawn and tells the owning client (stops click-to-move first). */
	void TeleportPawnAuthoritative(const FVector& Location, const FRotator& Rotation);
	UFUNCTION(Client, Reliable) void ClientTeleportPawn(FVector Location, FRotator Rotation);

protected:
	virtual void BeginPlay() override;
	virtual void BeginPlayingState() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnRep_PlayerState() override;

	/** Creates the town or dungeon game-screen widget for the current map. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshGameScreen();

	/** Copies the editor-assigned input and UI defaults from another controller CDO. */
	void CopyConfiguredDefaultsFrom(const AAPPlayerController& Source);

private:
	/** Assign the enhanced-input assets in BP_PlayerController; no asset paths are loaded from C++. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> PlayerMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> BasicAttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraZoomAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ClickMoveAction;

	/** I key action from IMC_Player. Opens/closes the inventory window. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InventoryAction;

	/** C key action from IMC_Player. Opens/closes the character window. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ShowStatusAction;

	/** K key action from IMC_Player. Opens/closes the skill book window. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SkillBookAction;

	/** Consumable quickslot actions. Their keys are defined by PlayerMappingContext. */
	UPROPERTY(EditDefaultsOnly, Category = "Input|Quickslot")
	TObjectPtr<UInputAction> Quickslot1Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Quickslot")
	TObjectPtr<UInputAction> Quickslot2Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Quickslot")
	TObjectPtr<UInputAction> Quickslot3Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Quickslot")
	TObjectPtr<UInputAction> Quickslot4Action;

	/** Skill quickslot actions. Their keys are defined by PlayerMappingContext. */
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot1Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot2Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot3Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot4Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot5Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot6Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot7Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> SkillQuickslot8Action;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Skill Quickslot")
	TObjectPtr<UInputAction> UltimateSkillAction;

	/** Persistent HUD used on town maps. Assign a WBP derived from UAPUserWidget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Game Screen")
	TSubclassOf<UAPUserWidget> TownHUDClass;

	/** Persistent HUD used on dungeon and tutorial maps. Assign a WBP derived from UAPUserWidget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Game Screen")
	TSubclassOf<UAPUserWidget> DungeonHUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Game Screen")
	int32 GameScreenZOrder = 0;

	UPROPERTY(Transient)
	TObjectPtr<UAPUserWidget> GameScreenWidget;

	/** WBP child of UAPDungeonResultWidget, shown when FinishDungeon is called. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dungeon Result")
	TSubclassOf<UAPDungeonResultWidget> DungeonResultWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Dungeon Result")
	int32 DungeonResultZOrder = 30;

	UPROPERTY(Transient)
	TObjectPtr<UAPDungeonResultWidget> DungeonResultWidget;

	/** Assign the final inventory WBP (derived from UAPInventoryWidget) in the controller Blueprint. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Inventory")
	TSubclassOf<UAPInventoryWidget> InventoryWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Inventory")
	int32 InventoryZOrder = 20;

	UPROPERTY(Transient)
	TObjectPtr<UAPInventoryWidget> InventoryWidget;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Skill") TSubclassOf<UAPSkillBookWidget> SkillBookWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Skill") int32 SkillBookZOrder = 22;
	UPROPERTY(Transient) TObjectPtr<UAPSkillBookWidget> SkillBookWidget;

	/** Temporary WBP may inherit directly from UserWidget; change this to the final status-window WBP later. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Character")
	TSubclassOf<UUserWidget> CharacterWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI|Character")
	int32 CharacterWindowZOrder = 21;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CharacterWidget;

	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float BasicAttackCooldown = 0.45f;

	// ---------------------------------------------------------------- MMO
	UPROPERTY(VisibleAnywhere, Category = "MMO") TObjectPtr<UAPChatComponent> ChatComponent;
	UPROPERTY(VisibleAnywhere, Category = "MMO") TObjectPtr<UAPSocialComponent> SocialComponent;
	UPROPERTY(VisibleAnywhere, Category = "MMO") TObjectPtr<UAPTradeComponent> TradeComponent;

	/** Optional keys for the MMO windows (add them to PlayerMappingContext). */
	UPROPERTY(EditDefaultsOnly, Category = "Input|MMO") TObjectPtr<UInputAction> ChatFocusAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input|MMO") TObjectPtr<UInputAction> PartyWindowAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input|MMO") TObjectPtr<UInputAction> GuildWindowAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input|MMO") TObjectPtr<UInputAction> FriendsWindowAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input|MMO") TObjectPtr<UInputAction> QuestLogAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input|Phone") TObjectPtr<UInputAction> SettingsAction;

	/** Persistent chat box (child of UAPChatWidget), created with the game screen. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPChatWidget> ChatWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") int32 ChatZOrder = 5;
	UPROPERTY(Transient) TObjectPtr<UAPChatWidget> ChatWidget;
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPUserWidget> PartyWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPUserWidget> GuildWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPUserWidget> FriendsWidgetClass;
	/** Phone shell hosting social and party widgets. Assign a WBP derived from UAPPhoneWidget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Phone") TSubclassOf<UAPPhoneWidget> PhoneWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Phone") TSubclassOf<UAPUserWidget> SettingsWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Sound") TObjectPtr<USoundMix> SettingsSoundMix;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Sound") TObjectPtr<USoundClass> MasterSoundClass;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Sound") TObjectPtr<USoundClass> MusicSoundClass;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Sound") TObjectPtr<USoundClass> EffectsSoundClass;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Sound") TObjectPtr<USoundClass> VoiceSoundClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPUserWidget> QuestLogWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") int32 MMOWindowZOrder = 23;
	/** Shown while dead (child of UAPRespawnWidget). */
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPRespawnWidget> RespawnWidgetClass;
	UPROPERTY(Transient) TObjectPtr<UAPRespawnWidget> RespawnWidget;
	/** Opened automatically when a trade starts (child of UAPTradeWidget). */
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPTradeWidget> TradeWidgetClass;
	UPROPERTY(Transient) TObjectPtr<UAPTradeWidget> TradeWidget;
	/** Fallback shop window when the shop NPC has none assigned. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPShopWidget> DefaultShopWidgetClass;
	UPROPERTY(Transient) TObjectPtr<UAPShopWidget> ShopWidget;
	/** Default dungeon entry window (child of UAPDungeonEntryWidget); NPCs / portals may override it. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dungeon") TSubclassOf<UAPDungeonEntryWidget> DungeonEntryWidgetClass;
	/** Party ready-check popup (child of UAPDungeonReadyCheckWidget). Empty = members auto-accept. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dungeon") TSubclassOf<UAPDungeonReadyCheckWidget> DungeonReadyCheckWidgetClass;
	/** Party finder board (child of UAPPartyFinderWidget). */
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPUserWidget> PartyFinderWidgetClass;
	/** Shared NPC dialogue rows, NPC character art, and compact dialogue widget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dialogue") TObjectPtr<UDataTable> NPCDialogueTable;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dialogue") TObjectPtr<UDataTable> NPCDialogueCharacterTable;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dialogue") TSubclassOf<UAPQuestDialogueWidget> NPCDialogueWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dialogue") int32 NPCDialogueZOrder = 25;
	/** DT_QuestDialogue (FAPQuestDialogueRow): sub-quest offer/report lines and main-quest final offer lines. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dialogue") TObjectPtr<UDataTable> QuestDialogueTable;
	/**
	 * Blueprint child of AAPStoryDialogueController with Dialogue Widget Class = WBP_StoryDialogue and the story
	 * character table set. Spawned locally to play main-quest scripts (OfferStorySceneId / ReportStorySceneId).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Dialogue") TSubclassOf<AAPStoryDialogueController> QuestStoryControllerClass;
	UPROPERTY(Transient) TObjectPtr<AAPStoryDialogueController> QuestStoryController;
	UPROPERTY(Transient) TObjectPtr<UAPQuestDialogueWidget> ActiveNPCDialogueWidget;
	UPROPERTY(Transient) TObjectPtr<APNPCBase> ActiveDialogueNPC;
	TArray<const FAPNPCDialogueRow*> ActiveNPCDialogueRows;
	int32 ActiveNPCDialogueRowIndex = 0;
	TArray<const FAPQuestDialogueRow*> ActiveQuestDialogueRows;
	int32 ActiveQuestDialogueRowIndex = 0;
	FAPQuestDialogueRuntimeState NPCDialogueRuntimeState;
	FName ActiveNPCQuestId;
	uint8 ActiveNPCDialogueMode = 0;
	bool bNPCDialogueIsInitialGroup = false;
	uint8 PendingStoryFollowUp = 0;
	ESlateVisibility SavedNPCDialogueVisibility = ESlateVisibility::Visible;
	bool bWaitingForNPCQuestUpdate = false;
	bool bActiveQuestIsMain = false;
	/** The offer follows a main-quest report to the same NPC ("보고" = next "중요 부탁"). */
	bool bChainedMainOffer = false;
	bool bQuestStoryActive = false;
	bool bNPCDialogueWidgetHidden = false;
	UPROPERTY(EditDefaultsOnly, Category = "Input|MMO") TObjectPtr<UInputAction> PartyFinderAction;
	UPROPERTY(VisibleAnywhere, Category = "MMO") TObjectPtr<UAPPartyFinderComponent> PartyFinderComponent;
	UPROPERTY(Transient) TObjectPtr<UAPDungeonEntryWidget> DungeonEntryWidget;
	UPROPERTY(Transient) TObjectPtr<UAPDungeonReadyCheckWidget> DungeonReadyCheckWidget;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<ULevelStreamingDynamic>> ClientInstanceLevels;
	TSet<FName> ReportedInstanceLevels;
	FTimerHandle InstanceLevelPollHandle;
	void PollInstanceLevels();
	void TogglePartyFinderInput(const FInputActionValue& Value);
	/** Local: follow our PlayerState's dungeon state (HUD swap + hiding the other level). */
	void BindPlayerStateEvents();
	void HandleInstanceChanged();
	TWeakObjectPtr<class AAPPlayerState> BoundPlayerState;
	FDelegateHandle InstanceChangedHandle;
	/** Party/guild/trade invite popup (child of UAPInvitePopupWidget). */
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") TSubclassOf<UAPInvitePopupWidget> InvitePopupWidgetClass;
	UPROPERTY(Transient) TObjectPtr<UAPInvitePopupWidget> InvitePopupWidget;
	UPROPERTY(EditDefaultsOnly, Category = "UI|MMO") int32 PopupZOrder = 40;
	UPROPERTY(Transient) TObjectPtr<AAPZonePortal> ActivePortal;
	UPROPERTY(Transient) TObjectPtr<UUserWidget> ActivePortalPopup;

	UFUNCTION() void HandleInviteReceived(EAPInviteType InviteType, const FString& InviterName, const FString& Context);

	// ---------------------------------------------------------------- Social UI
	/** Right-click player menu (child of UAPPlayerContextMenuWidget). */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Social") TSubclassOf<UAPPlayerContextMenuWidget> PlayerContextMenuWidgetClass;
	/** Other player's profile (child of UAPCharacterWidget). Empty = Character Widget Class when it is a UAPCharacterWidget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Social") TSubclassOf<UAPCharacterWidget> ProfileViewWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Social") TSubclassOf<UAPFriendRequestSendPopupWidget> FriendRequestSendPopupClass;
	UPROPERTY(EditDefaultsOnly, Category = "UI|Social") TSubclassOf<UAPFriendRequestReceivePopupWidget> FriendRequestReceivePopupClass;
	/** Optional 1:1 whisper window (child of UAPWhisperWindowWidget). */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Social") TSubclassOf<UAPWhisperWindowWidget> WhisperWindowWidgetClass;
	/** Party / guild application popups and other "알림" popups (child of UAPNotificationPopupWidget). */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Social") TSubclassOf<UAPNotificationPopupWidget> NotificationPopupWidgetClass;
	/** Default town map for buses without their own (child of UAPTownMapWidget). */
	UPROPERTY(EditDefaultsOnly, Category = "UI|Town") TSubclassOf<UAPTownMapWidget> TownMapWidgetClass;

	UPROPERTY(Transient) TObjectPtr<UAPPlayerContextMenuWidget> PlayerContextMenu;
	UPROPERTY(Transient) TObjectPtr<UAPCharacterWidget> ProfileViewWidget;
	UPROPERTY(Transient) TObjectPtr<UAPUserWidget> FriendRequestPopup;
	UPROPERTY(Transient) TObjectPtr<UAPWhisperWindowWidget> WhisperWindow;
	UPROPERTY(Transient) TObjectPtr<UAPNotificationPopupWidget> NotificationPopupWidget;
	UPROPERTY(Transient) TObjectPtr<UAPTownMapWidget> TownMapWidget;
	TArray<FAPQueuedNotification> NotificationQueue;
	TSet<FString> KnownPartyApplicants;

	UFUNCTION() void HandlePartyApplicantsUpdated(const TArray<FAPPartyApplicant>& Applicants);
	UFUNCTION() void HandleGuildApplicationReceived(const FString& ApplicantName, int32 ApplicantLevel);
	UFUNCTION() void HandleFriendRequestReceived(const FString& FromName, const FString& Message);
	void ShowNextNotificationPopup();
	void HandleNotificationPopupClosed();
	/** Right click: another player under the cursor opens the player menu. */
	bool TryOpenPlayerMenuUnderCursor();
	UFUNCTION(Server, Reliable) void ServerUseTownBus(AAPTownBus* Bus);
	UFUNCTION() void HandleTradeUpdated(const FAPTradeView& View);
	void ToggleMMOWindow(TSubclassOf<UAPUserWidget> WidgetClass);
	void TogglePhoneApp(FName AppId, TSubclassOf<UAPUserWidget> ContentClass);
	void ConfigurePhoneApps(UAPPhoneWidget* Phone) const;
	void OpenPhoneSettingsInput(const FInputActionValue& Value);
	void FocusChatInput(const FInputActionValue& Value);
	void TogglePartyWindowInput(const FInputActionValue& Value);
	void ToggleGuildWindowInput(const FInputActionValue& Value);
	void ToggleFriendsWindowInput(const FInputActionValue& Value);
	void ToggleQuestLogInput(const FInputActionValue& Value);
	void StartNPCDialogue(APNPCBase* NPC);
	void ShowNPCInteractionMenu();
	void ResetNPCQuestFlow();
	void StartNPCDialogueGroup(FName DialogueId, bool bIsInitialDialogue = false);
	void AdvanceNPCDialogue();
	void PresentNPCDialogueRow(const FAPNPCDialogueRow& Row);
	void StartQuestOffer(FName QuestId, bool bChainedFromReport);
	void PresentQuestOffer();
	void PresentQuestOfferChoices(FAPQuestDialogueViewData ViewData);
	void StartQuestReport(FName QuestId);
	void FinishQuestReport();
	void StartQuestDialogueLines(EAPQuestDialoguePhase Phase);
	void AdvanceQuestDialogueLines();
	FAPQuestDialogueViewData MakeNPCFallbackView(const FText& Text) const;
	bool PlayQuestStory(FName SceneId, uint8 FollowUp);
	void UnbindQuestStory();
	void SetNPCDialogueWidgetHidden(bool bShouldHide);
	void RefreshNPCInteractionMenu();
	void ClearNPCDialogue(bool bCloseWidget);
	UFUNCTION()
	void HandleQuestStoryFinished(FName SceneId);
	UFUNCTION()
	void HandleQuestStoryCancelled(FName SceneId);
	UFUNCTION() 
	void HandleNPCDialogueChoice(FAPNPCDialogueChoice Choice);
	UFUNCTION()
	void HandleNPCDialogueAdvance();
	UFUNCTION()
	void HandleNPCDialogueClosed();
	UFUNCTION()
	void HandleNPCQuestAccepted();
	UFUNCTION()
	void HandleNPCQuestDeclined();
	UFUNCTION()
	void HandleNPCQuestLogChanged();

	UFUNCTION(Server, Reliable) void ServerCastSkill(FName SkillId, FVector_NetQuantize Center, AActor* TargetActor);
	UFUNCTION(Server, Reliable) void ServerInteractWorldObject(AActor* Target);
	UFUNCTION(Server, Reliable) void ServerConfirmPortalTravel(AAPZonePortal* Portal);
	UFUNCTION(Server, Reliable) void ServerDebugRefillMana();
	UFUNCTION(Client, Reliable) void ClientChestOpened(AAPTreasureChest* Chest, const TArray<FDataTableRowHandle>& GrantedItems);
	/** Server: commits and runs a skill at Center (authoritative version of DebugSkill). */
	void CastSkillAuthoritative(FName SkillId, FVector Center, AActor* TargetActor);
	/** Server: interaction with chests, loot and travel actors. */
	void InteractWorldObjectAuthoritative(AActor* Target);

	float NextBasicAttackTime = 0.0f;

	/** Skill waiting for a left click. None = not aiming. */
	FName AimingSkillId;

	/**
	 * Set when a mouse press was used to cast/cancel a skill. Click-to-move and basic attack ignore the mouse
	 * until that button is released, so the same click never also moves or attacks.
	 */
	bool bSuppressLeftMouseUntilRelease = false;
	bool bSuppressRightMouseUntilRelease = false;

	/** Extension points for map-specific controllers such as the tutorial controller. */
protected:
	/** Skill key pressed: start aiming (or cancel if the same skill is already being aimed). */
	virtual void BeginSkillAiming(FName SkillId);
	/** Left click while aiming: cast at the current mouse point. */
	void ConfirmSkillAiming();
	void HandleLeftMousePressed();
	void HandleLeftMouseReleased();
	void HandleRightMouseReleased();
	void HandleCancelKeyPressed();
	/** Mouse input is reserved for skill aiming (aiming now, or the casting click is still held). */
	bool IsMouseReservedForSkill() const;
	/** One-frame preview of the aimed skill's area at the mouse point. */
	void DrawSkillAimPreview();

	void HandleCameraZoom(const FInputActionValue& Value);
	void MoveToCursor(const FInputActionValue& Value);
	void InteractWithTreasureChest();
	virtual void BeginBasicAttackInput(const FInputActionValue& Value);
	virtual void EndBasicAttackInput(const FInputActionValue& Value);
	void ToggleInventoryInput(const FInputActionValue& Value);
	void ToggleCharacterWindowInput(const FInputActionValue& Value);
	void ToggleSkillWindowInput(const FInputActionValue& Value);
	void UseQuickslot(const FInputActionValue& Value, int32 QuickslotIndex);
	virtual void UseSkillQuickslot(const FInputActionValue& Value, int32 QuickslotIndex);
	virtual void UseUltimateSkill(const FInputActionValue& Value);
	virtual void BasicAttack(const FInputActionValue& Value);
	TSubclassOf<UAPUserWidget> GetGameScreenClass() const;

	/** Pawn under the cursor (other than ours), otherwise the ground point under the cursor. */
	bool GetCursorAimLocation(FVector& OutLocation) const;

	/** Intersects the mouse ray with a horizontal plane at AimHeight. Used for screen-accurate horizontal projectile aiming. */
	bool GetCursorAimLocationAtHeight(float AimHeight, FVector& OutLocation) const;

	/**
	 * Ground point under the mouse for a ground-targeted skill. Ignores pawns (aims at the floor under them),
	 * clamps the horizontal distance from our pawn to MaxRange (0 = no clamp) and snaps Z back onto the ground.
	 */
	bool GetSkillTargetLocation(float MaxRange, FVector& OutLocation) const;

	/** Projects a point straight down onto the ground. Returns false (InOutLocation unchanged) if nothing is below. */
	bool SnapToGround(FVector& InOutLocation) const;

	/** One damage tick of an area skill: every living enemy within Radius of Center (closest first, up to MaxTargets; 0 = all). */
	int32 ApplySkillAreaHit(FName SkillId, const FVector& Center, float Radius, int32 MaxTargets, float& OutTotalDamage, FString& OutLog);
};
