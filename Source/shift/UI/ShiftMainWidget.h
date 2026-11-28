#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "Engine/TimerHandle.h"
#include "ShiftMainWidget.generated.h"

class AShiftColleagueSpotActor;
class AShiftOfficeStageActor;
class UBorder;
class UButton;
class UDragDropOperation;
class UHorizontalBox;
class UShiftBottomDockWidget;
class UShiftCardDragDropOp;
class UShiftCardWidget;
class UShiftChoicePanelWidget;
class UShiftColleagueBadgeWidget;
class UShiftCutInWidget;
class UShiftDailyDraftWidget;
class UShiftDesktopIMWidget;
class UShiftGameSubsystem;
class UShiftHandTrayWidget;
class UShiftModalOverlayWidget;
class UShiftMorningStoryWidget;
class UShiftSpeechBubbleWidget;
class UShiftStatusBarWidget;
class UShiftSystemOverlayWidget;
class UShiftTitleOverlayWidget;
class UShiftTutorialOverlayWidget;
class UShiftUIThemeDataAsset;
class UTextBlock;

/**
 * V3 全屏透明薄壳 HUD 协调器（对应 Content/Blueprint/UI/WBP_MainHUD）：
 * - 零 WidgetTree->FindWidget(...)，全部子控件走 BindWidgetOptional；
 * - 唯一订阅 UShiftGameSubsystem 委托并向所有子面板注入全局 DA_ShiftUITheme；
 * - 负责在座同事漫画气泡 / 桌面电脑职聊双通道路由、3D 锚点每帧投影同步与安全区 Clamp；
 * - 负责宽容双热区拖拽出牌、腹黑全屏暗角、受击微震与边缘巡视 UI 避让联动。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftMainWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 全局像素 UI 主题资产（为空时回退加载 DA_ShiftUITheme 或构造临时默认主题） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI")
	TObjectPtr<UShiftUIThemeDataAsset> ThemeAsset;

	/** 卡牌拖出至屏幕上方 0 ~ StageDropThresholdY（且高于手牌区）时进入“打出状态”，此时才会显现红框取消区 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|DragDrop", meta = (ClampMin = "0.35", ClampMax = "0.80"))
	float StageDropThresholdY = 0.66f;

	/** [V3.2] 独立不匹配反问漫画气泡自动停留时长（秒） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Feedback", meta = (ClampMin = "1.5", ClampMax = "15.0"))
	float MismatchPopupDuration = 5.5f;

	// --- 固定布局层槽位 ---
	/** 全屏透明拖拽捕获层（拖牌期间置 Visible 以全程追踪指针是否越过打出阈值） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DragDrop")
	TObjectPtr<UBorder> Border_DragDropCatcher;

	/** 空白处独立标红取消出牌区（仅卡牌拖出进入打出状态后显现，拖入松手取消出牌并归位） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DragDrop")
	TObjectPtr<UBorder> Border_DragCancelZone;

	/** 标红取消出牌区提示文案 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DragDrop")
	TObjectPtr<UTextBlock> Txt_DragCancelLabel;

	/** [V3.2] 独立拆出的不匹配生气反问漫画呼出框（居中悬浮于白板下方，默认 Collapsed） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Feedback")
	TObjectPtr<UBorder> Border_MismatchPopup;

	/** [V3.2] 独立不匹配反问正文（15pt 醒目像素字） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Feedback")
	TObjectPtr<UTextBlock> Txt_MismatchPopup;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout")
	TObjectPtr<UBorder> Border_DarkModeFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout")
	TObjectPtr<UShiftStatusBarWidget> Panel_StatusBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout")
	TObjectPtr<UShiftChoicePanelWidget> Panel_ChoiceDeck;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout")
	TObjectPtr<UShiftHandTrayWidget> Panel_HandTray;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout")
	TObjectPtr<UShiftBottomDockWidget> Panel_BottomDock;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout")
	TObjectPtr<UShiftModalOverlayWidget> Panel_ModalOverlay;

	/** 每日下班 3 选 1 锦囊弹窗（未在蓝图绑定时由 C++ 自动创建并挂入根画布） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout")
	TObjectPtr<UShiftDailyDraftWidget> Panel_DailyDraft;

	/** [V3.6] 顶层轻量漫画爆发特效层（WBP_ShiftCutIn，ZOrder=40，HitTestInvisible） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout")
	TObjectPtr<UShiftCutInWidget> Panel_CutIn;

	// --- 3D 投影锚定层槽位（挂在主 CanvasPanel 内，NativeTick 动态对齐 3D 坐标） ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored")
	TObjectPtr<UShiftColleagueBadgeWidget> Badge_Li;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored")
	TObjectPtr<UShiftColleagueBadgeWidget> Badge_Zhang;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored")
	TObjectPtr<UShiftColleagueBadgeWidget> Badge_Chen;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored")
	TObjectPtr<UShiftSpeechBubbleWidget> Panel_SpeechBubble;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored")
	TObjectPtr<UShiftDesktopIMWidget> Panel_DesktopIM;

	/** 从 UShiftGameSubsystem 拉取最新状态并刷新所有子面板与双通道对话 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI")
	void RefreshAllUI();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	virtual bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI")
	void BP_OnDropZoneHoverChanged(bool bIsHovered);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI")
	void BP_OnFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI")
	void BP_OnFeedbackTriggered(bool bShake, const FText& EchoText);

private:
	UPROPERTY(Transient)
	TObjectPtr<UShiftUIThemeDataAsset> RuntimeTheme;

	TWeakObjectPtr<AShiftOfficeStageActor> CachedStageActor;
	TMap<EShiftColleagueId, TWeakObjectPtr<AShiftColleagueSpotActor>> CachedColleagueSpots;
	float ActorRescanCooldown = 0.0f;

	EShiftColleagueId ActiveBubbleSpeakerId = EShiftColleagueId::None;
	bool bActiveBubbleTailLeft = true;
	bool bLogicalSpeechBubbleVisible = false;
	bool bLogicalDesktopIMVisible = false;
	bool bLogicalChoiceDeckVisible = false;
	bool bLogicalMismatchVisible = false;

	bool bIsDropZoneHovered = false;
	bool bIsCancelZoneHovered = false;
	bool bDragOverlayActive = false;
	bool bDragPlayArmed = false;
	EShiftColleagueId HoveredCardTargetColleague = EShiftColleagueId::None;
	EShiftColleagueId DraggedCardTargetColleague = EShiftColleagueId::None;

	// [V5] 拖拽操作手感：弹性倾斜、像素虚线瞄准线、空中 SHIFT 翻面与松手甩拍/弹回飞行
	TWeakObjectPtr<UShiftCardDragDropOp> ActiveCardDragOp;
	FVector2D LastDragLocalPos = FVector2D::ZeroVector;
	FVector2D SmoothedDragVelocity = FVector2D::ZeroVector;
	double LastDragSampleRealTime = -1.0;
	float CurrentDragTiltDeg = 0.0f;
	float DragAerialFlipRemaining = 0.0f;
	bool bHasLastDragPos = false;
	bool bWasShiftDownDuringDrag = false;
	bool bDraggedCardIsDark = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> PrimaryAimDots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> BlameAimDots;

	UPROPERTY(Transient)
	TObjectPtr<UShiftCardWidget> FlyingSlamCardWidget;

	TWeakObjectPtr<UShiftCardWidget> BounceReturnSourceCard;
	bool bFlyingSlamActive = false;
	bool bFlyingSlamIsBounce = false;
	float FlyingSlamElapsed = 0.0f;
	float FlyingSlamDuration = 0.14f;
	float FlyingSlamStartAngle = 0.0f;
	FVector2D FlyingSlamStartPos = FVector2D::ZeroVector;
	FVector2D FlyingSlamImpactPos = FVector2D::ZeroVector;
	FVector2D FlyingSlamHomePos = FVector2D::ZeroVector;

	float CurrentInspectUIAlpha = 0.0f;
	int32 ActiveShakeStep = 0;
	EShiftFeedbackCue ActiveShakeCue = EShiftFeedbackCue::None;
	float ActiveShakeScaleMult = 1.0f;
	float UIHitstopRemaining = 0.0f;
	bool bWasShiftChargingForAudio = false;
	bool bChargeHumPlayedThisHold = false;
	int32 LastShownMismatchRevision = 0;
	FTimerHandle StageShakeTimerHandle;
	FTimerHandle MismatchClearTimerHandle;
	FTimerHandle BackfireWobbleTimerHandle;

	// [V3.6] 对话/结算气泡弹出弹性缩放动画
	TWeakObjectPtr<UWidget> PopAnimWidget;
	float PopAnimElapsed = 0.0f;
	float PopAnimDuration = 0.0f;
	float PopAnimStartScale = 0.90f;
	float PopAnimPeakScale = 1.04f;

	// [V4] 二段回复发送过渡动效（远程模拟发短信飞入左窗；在座将话语飞向同事气泡并触发立牌弹跳）
	UPROPERTY(Transient)
	TObjectPtr<UBorder> FlyingReplyBubble;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FlyingReplyText;

	EShiftFlowState LastObservedFlowState = EShiftFlowState::HandReady;
	bool bAudioStateInitialized = false;
	EShiftModalType LastAudioModalType = EShiftModalType::None;
	FName LastNotifiedIMEventId;
	bool bFlyingReplyActive = false;
	bool bFlyingReplyTargetIsIM = false;
	EShiftColleagueId FlyingReplyTargetColleague = EShiftColleagueId::None;
	float FlyingReplyElapsed = 0.0f;
	float FlyingReplyDuration = 0.28f;
	FVector2D FlyingReplyStartPos = FVector2D::ZeroVector;
	FVector2D FlyingReplyEndPos = FVector2D::ZeroVector;

	// --- 每日锦囊 3 选 1 兜底实例、开始标题层、系统设置/手册/暂停层、右上角菜单键与左上角锦囊栏 ---
	UPROPERTY(Transient)
	TObjectPtr<UShiftDailyDraftWidget> RuntimeDailyDraftWidget;

	UPROPERTY(Transient)
	TObjectPtr<UShiftTitleOverlayWidget> RuntimeTitleOverlayWidget;

	UPROPERTY(Transient)
	TObjectPtr<UShiftMorningStoryWidget> RuntimeMorningStoryWidget;

	UPROPERTY(Transient)
	TObjectPtr<UShiftSystemOverlayWidget> RuntimeSystemOverlayWidget;

	UPROPERTY(Transient)
	TObjectPtr<UShiftTutorialOverlayWidget> RuntimeTutorialOverlayWidget;

	int32 LastMorningBounceDayIndex = INDEX_NONE;
	int32 LastMorningBounceLineIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_TopMenuToggle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_TopMenuLabel;

	bool bLogicalTopMenuVisible = false;

	// [V5] 右上角「职场顺风」连准火焰徽章（Combo >= 2 浮现，带弹性跳动与 3 连奖励金光反馈）
	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_ComboBadge;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ComboBadge;

	int32 LastDisplayedComboCount = 0;
	int32 LastObservedComboRewardRevision = 0;
	float ComboBadgePopRemaining = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ActivePerksBarContainer;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> ActivePerksRow;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> ActiveDebuffsRow;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ActivePerkTooltipBorder;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_PerkTooltipTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_PerkTooltipStatus;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_PerkTooltipDesc;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_PerkTooltipFlavor;

	struct FActivePerkBadgeEntry
	{
		TWeakObjectPtr<UBorder> BadgeBorder;
		FName PerkId;
	};
	struct FActiveDebuffBadgeEntry
	{
		TWeakObjectPtr<UBorder> BadgeBorder;
		EShiftColleagueId SourceColleague = EShiftColleagueId::None;
		EShiftColleagueDebuffType DebuffType = EShiftColleagueDebuffType::None;
	};
	TArray<FActivePerkBadgeEntry> ActivePerkBadgeEntries;
	TArray<FActiveDebuffBadgeEntry> ActiveDebuffBadgeEntries;
	FName HoveredActivePerkId;
	EShiftColleagueDebuffType HoveredActiveDebuffType = EShiftColleagueDebuffType::None;
	bool bLogicalActivePerksVisible = false;

	UFUNCTION()
	void HandleSubsystemStateChanged();

	UFUNCTION()
	void HandleSubsystemFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift);

	UFUNCTION()
	void HandleSubsystemFeedback(bool bShake, const FText& EchoText);

	UFUNCTION()
	void HandleSubsystemFeedbackCue(const FShiftFeedbackCueData& CueData);

	UFUNCTION()
	void HandleSubsystemFeedbackCleared();

	UFUNCTION()
	void HandleSubsystemPauseStateChanged(bool bIsPaused);

	UFUNCTION()
	void HandleSubsystemSettingsChanged();

	UFUNCTION()
	void HandleSubsystemTutorialNudge(const FText& NudgeText);

	UFUNCTION()
	void OnTopMenuToggleClicked();

	void HandleTitleOpenManual();
	void HandleTitleOpenSettings();

	void HandleCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered);
	void RequestResetLookAround();

	void ResolveAndInjectTheme();
	void CacheSceneStageActors(bool bForceRescan = false);
	AShiftColleagueSpotActor* FindColleagueSpot(EShiftColleagueId ColleagueId) const;
	UShiftGameSubsystem* GetShiftSubsystem() const;

	void RefreshDialogueChannel(const UShiftGameSubsystem* Subsystem);
	void RefreshAllColleagueBadges(const UShiftGameSubsystem* Subsystem);
	void RefreshDarkModeChrome(const UShiftGameSubsystem* Subsystem);
	void UpdateWorldProjectedWidgets();
	void ApplyInspectUIVisuals();

	EShiftColleagueId GetActiveTargetedColleague() const
	{
		return DraggedCardTargetColleague != EShiftColleagueId::None
			? DraggedCardTargetColleague
			: HoveredCardTargetColleague;
	}
	bool HasPointerReachedPlayArmThreshold(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent) const;
	bool IsPointerInCancelZone(const FDragDropEvent& InDragDropEvent) const;
	bool IsPointerInPlayDropZone(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent) const;
	void SetDragOverlayActive(bool bActive, bool bForceSync = false);
	void SetDragPlayArmed(bool bArmed, bool bForceSync = false);
	void SetCancelZoneHighlight(bool bIsHovered, bool bForceSync = false);
	void SetActiveDropHighlight(bool bIsHovered, bool bForceSync = false);

	void EnsureDragAimLinesCreated();
	void HideAllDragAimDots();
	void UpdateActiveDragTactileFeedback(float InDeltaTime);
	void TryAerialFlipDraggedCard();
	FVector2D ResolveActiveDialogueCenterLocalPos() const;
	void StartCardSlamFlight(
		TSubclassOf<UShiftCardWidget> CardClass,
		const FShiftHandCardInstance& Instance,
		const FShiftCardDefinition& CardDef,
		bool bCanPlay,
		bool bRelevant,
		const FVector2D& DropPos,
		const FVector2D& ImpactPos,
		const FVector2D& HomePos,
		float StartAngleDeg,
		bool bIsBounceBack,
		UShiftCardWidget* SourceToRevealOnLand);
	void UpdateCardSlamFlightAnim(float InDeltaTime);
	void StopCardSlamFlightImmediate();

	void ShowMismatchPopup(const UShiftGameSubsystem* Subsystem);
	void HideMismatchPopup();

	void TriggerStageShake(EShiftFeedbackCue ShakeCue = EShiftFeedbackCue::ConfrontationShift, float ScaleMult = 1.0f);
	void UpdateShiftChargeFeedback(const UShiftGameSubsystem* Subsystem, float InDeltaTime);
	void StepStageShake();
	void TriggerBackfireWobble();
	void TriggerWidgetPop(UWidget* TargetWidget, float StartScale = 0.90f, float PeakScale = 1.04f, float Duration = 0.18f);
	void UpdateWidgetPopAnim(float InDeltaTime);

	void EnsureFlyingReplyBubbleCreated();
	void StartFlyingReplyTransition(const UShiftGameSubsystem* Subsystem);
	void UpdateFlyingReplyAnim(float InDeltaTime);
	void RevealDeliveredPlayerReply();
	void StopFlyingReplyImmediate(bool bRevealPending);

	UShiftDailyDraftWidget* EnsureDailyDraftWidgetCreated();
	UShiftTitleOverlayWidget* EnsureTitleOverlayWidgetCreated();
	UShiftMorningStoryWidget* EnsureMorningStoryWidgetCreated();
	UShiftSystemOverlayWidget* EnsureSystemOverlayWidgetCreated();
	UShiftTutorialOverlayWidget* EnsureTutorialOverlayWidgetCreated();
	void UpdateTutorialOverlay(float InDeltaTime);
	void EnsureTopMenuButtonCreated();
	void RefreshTopMenuButtonChrome(bool bDarkMode);
	void EnsureComboBadgeCreated();
	void RefreshComboBadge(const UShiftGameSubsystem* Subsystem);
	void UpdateComboBadgeAnim(float InDeltaTime);
	void EnsureActivePerksHudCreated();
	void RefreshActivePerksBar(const UShiftGameSubsystem* Subsystem);
	void UpdateActivePerkTooltipHover();
	bool IsAnyActivePerkBadgeHovered() const;
};
