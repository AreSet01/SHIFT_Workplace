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

/**
 * 单帧聚光灯与 HR 培新指引卡布局快照（由 UShiftMainWidget 计算并喂入）：
 * 支持主操作亮窗 + 可选辅助阅读亮窗（让对话气泡/职聊窗/怨念条同步保持 100% 清晰可读）。
 */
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

	/** 若 > 0，HR 指引卡优先避让该 Y 线以下的底部手牌控制台区（仅在上方无零重叠空位时才回落） */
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

/**
 * 周一前 3 阶段「HR 姐姐入职培新」纯 C++ 像素聚光灯覆盖层（ZOrder = 42，位于局内暂停菜单 45 之下）：
 * - 基于 16 块扫描线分解 UBorder 精确挖出 1~2 个无接缝矩形亮窗，无需自定义材质；
 * - 主亮窗附带呼吸黄铜/绯红像素高亮框与上下跳动像素箭头（复用 Icon_CursorDown）；
 * - 旁侧悬浮 HR 姐姐双表情（Spr_HR ↔ Spr_HR_Angry）指引卡，自动避让亮窗且内建 [跳过培新] 按钮；
 * - 拖拽手牌时整层自动切换 HitTestInvisible 并轻淡化指引卡，零阻碍 Drag & Drop 落手手感；
 * - 周一首次进入 DailyDraft（下班锦囊三选一）时，改为顶部无压暗非阻塞轻提示横幅。
 */
UCLASS(Blueprintable)
class SHIFT_API UShiftTutorialOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Tutorial")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	/** 每帧同步聚光灯亮窗、指引卡避让定位与文案样式 */
	void SyncSpotlightLayout(const FShiftTutorialSpotlightLayout& InLayout, float InDeltaTime);

	/** 立即隐藏全部聚光灯与横幅 */
	void HideOverlay();

	/** 触发 HR 破防吐槽提醒（卡片微震 + 醒目绯红提示条 + 临时切换 Spr_HR_Angry） */
	void TriggerNudgeFeedback(const FText& NudgeText);

	/** 清除残留吐槽提示 */
	void ClearNudgeFeedback();

	/** 当前鼠标是否悬停在引导卡/按钮上（供边缘环顾阻止逻辑参考） */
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

	// --- HR 姐姐聚光指引卡 ---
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

	// --- 周一首次 DailyDraft 顶部无压暗轻提示横幅 ---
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
