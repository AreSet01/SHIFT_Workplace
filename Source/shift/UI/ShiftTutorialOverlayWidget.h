#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftTutorialOverlayWidget.generated.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;

struct FShiftTutorialSpotlightLayout
{
	bool bShowSpotlight = false;
	bool bShowDailyDraftBanner = false;
	bool bTopTipIsSoftTarget = false;
	bool bIsCognitiveBeat = false;
	bool bPassThroughAllInput = false;
	bool bUseAngryHR = false;
	bool bIsDraggingCardNow = false;
	bool bShowFocusArrow = true;

	FVector2D ViewportSize = FVector2D(1280.0, 720.0);

	// >0 时指引卡优先避让此 Y 线以下的底部手牌区
	double PreferredCardMaxBottomY = 0.0;

	bool bHasPrimaryHole = false;
	FVector2D PrimaryMin = FVector2D::ZeroVector;
	FVector2D PrimaryMax = FVector2D::ZeroVector;

	bool bHasSecondaryHole = false;
	FVector2D SecondaryMin = FVector2D::ZeroVector;
	FVector2D SecondaryMax = FVector2D::ZeroVector;

	EShiftTutorialStep Step = EShiftTutorialStep::None;
	FString StepPillText;
	FString TitleText;
	FString BodyText;
	FString ActionHintText;
	FString TopTipTitle;
	FString TopTipBody;
};

// 新手引导聚光灯覆盖层（ZOrder=42；用 16 块扫描线 UBorder 挖洞，拖拽时自动穿透输入）
UCLASS(Blueprintable)
class SHIFT_API UShiftTutorialOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Tutorial")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	void SyncSpotlightLayout(const FShiftTutorialSpotlightLayout& InLayout, float InDeltaTime);

	void HideOverlay();

	void TriggerNudgeFeedback(const FText& NudgeText);

	void ClearNudgeFeedback();

	bool IsPointerHoveringTutorialControls() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION()
	void OnCognitiveContinueClicked();

	UFUNCTION()
	void OnSkipTutorialClicked();

	UFUNCTION()
	void OnDraftTipDismissClicked();

private:
	static constexpr int32 ScrimPoolCount = 16;

	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> ScrimPanels;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_CognitiveContinue;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_PrimaryHighlight;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_SecondaryHighlight;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Img_FocusArrow;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_MentorCard;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_HRAvatarFrame;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Img_HRAvatar;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_StepPill;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_StepPill;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_HRRole;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_SkipTutorial;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_SkipTutorial;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_Title;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_Body;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_NudgeBanner;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_NudgeText;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_ActionHint;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ActionHint;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_DraftTipBanner;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Img_DraftHRAvatar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_DraftTipTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_DraftTipBody;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_DraftDismiss;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_DraftDismiss;

	bool bTreeBuilt = false;
	EShiftTutorialStep LastRenderedStep = EShiftTutorialStep::None;
	bool bLastRenderedAngry = false;
	bool bCardPosInitialized = false;
	FVector2D CurrentCardPos = FVector2D::ZeroVector;
	float PulseClock = 0.0f;
	float NudgeRemainingTime = 0.0f;
	float NudgeShakeRemaining = 0.0f;
	FString ActiveNudgeString;

	void EnsureWidgetTreeBuilt();
	void ApplyStaticTheme();
	void RebuildScrimCutouts(
		const FVector2D& ViewportSize,
		bool bHasPrimary,
		const FVector2D& PrimaryMin,
		const FVector2D& PrimaryMax,
		bool bHasSecondary,
		const FVector2D& SecondaryMin,
		const FVector2D& SecondaryMax,
		ESlateVisibility ScrimVisibility);
	void UpdateHighlightFrames(const FShiftTutorialSpotlightLayout& Layout);
	void UpdateMentorCardStyleAndCopy(const FShiftTutorialSpotlightLayout& Layout);
	void UpdateMentorCardPlacement(const FShiftTutorialSpotlightLayout& Layout, float InDeltaTime);
	void UpdateDraftTipBanner(const FShiftTutorialSpotlightLayout& Layout);

	UShiftGameSubsystem* GetShiftSubsystem() const;
};
