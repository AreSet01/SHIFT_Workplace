#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"
#include "ShiftBottomDockWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftBottomDockWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<USizeBox> Size_ShiftKeycap;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UButton> Btn_ShiftToggle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UImage> Img_ShiftArrow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UTextBlock> Txt_ShiftKeycap;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UBorder> Border_TipsPill;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UTextBlock> Txt_BotTips;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UBorder> Border_ActionEchoPill;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UTextBlock> Txt_ActionEcho;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void RefreshDarkMode(bool bIsDarkMode, bool bCanInteract, bool bConfrontationFlipMode = false, bool bVisible = true);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void ShowActionEcho(const FText& EchoText, bool bIsWarning, float DurationSeconds = 2.4f);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void ClearActionEcho();

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void SetInspectTipActive(bool bShowInspectTip);

	UFUNCTION(BlueprintPure, Category = "Shift|UI|BottomDock")
	bool IsShiftButtonHovered() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnShiftToggleClicked();

	UFUNCTION()
	void OnShiftTogglePressed();

	UFUNCTION()
	void OnShiftToggleReleased();

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|BottomDock")
	void BP_OnShiftKeyModeChanged(bool bIsDarkMode, bool bCanInteract);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|BottomDock")
	void BP_OnActionEchoShown(const FText& EchoText, bool bIsWarning);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	FTimerHandle EchoClearTimerHandle;

	bool bLastDarkMode = false;
	bool bLastCanInteract = true;
	bool bLastConfrontationFlipMode = false;
	bool bShowingInspectTip = false;
	float ShiftKeyHoverAlpha = 0.0f;
	bool bLastShiftPressed = false;
	bool bMouseShiftCharging = false;
	bool bIgnoreNextShiftClick = false;
	double MouseShiftDownRealTime = 0.0;
	float ActiveChargeAlpha = 0.0f;
	float KeycapReboundRemaining = 0.0f;
	float ChargeTremorTime = 0.0f;
	int32 LastChargeLabelStage = -1;

	void ApplyStaticChromeAndTypography();
	void ApplyTipsCopy();
	void UpdateShiftKeyHoverVisuals();
};
