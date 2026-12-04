// Portal / dungeon entrance. Server decides how the player travels (see AAPGameMode::TravelPlayerToZone).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "APZonePortal.generated.h"

class UBoxComponent;
class AAPPlayerState;
class UUserWidget;

UCLASS(Blueprintable)
class ARPIEL_API AAPZonePortal : public AActor
{
	GENERATED_BODY()

public:
	AAPZonePortal();

	/** 던전 데이터 테이블의 Row Name입니다. 지정하면 상호작용 시 던전 입장 창(난이도/파티 확인)을 열고 Target Map은 무시합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Dungeon")
	FName DungeonId;

	/** 이 포탈에서 사용할 던전 입장 위젯입니다. UAPDungeonEntryWidget의 자식 위젯을 지정하며, 비워 두면 플레이어 컨트롤러의 기본 위젯을 사용합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Dungeon")
	TSubclassOf<class UAPDungeonEntryWidget> DungeonEntryWidgetClass;

	/** 이동할 목적지 맵입니다. Dungeon Id가 지정된 던전 입구에서는 무시됩니다. 단일 서버 모드에서는 서버 이동이 시작되어 같은 서버의 플레이어가 함께 이동할 수 있습니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	TSoftObjectPtr<UWorld> TargetMap;

	/** Target Map을 운영하는 다른 존 서버의 주소(ip:port)입니다. 비워 두면 현재 서버 구성에 따라 단독 또는 서버 전체가 맵을 이동합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	FString TargetServerAddress;

	/** 단일 서버 맵 이동에서 파티장(또는 솔로 플레이어)만 이동을 시작할 수 있게 합니다. Target Server Address를 지정한 서버 간 이동에는 적용되지 않습니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bRequirePartyLeader = true;

	/** 포탈을 사용할 수 있는 최소 캐릭터 레벨입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal", meta = (ClampMin = "1"))
	int32 RequiredLevel = 1;

	/** 켜면 트리거 영역에 진입할 때 자동 이동합니다. 기본은 상호작용 이동이며, Dungeon Id 또는 Popup Widget Class가 지정된 경우 겹침 자동 이동은 동작하지 않습니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bTravelOnOverlap = false;

	/** 상호작용 시 표시할 팝업 위젯입니다. 지정하면 팝업 확인 흐름을 사용하고, 트리거 겹침으로 자동 이동하지 않습니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Interaction")
	TSubclassOf<UUserWidget> PopupWidgetClass;

	/** 플레이어가 포탈과 상호작용할 수 있는 최대 수평 거리입니다. 기본값은 400입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Interaction", meta = (ClampMin = "0.0"))
	float InteractionRange = 400.0f;

	UFUNCTION(BlueprintPure, Category = "Portal|Interaction")
	bool CanInteract(const APawn* Player) const;

	/** Server: validates and travels. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Portal")
	bool UsePortal(AAPPlayerState* Player);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal") TObjectPtr<UBoxComponent> TriggerBox;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
