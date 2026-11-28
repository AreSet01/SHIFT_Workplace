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

/**
 * V3 底部控制坞面板基类（对应 Content/Blueprint/UI/WBP_BottomDock）：
 * 封装左下角 PBT 机械 SHIFT 键帽、底部轻量化操作提示胶囊与 ActionEcho 自动消退回显胶囊。
 * 严格单层 9-Slice + 零 FindWidget（全走 BindWidgetOptional）。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftBottomDockWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// =========================================================================
	// 1. BindWidgetOptional（严格对齐 V3 WBP_BottomDock 精简控件树）
	// =========================================================================

	/** 左下角机械 SHIFT 键帽尺寸容器（216x54） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<USizeBox> Size_ShiftKeycap;

	/** 机械 SHIFT 键帽按钮（直接承载 T_UI_KeycapNormal / T_UI_KeycapDark 9-Slice） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UButton> Btn_ShiftToggle;

	/** 键帽内嵌 16x16 像素上箭头图标（T_Icon_ShiftArrow） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UImage> Img_ShiftArrow;

	/** 键帽标签文字（SHIFT 变脸 / SHIFT 腹黑中，12pt） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UTextBlock> Txt_ShiftKeycap;

	/** 底部操作提示胶囊容器 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UBorder> Border_TipsPill;

	/** 底部操作提示文字（9pt） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UTextBlock> Txt_BotTips;

	/** 右下角操作回显胶囊容器（默认 Collapsed） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UBorder> Border_ActionEchoPill;

	/** 操作回显正文（12pt） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BottomDock")
	TObjectPtr<UTextBlock> Txt_ActionEcho;

	// =========================================================================
	// 2. Public API
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void RefreshDarkMode(bool bIsDarkMode, bool bCanInteract, bool bConfrontationFlipMode = false, bool bVisible = true);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void ShowActionEcho(const FText& EchoText, bool bIsWarning, float DurationSeconds = 2.4f);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|BottomDock")
	void ClearActionEcho();

	/** 切换底部提示胶囊为场景巡视回正提示或常态操作提示 */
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
