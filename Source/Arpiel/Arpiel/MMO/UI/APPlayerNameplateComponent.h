// Screen-space nameplate above other players (name, guild, level, HP). Hidden on the local player by default.

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APPlayerNameplateComponent.generated.h"

class AAPPlayerState;
class UProgressBar;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPlayerNameplateWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Nameplate") void SetPlayerState(AAPPlayerState* InPlayerState);
	UFUNCTION(BlueprintPure, Category = "Nameplate") AAPPlayerState* GetPlayerStateShown() const { return ShownPlayerState.Get(); }

	/** Relation to the local player, for coloring (party = blue, guild = green ...). */
	UFUNCTION(BlueprintPure, Category = "Nameplate") bool IsPartyMemberOfLocalPlayer() const;
	UFUNCTION(BlueprintPure, Category = "Nameplate") bool IsGuildMemberOfLocalPlayer() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Nameplate") void OnNameplateUpdated(AAPPlayerState* InPlayerState);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> GuildText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LevelText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> HealthBar;

private:
	TWeakObjectPtr<AAPPlayerState> ShownPlayerState;
	float RefreshElapsed = 0.0f;
};

UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPPlayerNameplateComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UAPPlayerNameplateComponent();
	virtual void BeginPlay() override;

	void SetPlayerState(AAPPlayerState* InPlayerState);

	/** Show the plate above the local player's own character too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nameplate")
	bool bShowForLocalPlayer = false;

	/** Hide plates farther than this from the camera owner (0 = always). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nameplate", meta = (ClampMin = "0.0"))
	float MaxVisibleDistance = 3000.0f;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void RefreshVisibility();
	TWeakObjectPtr<AAPPlayerState> PendingPlayerState;
};
