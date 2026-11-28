#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShiftTitleOverlayWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE(FOnShiftTitleOverlayAction);

/**
 * 无缝 3D 实时大厅开始界面覆盖层（对应 EShiftFlowState::TitleScreen）：
 * - 上方展示 Aseprite 手绘双面像素 Logo（《我爱上班》 <-> 《谁爱上谁上！》），按 SHIFT 实时翻面弹跳；
 * - 中央留白直通 3D 实景办公室、白板实时标语与三位在座同事，切换 SHIFT 同步点燃全室暗红紫光；
 * - 下方聚合主角双面头像 + 可点机械 SHIFT 键帽 + 4 个双面吐槽功能键（打卡上班 / 职场手册 / 工位配置 / 提桶跑路）；
 * - 纯 C++ 自动构树，零蓝图连线依赖，在 PIE 与打包版本即插即用。
 */
UCLASS(Blueprintable)
class SHIFT_API UShiftTitleOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnShiftTitleOverlayAction OnOpenManualRequested;
	FOnShiftTitleOverlayAction OnOpenSettingsRequested;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Title")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Title")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

	/** 播放 SHIFT 双面变脸 Logo 弹跳与头像翻转反馈 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Title")
	void TriggerModeFlipPop(bool bIsDarkMode);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnStartClicked();

	UFUNCTION()
	void OnManualClicked();

	UFUNCTION()
	void OnSettingsClicked();

	UFUNCTION()
	void OnQuitClicked();

	UFUNCTION()
	void OnShiftKeycapClicked();

	UFUNCTION()
	void OnLanguageToggleClicked();

private:
	struct FAnimButtonEntry
	{
		TWeakObjectPtr<UButton> Button;
		float HoverAlpha = 0.0f;
		bool bLastPressed = false;
		float LiftPx = 4.0f;
		float ScaleBoost = 0.045f;
	};

	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_TopVignette;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_BottomVignette;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Img_TitleLogo;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_LogoFallbackBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_LogoFallbackTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_LogoFallbackSub;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_ShiftStrip;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_AvatarFrame;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Img_ProtagonistAvatar;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_SpeechTag;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ProtagonistMood;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_ShiftKeycap;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ShiftKeycapLabel;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_StartGame;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_StartGameLabel;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_Manual;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ManualLabel;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_Settings;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_SettingsLabel;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_Quit;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_QuitLabel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_FooterCredit;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_LanguageToggle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_LanguageToggleLabel;

	TArray<FAnimButtonEntry> AnimatedButtons;
	bool bTreeBuilt = false;
	bool bLastRenderedDarkMode = false;
	bool bHasRenderedMode = false;

	float LogoPopElapsed = 0.0f;
	float LogoPopDuration = 0.0f;
	bool bLogoPopDark = false;
	float IdleClock = 0.0f;

	void EnsureWidgetTreeBuilt();
	void ApplyDualModeVisuals(bool bIsDarkMode);
	UShiftGameSubsystem* GetShiftSubsystem() const;
};
