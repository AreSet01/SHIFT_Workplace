#pragma once

#include "CoreMinimal.h"
#include "Core/ShiftTypes.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"
#include "UI/ShiftPixelStyle.h"

class APlayerController;
class UBorder;
class UButton;
class UHorizontalBox;
class UImage;
class UPanelWidget;
class UShiftUIThemeDataAsset;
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

	// =========================================================================
	// 3. 领域文案清洗、事件/同事短标与手牌轻弧姿态
	// =========================================================================

	/** 清洗 Zpix 字体无法显示的 Emoji、变体选择符与特殊符号，杜绝方块乱码 */
	SHIFT_API FString SanitizePixelString(const FString& InRaw);

	/** 剥离牌名开头的 [业务卡] / 【通用卡】 等括号前缀 */
	SHIFT_API FString StripLeadingBracketPrefix(const FString& RawTitle);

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
}
