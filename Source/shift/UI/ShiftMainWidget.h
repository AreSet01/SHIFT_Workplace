#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "Engine/TimerHandle.h"
#include "ShiftMainWidget.generated.h"

class AShiftColleagueSpotActor;
class AShiftOfficeStageActor;
class UBorder;
class UDragDropOperation;
class UShiftBottomDockWidget;
class UShiftChoicePanelWidget;
class UShiftColleagueBadgeWidget;
class UShiftDesktopIMWidget;
class UShiftGameSubsystem;
class UShiftHandTrayWidget;
class UShiftModalOverlayWidget;
class UShiftSpeechBubbleWidget;
class UShiftStatusBarWidget;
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

	float CurrentInspectUIAlpha = 0.0f;
	int32 ActiveShakeStep = 0;
	int32 LastShownMismatchRevision = 0;
	FTimerHandle StageShakeTimerHandle;
	FTimerHandle MismatchClearTimerHandle;

	UFUNCTION()
	void HandleSubsystemStateChanged();

	UFUNCTION()
	void HandleSubsystemFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift);

	UFUNCTION()
	void HandleSubsystemFeedback(bool bShake, const FText& EchoText);

	UFUNCTION()
	void HandleSubsystemFeedbackCleared();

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

	void ShowMismatchPopup(const UShiftGameSubsystem* Subsystem);
	void HideMismatchPopup();

	void TriggerStageShake();
	void StepStageShake();
};
