#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "UI/ShiftCardWidget.h"
#include "ShiftHandTrayWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;

/**
 * V3 底部手牌托盘与右侧打卡票行动卡面板基类（对应 Content/Blueprint/UI/WBP_HandTray）：
 * - 按 CardInstanceId 通过 ActiveCardWidgets 差量复用 WBP_Card（不因翻面/刷新销毁重建保留卡）；
 * - 向上冒泡 OnCardHoverTargetChanged 通知 UShiftMainWidget 高亮对应同事铭牌；
 * - 管理右侧摸鱼/下班打卡票行动卡（支持 UI_EndCard_Hover / UI_EndCardSafe_Hover 悬停换图与平滑上浮）。
 * 严格单层 9-Slice + 零 FindWidget（全走 BindWidgetOptional）。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftHandTrayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 单张手牌控件蓝图类（指定 WBP_Card；为空时自动回退加载 /Game/Blueprint/UI/WBP_Card） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|HandTray")
	TSubclassOf<UShiftCardWidget> CardWidgetClass;

	// =========================================================================
	// 1. BindWidgetOptional（严格对齐 V3 WBP_HandTray 精简控件树）
	// =========================================================================

	/** 手牌水平容器（按手牌顺序承载差量复用的 UShiftCardWidget） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UHorizontalBox> Box_HandArea;

	/** 右侧打卡票可选尺寸盒（182x272，若绑定则承载平滑悬停上浮与巡视下沉偏移） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<USizeBox> Size_EndCard;

	/** 右侧摸鱼/下一阶段打卡票主按钮（直接承载 4 态 9-Slice 含 Hover 高光图） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UButton> Btn_EndPhase;

	/** 打卡票内容底板（Btn_EndPhase 承载 9-Slice 时设为透明以透出按钮 4 态） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UBorder> Border_EndCardBg;

	/** 打卡票顶带标签（摸鱼通道 / 推进班次 / 准点下班，12pt） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UTextBlock> Txt_EndPhaseHeader;

	/** 打卡票中央 96x96 像素图标（T_Icon_Slacking 奶茶 / T_Icon_ClockOut 绿箭头） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UImage> Img_EndPhaseIcon;

	/** 打卡票主标题（硬扛摸鱼 / 下一阶段，15pt） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UTextBlock> Txt_EndPhaseLabel;

	/** 打卡票副标题与快捷键提示（12pt） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UTextBlock> Txt_EndPhaseSub;

	// =========================================================================
	// 2. Delegates & Public API
	// =========================================================================

	/** 向上冒泡当前悬停/拖拽手牌瞄准的背锅同事 */
	FOnShiftCardHoverTargetChanged OnCardHoverTargetChanged;

	/** 巡视虚化态下点击手牌或打卡票时向上冒泡请求回正视角 */
	FOnShiftCardBlurredClicked OnBlurredCardClicked;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|HandTray")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|HandTray")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

	/** 场景巡视时同步淡化所有手牌与右侧打卡票（0 = 常态，1 = 16% 透明度轻透下沉） */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|HandTray")
	void SetInspectBlurAlpha(float InAlpha);

	/** [V3.6] 全局 SHIFT 翻面时对所有手牌施加从左到右 36ms 错峰波浪翻牌动效 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|HandTray")
	void TriggerWaveFlipRipple();

	UFUNCTION(BlueprintPure, Category = "Shift|UI|HandTray")
	bool IsAnyInteractiveControlHovered() const;

	UFUNCTION(BlueprintPure, Category = "Shift|UI|HandTray")
	EShiftColleagueId GetCurrentHoveredTargetColleague() const;

	UFUNCTION(BlueprintPure, Category = "Shift|UI|HandTray")
	UShiftCardWidget* FindCardWidgetByInstanceId(int32 InstanceId) const;

	UFUNCTION(BlueprintPure, Category = "Shift|UI|HandTray")
	UShiftCardWidget* FindCardWidgetByCardId(FName CardId) const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnEndPhaseClicked();

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|HandTray")
	void BP_OnEndPhaseCardRefreshed(bool bPhaseResolved, bool bIsFinalPhase, bool bCanInteract);

private:
	void EnsureCardWidgetClassResolved();
	void RefreshEndPhaseTicket(bool bPhaseResolved, bool bIsFinalPhase, bool bHandInteractive, int32 ExtraSlackBlame = 0);
	void UpdateEndCardAnimatedTransform();
	void HandleChildCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered);
	void HandleChildCardBlurredClicked();
	void ClearAllActiveCards();
	void SyncHandWidgetsNow(
		const UShiftGameSubsystem* Subsystem,
		bool bAnimateSingleDraw,
		bool bAnimateFullRedraw,
		bool bClearExistingNewBadges);
	void PlayDealAudioCue(bool bIsFullShuffle);

	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	/** 按 CardInstanceId 索引的存活手牌实例缓存，实现零闪烁差量复用 */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UShiftCardWidget>> ActiveCardWidgets;

	/** [V4.2] 上次在 HandReady 可见时的手牌槽位映射（用于计算留存牌平滑左移像素差） */
	TMap<int32, int32> PreviousSlotIndexByInstanceId;

	int32 LastObservedHandRefreshRevision = INDEX_NONE;
	EShiftFlowState LastObservedFlowState = EShiftFlowState::ModalPopup;
	bool bPendingFullShuffleSwap = false;
	float FullShuffleExitRemaining = 0.0f;
	bool bPendingOpeningDealWhenReady = false;

	bool bTriedResolveCardClass = false;
	float CurrentInspectBlurAlpha = 0.0f;
	float CurrentEndCardHoverAlpha = 0.0f;
};
