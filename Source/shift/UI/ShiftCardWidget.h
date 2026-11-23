#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftCardWidget.generated.h"

class UBorder;
class UDragDropOperation;
class UHorizontalBox;
class UImage;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;

/** 手牌悬停或拖拽时广播当前瞄准的背锅同事（供随身铭牌同步高亮 [背锅目标]） */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnShiftCardHoverTargetChanged, EShiftColleagueId /*TargetColleague*/, bool /*bIsHovered*/);

/** 当手牌处于巡视虚化态被点击时通知上层回正工位视角 */
DECLARE_MULTICAST_DELEGATE(FOnShiftCardBlurredClicked);

/**
 * V3 单张手牌像素聊天气泡控件基类（对应 Content/Blueprint/UI/WBP_Card）：
 * - 严格单层 9-Slice 容器 + 零 FindWidget（全走 BindWidgetOptional）；
 * - 统一通过 InitTheme(Theme) 获取贴图与 Zpix 像素字体；
 * - 支持按 CardInstanceId 原地差量复用并触发 BP_OnCardFlipped；
 * - 支持左键起拖生成 UShiftCardDragDropOp + 跟随虚影克隆、右键/双击单张翻面、平滑悬停上浮与像素指针动画。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// =========================================================================
	// 1. BindWidgetOptional（严格对齐 V3 WBP_Card 精简单层控件树）
	// =========================================================================

	/** 顶部金色像素悬停指示箭头（T_Icon_CursorDown 28x24，常态 Collapsed） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UImage> Img_HoverArrow;

	/** 单层 9-Slice 卡面主容器（承载 T_UI_CardFront / _Hover / T_UI_CardBack / _Hover） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_CardFace;

	/** 顶部深色标题带文本 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_CardTitle;

	/** 切题适配胶囊底板（专精翠绿 / 通用灰蓝 / 不切题警戒红） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_FitChip;

	/** 切题适配短标文本 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_FitTag;

	/** 单层 9-Slice 漫画对白气泡容器（承载 T_UI_BubbleLight / T_UI_BubbleDark） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_Bubble;

	/** 牌面聊天气泡台词正文 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_Quote;

	/** 气泡内动态彩色数值胶囊条（KPI / 精力 / 黑锅 / 目标同事锅） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UHorizontalBox> Box_EffectChips;

	/** 底部栏固定高度容器（48px，容纳态度胶囊、目标警告与 48px 头像相框） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<USizeBox> Size_CardFooter;

	/** 左下角态度标签胶囊（表·海蓝 / 里·绯红） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_SideChip;

	/** 态度标签文本（认怂 / 甩锅 或 CardType） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_SideTag;

	/** 目标同事离场警告文本（仅目标离场或无胶囊容器时展示） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_TargetWarning;

	/** 右下角单层 9-Slice 角色相框（承载 T_UI_PortraitBox_Normal / Dark） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_AvatarFrame;

	/** 右下角 32x32 清晰像素头像（甩锅目标头像或玩家表/里头像） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UImage> Img_CardAvatar;

	// =========================================================================
	// 2. Delegates & Public API
	// =========================================================================

	/** 悬停或起拖时广播当前牌面瞄准的背锅同事 */
	FOnShiftCardHoverTargetChanged OnCardHoverTargetChanged;

	/** 巡视虚化态下被点击时通知上层回正视角 */
	FOnShiftCardBlurredClicked OnBlurredCardClicked;

	/** 注入全局像素主题资产（负责贴图与 Zpix 字体） */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void InitTheme(const UShiftUIThemeDataAsset* InTheme);

	/**
	 * 初始化或原地差量刷新卡牌显示：
	 * 若 bHasInitializedOnce 且翻转态发生变化，自动触发翻面流光动效与 BP_OnCardFlipped。
	 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void SetupCardView(
		int32 InHandIndex,
		int32 InTotalHandCount,
		const FShiftHandCardInstance& InInstance,
		const FShiftCardDefinition& InDef,
		bool bInCanPlay,
		bool bInIsRelevant,
		bool bInIsDragVisual = false);

	/** 拖拽取消或失败时恢复原槽位透明度、姿态与边框 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void RestoreFromDrag();

	/** 场景巡视时设置单张卡牌的轻透虚化程度（0 = 清晰可交互，1 = 16% 透明度柔和下沉） */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void SetInspectBlurAlpha(float InAlpha);

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	EShiftColleagueId GetTargetColleagueId() const { return ActiveTargetColleagueId; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	int32 GetHandIndex() const { return HandIndex; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	int32 GetCardInstanceId() const { return CardInstanceId; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	bool IsCardFlipped() const { return bIsFlipped; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	bool IsCardHovered() const { return bIsCardHovered; }

protected:
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** 蓝图样式刷新钩子（每次 SetupCardView 完成后触发） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Card")
	void BP_OnCardRefreshed(bool bIsBackSide, bool bIsPlayable, bool bIsRelevant);

	/** 蓝图翻面动效钩子（仅原地复用时正反面发生变化触发） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Card")
	void BP_OnCardFlipped(bool bNewIsBackSide);

private:
	void RefreshCardFrameVisuals(bool bShowHoverVisual);
	void RefreshCardAvatarVisual();
	void RefreshHoverArrowAsset();
	void RebuildEffectChipPills(const FShiftCardSide& Side, const FString& TargetShortName);
	void ApplyHoverVisuals(bool bShowHoverVisual);
	void UpdateAnimatedTransformAndTint();
	void SetTargetHighlightActive(bool bActive);
	void ApplyCardTypography();

	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	int32 HandIndex = INDEX_NONE;
	int32 TotalHandCount = 1;
	int32 CardInstanceId = 0;
	FName CachedCardId = NAME_None;

	bool bHasInitializedOnce = false;
	bool bIsFlipped = false;
	bool bCanPlay = true;
	bool bCardRelevant = true;
	bool bIsDragVisual = false;
	bool bIsCardHovered = false;
	bool bIsDraggingCard = false;
	bool bTargetHighlightActive = false;

	EShiftColleagueId ActiveTargetColleagueId = EShiftColleagueId::None;

	// 数值胶囊缓存（避免未翻面邻牌在手牌刷新时重复销毁/创建胶囊控件）
	bool bEffectChipsBuilt = false;
	FName CachedChipsCardId = NAME_None;
	bool bCachedChipsFlipped = false;
	TWeakObjectPtr<const UShiftUIThemeDataAsset> CachedChipsTheme;
	FLinearColor CachedFitChipColor = FLinearColor::Transparent;

	// 悬停上浮、巡视虚化与翻面展开流光动画状态
	float CurrentInspectBlurAlpha = 0.0f;
	float CurrentHoverAlpha = 0.0f;
	float HoverArrowBobTime = 0.0f;
	bool bIsFlipAnimating = false;
	float FlipElapsed = 0.0f;
	float FlipDuration = 0.20f;
	float ColorFlashRemaining = 0.0f;
	float ColorFlashDuration = 0.26f;
	bool bColorFlashToDark = false;
};
