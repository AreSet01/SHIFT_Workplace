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

namespace ShiftPixelWidgetUtils
{
	SHIFT_API FSlateBrush MakeNineSliceBrush(
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& Tint = FLinearColor::White,
		float PixelScale = 1.0f);

	SHIFT_API void ApplyNineSliceBorder(
		UBorder* Border,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackSolidColor,
		const FLinearColor& Tint = FLinearColor::White,
		float PixelScale = 1.0f);

	SHIFT_API void ApplyNineSliceButton(
		UButton* Button,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackNormal,
		const FLinearColor& FallbackHover,
		const FLinearColor& FallbackPress,
		float PixelScale = 1.0f,
		UTexture2D* HoverTex = nullptr);

	SHIFT_API void OverrideButtonStateTints(
		UButton* Button,
		const FLinearColor& NormalTint,
		const FLinearColor& HoverTint,
		const FLinearColor& PressTint);

	SHIFT_API void SetButtonContentPadding(
		UButton* Button,
		const FMargin& NormalPadding,
		float PressOffsetY = 1.0f);

	SHIFT_API void ApplyChipPill(
		UBorder* PillBorder,
		const UShiftUIThemeDataAsset* Theme,
		const FLinearColor& PillTint,
		const FMargin& ContentPadding = FMargin(7.0f, 2.0f, 7.0f, 2.0f));

	SHIFT_API void ApplyBrassDivider(
		UBorder* DividerBorder,
		const UShiftUIThemeDataAsset* Theme);

	SHIFT_API void ApplyCrispImage(
		UImage* ImgWidget,
		UTexture2D* TexAsset,
		const FVector2D& PixelSize,
		const FLinearColor& Tint = FLinearColor::White);

	SHIFT_API void ApplyPixelTextStyle(
		UTextBlock* TextWidget,
		const UObject* FontAsset,
		float SizePt,
		const FVector2D& ShadowOffset = FVector2D(1.0f, 1.0f),
		const FLinearColor& ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.88f));

	SHIFT_API FSlateFontInfo MakePixelFontInfo(const UObject* FontAsset, float SizePt);

	// 创建含 Default / kw / warn / col / dim 语义行的瞬态富文本样式表
	SHIFT_API UDataTable* CreatePixelRichTextStyleSet(
		UObject* Outer,
		const UObject* FontAsset,
		float SizePt,
		const FLinearColor& DefaultColor,
		bool bDarkSurface,
		const FVector2D& ShadowOffset = FVector2D::ZeroVector,
		const FLinearColor& ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.88f));

	SHIFT_API FString EscapeRichTextMarkup(const FString& RawText);

	SHIFT_API void SetRichKeywordRules(const TArray<FShiftRichKeywordRule>& InRules);

	// 优先保留手写富文本标签，否则按规则库自动高亮至多 MaxHighlights 处
	SHIFT_API FString FormatRichKeywords(const FString& RawText, int32 MaxHighlights = 3);

	SHIFT_API void DestroyDynamicWidgetSubtree(UWidgetTree* ActiveTree, UWidget* SubtreeRoot);

	SHIFT_API void ClearDynamicBoxChildren(UWidgetTree* ActiveTree, UPanelWidget* TargetBox);

	SHIFT_API void PopulatePixelSpriteBar(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const TArray<UTexture2D*>& SpriteTextures,
		const FVector2D& ItemSize,
		float HorizontalGap = 2.0f);

	SHIFT_API void PopulateSolidFallbackBar(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const TArray<FLinearColor>& SegmentColors,
		const FVector2D& SegmentSize,
		float HorizontalGap = 3.0f);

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

	// 清除 Zpix 字体不支持的 Emoji 与变体选择符，避免方块乱码
	SHIFT_API FString SanitizePixelString(const FString& InRaw);

	// 按段做最小方差均衡折行（避头尾标点与短尾孤行）
	SHIFT_API FString FormatBalancedLines(const FString& InText, float MaxVisualUnitsPerLine);

	SHIFT_API FString StripLeadingBracketPrefix(const FString& RawTitle);

	SHIFT_API FString StripColleagueSuffix(const FString& RawName);

	SHIFT_API FString GetEventTypeShortTag(EShiftEventType Type);

	SHIFT_API FString GetEventTypeCompactTag(EShiftEventType Type);

	SHIFT_API FString GetColleagueFallbackShortName(EShiftColleagueId Id);

	SHIFT_API FString FormatSideEffectPreview(const FShiftCardSide& Side, const FString& TargetShortName);

	// 返回 (RotationDeg=0 防像素锯齿, 整数纵向弧度偏移)
	SHIFT_API FVector2D ComputeCardFanPose(int32 HandIdx, int32 TotalCount);

	// 投影为已去 DPI 缩放的 Canvas 坐标，可直接用于 UCanvasPanelSlot::SetPosition
	SHIFT_API bool ProjectWorldToCanvasPosition(
		const APlayerController* PC,
		const FVector& WorldPos,
		FVector2D& OutCanvasPos);

	// 按 Alignment（传 Slot->GetAlignment()）将控件限制在视口安全区内
	SHIFT_API FVector2D ClampCanvasPositionToSafeZone(
		const FVector2D& RawPos,
		const FVector2D& WidgetSize,
		const FVector2D& ViewportLocalSize,
		const FMargin& SafeMargin,
		const FVector2D& Alignment = FVector2D::ZeroVector);

	// 归还焦点给游戏视口，防止 UMG 按钮吞掉 Shift/Space 快捷键
	SHIFT_API void ReturnFocusToGameViewport();

	// 自动以 ClipToBounds 的 USizeBox 包裹目标气泡并驱动高度展开
	SHIFT_API void TriggerSmoothReplyUnfold(
		UWidgetTree* ActiveTree,
		UWidget* ReplyBubbleWidget,
		bool bShow,
		bool bAnimate = true);

	SHIFT_API bool TickSmoothReplyUnfoldAnims(float InDeltaTime);

	SHIFT_API void TriggerSmoothDialogueExpand(
		USizeBox* SizeClip,
		URichTextBlock* RichActive,
		URichTextBlock* RichOutgoing,
		UWidget* OuterElasticWidget,
		const FString& PreviousMarkup,
		const FString& TargetMarkup,
		bool bExpanding,
		const FVector2D& OuterBouncePivot = FVector2D(0.5, 1.0));

	SHIFT_API void CancelSmoothDialogueExpand(
		USizeBox* SizeClip,
		URichTextBlock* RichActive,
		URichTextBlock* RichOutgoing,
		UWidget* OuterElasticWidget = nullptr);

	SHIFT_API bool TickSmoothDialogueExpandAnims(float InDeltaTime);

	enum class EShiftUISoundKind : uint8
	{
		Hover = 0,
		Click,
		Confirm,
		Cancel,
		ClockPunch,
		CardHover
	};

	SHIFT_API void PlayUISound(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		EShiftUISoundKind Kind,
		float VolumeMultiplier = 1.0f,
		float PitchBias = 1.0f);

	SHIFT_API void TrackButtonHoverSFX(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		UButton* Button,
		bool bCanInteract = true,
		float PitchBias = 1.0f,
		bool bUseCardHoverSound = false);

	SHIFT_API void RegisterTrackedHoverButton(
		const UObject* Owner,
		UButton* Button,
		float PitchBias = 1.0f);

	SHIFT_API void ClearTrackedHoverButtons(const UObject* Owner);

	SHIFT_API void TickTrackedHoverButtons(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		const UObject* Owner,
		bool bOwnerInteractive);
}
