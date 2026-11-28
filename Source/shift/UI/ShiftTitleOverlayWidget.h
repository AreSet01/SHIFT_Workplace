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

// 3D 实时大厅开始界面覆盖层（纯 C++ 构树，中景透明直通 3D 办公室）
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
