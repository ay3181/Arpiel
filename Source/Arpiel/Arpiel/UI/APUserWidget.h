#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "APUserWidget.generated.h"

class UWidget;

/**
 * Base class for every Arpiel widget (managed by UAPUIManagerSubsystem when pushed).
 *
 * Draggable windows: tick "Draggable Window" in the WBP class defaults. A left press on the window background
 * (or only inside a child widget named "DragHandle" when one exists) moves the whole window. The background
 * Image/Border must have Visibility = Visible so it receives the mouse. With "Remember Window Position"
 * the offset is kept for the rest of the session (per widget class).
 */
UCLASS()
class ARPIEL_API UAPUserWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "UI")
	void OnPushed();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "UI")
	void OnPopRequested();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "UI")
	void OnPopped();

	/** Completes a requested pop through the owning UI manager. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	bool CompletePop();

	/** Closes this window: pops it from the UI manager stack when it was pushed, otherwise removes it from its parent. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void CloseWindow();

	bool IsPopRequested() const { return bIsPopRequested; }
	void SetPopRequested(bool bInPopRequested) { bIsPopRequested = bInPopRequested; }

	// ---------------------------------------------------------------- Dragging
	/** Moves the drag offset back to zero (the position authored in the WBP). */
	UFUNCTION(BlueprintCallable, Category = "UI|Drag")
	void ResetWindowPosition();

	UFUNCTION(BlueprintPure, Category = "UI|Drag")
	FVector2D GetWindowOffset() const { return WindowOffset; }

	UFUNCTION(BlueprintCallable, Category = "UI|Drag")
	void SetWindowOffset(FVector2D NewOffset);

	UFUNCTION(BlueprintPure, Category = "UI|Drag")
	bool IsDraggingWindow() const { return bDraggingWindow; }

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

	/** The player can move this window with the mouse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Drag")
	bool bDraggableWindow = false;

	/** Keep the dragged position while the game runs (stored per widget class in the UI manager). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Drag", meta = (EditCondition = "bDraggableWindow"))
	bool bRememberWindowPosition = true;

	/** Optional title bar. When it exists only presses inside it start a drag. */
	UPROPERTY(BlueprintReadOnly, Category = "UI|Drag", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> DragHandle;

private:
	bool IsInsideDragArea(const FVector2D& ScreenPosition) const;
	void EndWindowDrag();

	UPROPERTY(Transient)
	bool bIsPopRequested = false;

	bool bDraggingWindow = false;
	FVector2D LastDragScreenPosition = FVector2D::ZeroVector;
	FVector2D WindowOffset = FVector2D::ZeroVector;
};
