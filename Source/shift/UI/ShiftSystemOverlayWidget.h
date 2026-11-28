#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShiftSystemOverlayWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UScrollBox;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;
class UVerticalBox;

UENUM(BlueprintType)
enum class EShiftSystemOverlayMode : uint8
{
	None = 0,
	Manual,
	Settings,
	Pause
};

/**
 * 像素风系统模态面板集合（由标题界面与局内暂停共用，ZOrder = 45）：
 * - Manual（职场手册 / 甩锅秘籍）：4 条带语义像素图标的精简上手指南；
 * - Settings（工位配置 / 摸鱼参数）：显示模式、分辨率、鼠标锁定工位、边缘转头容错、办公室音量、帧率上限；
 * - Pause（局内暂停菜单）：继续上班 / 工位配置 / 职场手册 / 重开本周 / 返回大厅。
 * 纯 C++ 自动构树，复用 DA_ShiftUITheme 全部 9-Slice 与图标资产。
 */
UCLASS(Blueprintable)
class SHIFT_API UShiftSystemOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|System")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|System")
	void OpenManual(bool bReturnToPauseWhenClosed = false);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|System")
	void OpenSettings(bool bReturnToPauseWhenClosed = false);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|System")
	void OpenPauseMenu();

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|System")
	void CloseOverlay();

	UFUNCTION(BlueprintPure, Category = "Shift|UI|System")
	EShiftSystemOverlayMode GetCurrentMode() const { return CurrentMode; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|System")
	bool IsOverlayOpen() const { return CurrentMode != EShiftSystemOverlayMode::None; }

	/** 当外部变脸态或配置更新时同步刷新当前打开的面板 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|System")
	void RefreshActiveOverlay();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UFUNCTION()
	void OnPrimaryCloseClicked();

	// --- Settings 控件回调 ---
	UFUNCTION()
	void OnToggleLanguageClicked();

	UFUNCTION()
	void OnCycleWindowModeClicked();

	UFUNCTION()
	void OnCycleResolutionClicked();

	UFUNCTION()
	void OnToggleMouseLockClicked();

	UFUNCTION()
	void OnCycleEdgeDelayClicked();

	UFUNCTION()
	void OnVolumeDownClicked();

	UFUNCTION()
	void OnVolumeUpClicked();

	UFUNCTION()
	void OnCycleFrameRateClicked();

	UFUNCTION()
	void OnToggleOnboardingClicked();

	UFUNCTION()
	void OnToggleMorningStoryClicked();

	// --- Pause 控件回调 ---
	UFUNCTION()
	void OnPauseResumeClicked();

	UFUNCTION()
	void OnPauseSettingsClicked();

	UFUNCTION()
	void OnPauseManualClicked();

	UFUNCTION()
	void OnPauseRestartClicked();

	UFUNCTION()
	void OnPauseReturnTitleClicked();

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_Backdrop;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> Size_ModalBox;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_ModalFrame;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_Header;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_HeaderTitle;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_Divider;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> Size_BodyScrollWrap;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> Scroll_BodyContent;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Box_BodyContent;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_CloseFooter;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_CloseFooterLabel;

	// Settings 动态值控件指针（随每次构建更新）
	TWeakObjectPtr<UTextBlock> Txt_ValLanguage;
	TWeakObjectPtr<UTextBlock> Txt_ValWindowMode;
	TWeakObjectPtr<UTextBlock> Txt_ValResolution;
	TWeakObjectPtr<UTextBlock> Txt_ValMouseLock;
	TWeakObjectPtr<UTextBlock> Txt_ValEdgeDelay;
	TWeakObjectPtr<UTextBlock> Txt_ValVolumePct;
	TWeakObjectPtr<UHorizontalBox> Box_VolumePips;
	TWeakObjectPtr<UTextBlock> Txt_ValFrameRate;
	TWeakObjectPtr<UTextBlock> Txt_ValOnboarding;
	TWeakObjectPtr<UTextBlock> Txt_ValMorningStory;

	EShiftSystemOverlayMode CurrentMode = EShiftSystemOverlayMode::None;
	bool bReturnToPauseOnClose = false;
	bool bTreeBuilt = false;
	bool bLastBuiltEnglish = false;

	void EnsureWidgetTreeBuilt();
	void RebuildContentForCurrentMode();
	void BuildManualContent(bool bDarkTheme);
	void BuildSettingsContent(bool bDarkTheme);
	void BuildPauseContent(bool bDarkTheme);
	void RefreshSettingsValueLabels();

	UButton* CreateStyledActionButton(
		const FString& Label,
		bool bPrimaryBrass,
		bool bDangerCrimson,
		float MinWidth,
		float Height);

	UShiftGameSubsystem* GetShiftSubsystem() const;
	bool IsDarkThemeActive() const;
};
