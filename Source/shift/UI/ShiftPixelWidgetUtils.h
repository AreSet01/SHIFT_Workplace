#pragma once

#include "CoreMinimal.h"
#include "Core/ShiftTypes.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"
#include "UI/ShiftPixelStyle.h"

class APlayerController;
class UBorder;
class UButton;
class UDataTable;
class UHorizontalBox;
class UImage;
class UOverlay;
class UPanelWidget;
class URichTextBlock;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;
class UTexture2D;
class UWidget;
class UWidgetTree;

/**
 * 《Shift Happens》 V3 无状态 UI 样式与布局工具库（全部非 inline 实现，重型 UMG/Slate 头文件隔离在 .cpp 中）：
 * 涵盖单层 9-Slice 画刷/边框/按钮、像素胶囊、黄铜分隔线、整数倍率像素图、Zpix 字体、
 * 动态子树回收与 LED 像素条、领域文案清洗、扇形手牌姿态、3D->Canvas DPI 投影、安全区 Clamp 与焦点归还。
 */
namespace ShiftPixelWidgetUtils
{
	// =========================================================================
	// 1. 2x 统一像素网格 9-Slice 画刷、单层容器样式、像素图与 Zpix 字体
	// =========================================================================

	SHIFT_API FSlateBrush MakeNineSliceBrush(
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& Tint = FLinearColor::White,
		float PixelScale = 1.0f);

	/** 单层 9-Slice UBorder 样式（Tex 为空时自动回退为干净纯色底板） */
	SHIFT_API void ApplyNineSliceBorder(
		UBorder* Border,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackSolidColor,
		const FLinearColor& Tint = FLinearColor::White,
		float PixelScale = 1.0f);

	/** 单层 9-Slice UButton 四态样式（可选传入专用 HoverTex，Tex 为空时自动纯色四态回退，并自动启用手型指针） */
	SHIFT_API void ApplyNineSliceButton(
		UButton* Button,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackNormal,
		const FLinearColor& FallbackHover,
		const FLinearColor& FallbackPress,
		float PixelScale = 1.0f,
		UTexture2D* HoverTex = nullptr);

	/** 覆写已配置 9-Slice 按钮的 Normal / Hovered / Pressed 画刷着色（强化浅色/亮金材质的悬停高对比反馈） */
	SHIFT_API void OverrideButtonStateTints(
		UButton* Button,
		const FLinearColor& NormalTint,
		const FLinearColor& HoverTint,
		const FLinearColor& PressTint);

	/** 同步设置按钮常态与按下态内边距（按下态默认下沉 PressOffsetY 像素，强化机械触感） */
	SHIFT_API void SetButtonContentPadding(
		UButton* Button,
		const FMargin& NormalPadding,
		float PressOffsetY = 1.0f);

	/** 应用 T_UI_ChipPill 像素胶囊（Theme 或贴图缺失时自动纯色回退） */
	SHIFT_API void ApplyChipPill(
		UBorder* PillBorder,
		const UShiftUIThemeDataAsset* Theme,
		const FLinearColor& PillTint,
		const FMargin& ContentPadding = FMargin(7.0f, 2.0f, 7.0f, 2.0f));

	/** 应用 T_UI_DividerDashed 黄铜双线分隔条（缺失时回退为暗灰细线） */
	SHIFT_API void ApplyBrassDivider(
		UBorder* DividerBorder,
		const UShiftUIThemeDataAsset* Theme);

	/** 按严格像素尺寸设置 UImage（TexAsset 为空时自动折叠隐藏） */
	SHIFT_API void ApplyCrispImage(
		UImage* ImgWidget,
		UTexture2D* TexAsset,
		const FVector2D& PixelSize,
		const FLinearColor& Tint = FLinearColor::White);

	/** 为 UTextBlock 注入 Zpix 像素字体（支持 UFont 与 UFontFace）、字号与整数硬边投影 */
	SHIFT_API void ApplyPixelTextStyle(
		UTextBlock* TextWidget,
		const UObject* FontAsset,
		float SizePt,
		const FVector2D& ShadowOffset = FVector2D(1.0f, 1.0f),
		const FLinearColor& ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.88f));

	/** 构造统一的 Zpix FSlateFontInfo（供 UTextBlock / URichTextBlock 共用） */
	SHIFT_API FSlateFontInfo MakePixelFontInfo(const UObject* FontAsset, float SizePt);

	/**
	 * [V4 D方案] 构造 URichTextBlock 瞬态样式表（含 Default / kw / warn / col / dim 五档语义样式），
	 * 自动适配浅米底与深紫底的高对比配色。
	 */
	SHIFT_API UDataTable* CreatePixelRichTextStyleSet(
		UObject* Outer,
		const UObject* FontAsset,
		float SizePt,
		const FLinearColor& DefaultColor,
		bool bDarkSurface,
		const FVector2D& ShadowOffset = FVector2D::ZeroVector,
		const FLinearColor& ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.88f));

	/** 转义富文本尖括号，避免普通文案中的 << / >> 破坏 URichTextBlock 解析 */
	SHIFT_API FString EscapeRichTextMarkup(const FString& RawText);

	/** 注入由 DT_ShiftRichKeywords 配表加载的富文本关键词高亮规则列表（由 UShiftGameDataAsset::LoadOrInitData 自动更新） */
	SHIFT_API void SetRichKeywordRules(const TArray<FShiftRichKeywordRule>& InRules);

	/**
	 * [V4 D方案] 为职场事件/追问/卡牌台词标注高信号关键词（<kw> 行动/危机词、<warn> 警示词、<col> 同事名）：
	 * - 若原文中已手写 <kw>...</>、<warn>...</>、<col>...</>、<dim>...</> 标签，则优先原样保留并转义标签外尖括号；
	 * - 否则自动依据 DT_ShiftRichKeywords 配表词库最多高亮 MaxHighlights 处。
	 */
	SHIFT_API FString FormatRichKeywords(const FString& RawText, int32 MaxHighlights = 3);

	// =========================================================================
	// 2. 动态子树清理、LED 像素条与数值胶囊构建
	// =========================================================================

	SHIFT_API void DestroyDynamicWidgetSubtree(UWidgetTree* ActiveTree, UWidget* SubtreeRoot);

	SHIFT_API void ClearDynamicBoxChildren(UWidgetTree* ActiveTree, UPanelWidget* TargetBox);

	/** 用立体像素图标列填充仪表槽 / 阶段灯 / 迷你黑锅（数量一致时原地复用 UImage，零控件抖动） */
	SHIFT_API void PopulatePixelSpriteBar(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const TArray<UTexture2D*>& SpriteTextures,
		const FVector2D& ItemSize,
		float HorizontalGap = 2.0f);

	/** 当像素贴图缺失时用带黑描边的离散纯色格填充仪表条 */
	SHIFT_API void PopulateSolidFallbackBar(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const TArray<FLinearColor>& SegmentColors,
		const FVector2D& SegmentSize,
		float HorizontalGap = 3.0f);

	/** 向水平容器追加一枚带 Zpix 文字的像素胶囊标签，返回新建 UBorder */
	SHIFT_API UBorder* AppendPixelChipPill(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const UShiftUIThemeDataAsset* Theme,
		const FString& Label,
		const FLinearColor& FillColor,
		const FMargin& PillPadding = FMargin(6.0f, 1.5f, 6.0f, 1.5f),
		float RightGap = 4.0f,
		float FontSizePt = ShiftPixelStyle::FontSizeXS,
		const FLinearColor& TextColor = ShiftPixelStyle::PureWhite());

	/** [V4 A+D方案] 向水平容器追加一枚带微型像素图标 + 清晰字号的决策数值胶囊 */
	SHIFT_API UBorder* AppendPixelIconChipPill(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const UShiftUIThemeDataAsset* Theme,
		UTexture2D* IconTex,
		const FVector2D& IconSize,
		const FString& Label,
		const FLinearColor& FillColor,
		const FMargin& PillPadding = FMargin(6.0f, 2.0f, 6.0f, 2.0f),
		float RightGap = 4.0f,
		float FontSizePt = ShiftPixelStyle::FontSizeSM,
		const FLinearColor& TextColor = ShiftPixelStyle::PureWhite());

	// =========================================================================
	// 3. 领域文案清洗、事件/同事短标与手牌轻弧姿态
	// =========================================================================

	/** 清洗 Zpix 字体无法显示的 Emoji、变体选择符与特殊符号，杜绝方块乱码 */
	SHIFT_API FString SanitizePixelString(const FString& InRaw);

	/**
	 * 中英混排均衡折行（UI 显示层防孤字）：
	 * 按现有换行分段独立优化，保持英文/数值词块完整、避头尾标点，
	 * 优先在中文标点/括号边界断行并最小化行宽方差，彻底消除 2~3 字短尾孤行。
	 */
	SHIFT_API FString FormatBalancedLines(const FString& InText, float MaxVisualUnitsPerLine);

	/** 剥离牌名开头的 [业务卡] / 【通用卡】 等括号前缀 */
	SHIFT_API FString StripLeadingBracketPrefix(const FString& RawTitle);

	/** 剥离尾部同事后缀（如 ·小李 / ·老张 / ·陈哥 / ·Leo / ·Hank / ·Chad） */
	SHIFT_API FString StripColleagueSuffix(const FString& RawName);

	SHIFT_API FString GetEventTypeShortTag(EShiftEventType Type);

	SHIFT_API FString GetEventTypeCompactTag(EShiftEventType Type);

	SHIFT_API FString GetColleagueFallbackShortName(EShiftColleagueId Id);

	SHIFT_API FString FormatSideEffectPreview(const FShiftCardSide& Side, const FString& TargetShortName);

	/** 计算像素清晰手牌轻弧姿态（X = 旋转角锁定 0° 防像素锯齿，Y = 整数纵向弧度偏移） */
	SHIFT_API FVector2D ComputeCardFanPose(int32 HandIdx, int32 TotalCount);

	// =========================================================================
	// 4. V3 3D->Canvas DPI 投影、安全区防裁切 Clamp 与视口焦点归还
	// =========================================================================

	/** 将世界坐标投影为去 DPI 缩放后的 UMG Canvas 坐标（可直接传入 UCanvasPanelSlot::SetPosition） */
	SHIFT_API bool ProjectWorldToCanvasPosition(
		const APlayerController* PC,
		const FVector& WorldPos,
		FVector2D& OutCanvasPos);

	/**
	 * 将控件 Canvas 坐标限制在视口安全区内（确保气泡/电脑职聊窗 100% 不裁出边缘）。
	 * Alignment 默认 (0,0) 为左上锚点；若 Slot 设置了居中 (0.5,0.5) 或底锚 (0.5,1.0)/(1,1)，传入 Slot->GetAlignment() 即可精确防裁切。
	 */
	SHIFT_API FVector2D ClampCanvasPositionToSafeZone(
		const FVector2D& RawPos,
		const FVector2D& WidgetSize,
		const FVector2D& ViewportLocalSize,
		const FMargin& SafeMargin,
		const FVector2D& Alignment = FVector2D::ZeroVector);

	/** 点击任意按钮后将键盘焦点立即归还游戏视口，防止 UMG 吞掉 Shift/Space 快捷键 */
	SHIFT_API void ReturnFocusToGameViewport();

	/**
	 * 平滑手风琴式回复气泡展开控制器（供桌面职聊与在座气泡共用，零布局瞬跳）：
	 * 自动以 USizeBox(ClipToBounds) 包裹目标回复气泡，展开时丝滑驱动 MaxDesiredHeight / Opacity / Slide / Scale。
	 */
	SHIFT_API void TriggerSmoothReplyUnfold(
		UWidgetTree* ActiveTree,
		UWidget* ReplyBubbleWidget,
		bool bShow,
		bool bAnimate = true);

	/** 每帧推进所有进行中的回复气泡展开动画，返回是否存在活跃展开（便于上层同步平滑刷新世界锚点） */
	SHIFT_API bool TickSmoothReplyUnfoldAnims(float InDeltaTime);

	/**
	 * 平滑双态富文本手风琴展开/收起控制器（供图一在座漫画气泡与图三电脑职聊窗共用）：
	 * - 外层 SizeClip (USizeBox, ClipToBounds) 在「摘要高度 <-> 原文高度」间做 ~0.24s 四次方缓出插值（展开带轻微弹性定格、收起防底行裁切）；
	 * - RichActive 与 RichOutgoing 执行快速交叉淡入淡出 + 微滑移，消除精炼摘要与原文非前缀导致的跳字感；
	 * - 支持动画中途连点无缝反向接管。
	 */
	SHIFT_API void TriggerSmoothDialogueExpand(
		USizeBox* SizeClip,
		URichTextBlock* RichActive,
		URichTextBlock* RichOutgoing,
		UWidget* OuterElasticWidget,
		const FString& PreviousMarkup,
		const FString& TargetMarkup,
		bool bExpanding,
		const FVector2D& OuterBouncePivot = FVector2D(0.5, 1.0));

	/** 立即取消并复位指定正文区的手风琴展开/收起动画（切新事件 / 切态时调用） */
	SHIFT_API void CancelSmoothDialogueExpand(
		USizeBox* SizeClip,
		URichTextBlock* RichActive,
		URichTextBlock* RichOutgoing,
		UWidget* OuterElasticWidget = nullptr);

	/** 每帧推进所有进行中的「展开原文 / 收起」手风琴动画，返回是否存在活跃动画 */
	SHIFT_API bool TickSmoothDialogueExpandAnims(float InDeltaTime);

	// =========================================================================
	// 5. [V4.4] 全界面按钮悬停/点击统一音频助手（自动遵守系统 SFX 音量设置）
	// =========================================================================

	enum class EShiftUISoundKind : uint8
	{
		Hover = 0,
		Click,
		Confirm,
		Cancel,
		ClockPunch,
		CardHover
	};

	/** 播放统一语义 UI 音效（自动遵守用户音量设置并附带自然微变调） */
	SHIFT_API void PlayUISound(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		EShiftUISoundKind Kind,
		float VolumeMultiplier = 1.0f,
		float PitchBias = 1.0f);

	/** 在 Tick 中追踪任意 UButton 的悬停进入边沿并触发轻脆微触感（含 38ms 防连发冷却） */
	SHIFT_API void TrackButtonHoverSFX(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		UButton* Button,
		bool bCanInteract = true,
		float PitchBias = 1.0f,
		bool bUseCardHoverSound = false);

	/** 注册动态创建按钮以便统一追踪悬停音效（适用于无独立 NativeTick 的弹窗面板） */
	SHIFT_API void RegisterTrackedHoverButton(
		const UObject* Owner,
		UButton* Button,
		float PitchBias = 1.0f);

	/** 清理指定宿主面板已注册的动态按钮悬停追踪表 */
	SHIFT_API void ClearTrackedHoverButtons(const UObject* Owner);

	/** 驱动指定宿主面板下所有已注册按钮的悬停音效检测 */
	SHIFT_API void TickTrackedHoverButtons(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		const UObject* Owner,
		bool bOwnerInteractive);
}
