#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftCardWidget.generated.h"

class UTextBlock;
class UBorder;
class UImage;
class USizeBox;
class UTexture2D;
class UDragDropOperation;

/** 手牌悬停或拖拽时广播当前瞄准的背锅同事（供顶栏同事徽章同步高亮 [背锅!]） */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnShiftCardHoverTargetChanged, EShiftColleagueId /*TargetColleague*/, bool /*bIsHovered*/);

/**
 * 单张手牌像素聊天气泡控件基类：
 * 支持左键起拖生成跟随虚影、右键/双击单张翻面、悬停上浮高亮与顶栏目标同事联动提示。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// =========================================================================
	// 1. Properties：蓝图自动绑定控件（保留全部白盒槽位 + 扩展像素气泡槽位）
	// =========================================================================

	/** 卡牌标题文本框 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UTextBlock> Txt_CardTitle;

	/** 牌面聊天气泡台词文本框（若未绑定 Txt_EffectLine 则自动追加一段效果预览） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UTextBlock> Txt_Quote;

	/** 态度标签文本（显示 "认怂" / "甩锅" 或数据表 CardType） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UTextBlock> Txt_SideTag;

	/** 目标同事文本（显示 "@老张 锅+1" 等，无目标时隐藏） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UTextBlock> Txt_TargetName;

	/** 适配事件类型标签文本（显示 "通用" 或 "稳步推进/翻车倒后"） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UTextBlock> Txt_FitTag;

	/** 卡牌底板色块（表面 #D9E0EA 浅灰蓝 / 里面 #241A2E 深暗紫） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_CardBg;

	/** 聊天气泡内框背景（表面 #FFFFFF 纯白 / 里面 #3B1C32 暗紫红） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_BubbleBg;

	/** 左下角态度标签底块（表面 #41A6F6 天蓝 / 里面 #E64858 绯红） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_SideChip;

	/** 切题标签底块（专精切题 #38B764 翠绿 / 通用 #495670 灰蓝 / 不切题 #E64858 绯红） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_FitChip;

	/** 卡牌外层纯色硬投影（9-Slice 卡面启用自带像素投影时自动隐藏，避免双重黑框） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_CardShadow;

	/** 外层像素描边框（纯色回退态 #000000 / 悬停 #FFCD75；9-Slice 启用时设为透明以透出阶梯切角） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_HoverFrame;

	/** 聊天气泡外层纯色描边框（9-Slice 气泡启用时自动透明收拢，透出气泡像素小尖角） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_BubbleFrame;

	/** 底部栏固定高度容器（自动扩容至 46px 以完整容纳 40x40 GBA 角色半身像与相框） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<USizeBox> Size_CardFooter;

	/** 右下角角色小头像外相框（承载 T_UI_PortraitBox_Normal / Dark 9-Slice 网点凹槽框） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_CardAvatarFrame;

	/** 右下角角色小头像内底色（9-Slice 相框启用时自动透明，防止遮挡相框网点底纹） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UBorder> Border_CardAvatarBg;

	/** 悬停指示黄箭头 "▼"（常态 Collapsed，悬停时 SelfHitTestInvisible） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UTextBlock> Txt_HoverArrow;

	/** 右下角 40x40 GBA 漫画角色小头像（甩锅目标头像或玩家自身表/里头像） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UImage> Img_CardAvatar;

	/** 独立一段数值预览行（如 "KPI+1 精力-1"；若存在则与 Txt_Quote 台词分离显示） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
	TObjectPtr<UTextBlock> Txt_EffectLine;

	// =========================================================================
	// 1.5 Aseprite GBA 9-Slice 卡面/气泡/头像框贴图槽位（支持蓝图配置、主界面注入或懒加载）
	// =========================================================================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UICardFront;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UICardBack;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIBubbleLight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIBubbleDark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIPortraitNormal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIPortraitDark;

	// =========================================================================
	// 2. Functions & Delegates：公开调用与交互钩子
	// =========================================================================

	/** 悬停或拖拽当前卡牌时通知主界面高亮对应同事徽章 */
	FOnShiftCardHoverTargetChanged OnCardHoverTargetChanged;

	/** 由 ShiftMainWidget 重建手牌时调用，注入槽位索引与当前正反面内容 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI")
	void SetupCardView(
		int32 InHandIndex,
		const FShiftHandCardInstance& InInstance,
		const FShiftCardDefinition& InDef,
		bool bInCanPlay,
		bool bInIsRelevant,
		bool bInIsDragVisual = false);

	/** 由 ShiftMainWidget 注入 9-Slice 卡面、对白气泡与角色相框贴图（为空时自动回退懒加载） */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI")
	void SetCardFrameAssets(
		UTexture2D* InCardFront,
		UTexture2D* InCardBack,
		UTexture2D* InBubbleLight,
		UTexture2D* InBubbleDark,
		UTexture2D* InPortraitNormal,
		UTexture2D* InPortraitDark);

	/** 由 ShiftMainWidget 在 SetupCardView 后注入右下角像素头像与全局像素字体 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI")
	void SetCardVisualAssets(UTexture2D* InAvatarTexture, UObject* InPixelFont = nullptr);

	/** 拖拽取消或失败时恢复原控件透明度与常态边框 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI")
	void RestoreFromDrag();

	UFUNCTION(BlueprintPure, Category = "Shift|UI")
	EShiftColleagueId GetTargetColleagueId() const { return ActiveTargetColleagueId; }

	int32 GetHandIndex() const { return HandIndex; }
	int32 GetCardInstanceId() const { return CardInstanceId; }

protected:
	virtual void NativeDestruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** 蓝图样式刷新钩子（后续加翻牌动效或换正式卡面时在 WBP_Card 重写） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI")
	void BP_OnCardRefreshed(bool bIsBackSide, bool bIsPlayable, bool bIsRelevant);

private:
	void EnsureCardFrameAssetsLoaded();
	void RefreshCardFrameVisuals(bool bShowHoverVisual);
	void ApplyHoverVisuals(bool bShowHoverVisual);
	void SetTargetHighlightActive(bool bActive);
	void ApplyCardTypography(UObject* InPixelFont);

	int32 HandIndex = INDEX_NONE;
	int32 CardInstanceId = 0;
	bool bIsFlipped = false;
	bool bCanPlay = true;
	bool bCardRelevant = true;
	/** 标记当前实例是否为“拖拽鼠标跟随虚影”（虚影禁止响应二次点击与悬停上浮） */
	bool bIsDragVisual = false;
	bool bIsCardHovered = false;
	bool bIsDraggingCard = false;
	bool bTargetHighlightActive = false;
	bool bTriedAutoLoadFrameAssets = false;
	EShiftColleagueId ActiveTargetColleagueId = EShiftColleagueId::None;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CachedAvatarTexture;

	UPROPERTY(Transient)
	TObjectPtr<UObject> CachedPixelFont;
};
