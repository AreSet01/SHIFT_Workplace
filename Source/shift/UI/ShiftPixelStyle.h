#pragma once

#include "CoreMinimal.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"

/**
 * 《Shift Happens》 2D 像素新粗野主义（Pixel Neo-Brutalist）统一色板与像素字体样式工具。
 * 注意：仅在 .cpp 实现文件中包含本头文件，避免在公开头文件中暴露 SlateCore 私有模块依赖。
 */
namespace ShiftPixelStyle
{
	/** 将 sRGB 十六进制色值（如 "#181A26"）精确转换为 UMG 线性空间 FLinearColor，杜绝 Gamma 发灰泛白 */
	inline FLinearColor FromHex(const TCHAR* Hex)
	{
		return Hex ? FLinearColor::FromSRGBColor(FColor::FromHex(Hex)) : FLinearColor::Transparent;
	}

	// =========================================================================
	// 1. 基础面板与暗色阶（1:1 对应策划案 index.html）
	// =========================================================================
	inline FLinearColor BgDark()          { return FromHex(TEXT("#181A26")); }
	inline FLinearColor PanelBg()         { return FromHex(TEXT("#232738")); }
	inline FLinearColor SlotDarkBg()      { return FromHex(TEXT("#141622")); }
	inline FLinearColor BarTrackBg()      { return FromHex(TEXT("#11131D")); }
	inline FLinearColor Black()           { return FromHex(TEXT("#000000")); }
	inline FLinearColor InkDark()         { return FromHex(TEXT("#1A1C2C")); }
	inline FLinearColor BubbleInk()       { return FromHex(TEXT("#1E293B")); }
	inline FLinearColor White()           { return FromHex(TEXT("#F4F4F4")); }
	inline FLinearColor PureWhite()       { return FromHex(TEXT("#FFFFFF")); }
	inline FLinearColor Muted()           { return FromHex(TEXT("#8B9BB4")); }
	inline FLinearColor Dim()             { return FromHex(TEXT("#495670")); }

	// =========================================================================
	// 2. 高饱和像素强调色
	// =========================================================================
	inline FLinearColor Yellow()          { return FromHex(TEXT("#FFCD75")); }
	inline FLinearColor Green()           { return FromHex(TEXT("#38B764")); }
	inline FLinearColor Lime()            { return FromHex(TEXT("#A7F070")); }
	inline FLinearColor Red()             { return FromHex(TEXT("#E64858")); }
	inline FLinearColor CrimsonTag()      { return FromHex(TEXT("#B13E53")); }
	inline FLinearColor Orange()          { return FromHex(TEXT("#EF7D57")); }
	inline FLinearColor Sky()             { return FromHex(TEXT("#41A6F6")); }
	inline FLinearColor Purple()          { return FromHex(TEXT("#9B5DE5")); }

	// =========================================================================
	// 3. 聊天回复气泡手牌、二段抉择与行动卡专属色板
	// =========================================================================
	inline FLinearColor CardFrontBg()     { return FromHex(TEXT("#D9E0EA")); }
	inline FLinearColor CardBackBg()      { return FromHex(TEXT("#241A2E")); }
	inline FLinearColor BubbleFrontBg()   { return FromHex(TEXT("#FFFFFF")); }
	inline FLinearColor BubbleBackBg()    { return FromHex(TEXT("#3B1C32")); }
	inline FLinearColor TitleNavy()       { return FromHex(TEXT("#29366F")); }
	inline FLinearColor TitlePink()       { return FromHex(TEXT("#FF8FA3")); }
	inline FLinearColor QuotePink()       { return FromHex(TEXT("#FFD6E0")); }
	inline FLinearColor KeepOptBg()       { return FromHex(TEXT("#2B334D")); }
	inline FLinearColor ShiftOptBg()      { return FromHex(TEXT("#3B1C32")); }
	inline FLinearColor EndCardBg()       { return FromHex(TEXT("#2B334D")); }
	inline FLinearColor EndCardSafeBg()   { return FromHex(TEXT("#1F4E3D")); }
	inline FLinearColor TargetedBadgeBg() { return FromHex(TEXT("#2D1522")); }

	// =========================================================================
	// 4. 像素字体与硬边投影统一注入工具（兼容 UFont 与 UFontFace 资产）
	// =========================================================================
	inline void ApplyPixelTextStyle(
		UTextBlock* TextWidget,
		UObject* FontAsset,
		float SizePt,
		const FVector2D& ShadowOffset = FVector2D(2.0f, 2.0f),
		const FLinearColor& ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.85f))
	{
		if (!TextWidget)
		{
			return;
		}

		FSlateFontInfo FontInfo = TextWidget->GetFont();
		if (const UFont* FontObj = Cast<UFont>(FontAsset))
		{
			FontInfo.FontObject = FontObj;
			FontInfo.CompositeFont.Reset();
		}
		else if (const UFontFace* FaceObj = Cast<UFontFace>(FontAsset))
		{
			FontInfo.FontObject = nullptr;
			const bool bAlreadyBoundToFace =
				FontInfo.CompositeFont.IsValid() &&
				FontInfo.CompositeFont->DefaultTypeface.Fonts.Num() == 1 &&
				FontInfo.CompositeFont->DefaultTypeface.Fonts[0].Font.GetFontFaceAsset() == FaceObj;
			if (!bAlreadyBoundToFace)
			{
				TSharedRef<FStandaloneCompositeFont> StandaloneFont = MakeShared<FStandaloneCompositeFont>();
				FTypefaceEntry& Entry = StandaloneFont->DefaultTypeface.Fonts.AddDefaulted_GetRef();
				Entry.Name = NAME_None;
				Entry.Font = FFontData(FaceObj);
				FontInfo.CompositeFont = StandaloneFont;
			}
			FontInfo.TypefaceFontName = NAME_None;
		}

		FontInfo.Size = SizePt;
		TextWidget->SetFont(FontInfo);
		TextWidget->SetShadowOffset(ShadowOffset);
		TextWidget->SetShadowColorAndOpacity(ShadowOffset.IsNearlyZero() ? FLinearColor::Transparent : ShadowColor);
	}

	// =========================================================================
	// 5. Aseprite GBA 漫画像素 9-Slice 画刷工具（九宫格拉伸保角不糊边）
	// =========================================================================

	/** 构建带精确像素尺寸与九宫格边距的 Box 9-Slice 画刷 */
	inline FSlateBrush MakeNineSliceBrush(
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& Tint = FLinearColor::White)
	{
		FSlateBrush Brush;
		if (Tex)
		{
			Brush.SetResourceObject(Tex);
			Brush.ImageSize = FVector2D(
				static_cast<float>(FMath::Max(1, Tex->GetSizeX())),
				static_cast<float>(FMath::Max(1, Tex->GetSizeY())));
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.Margin = Margin;
			Brush.TintColor = FSlateColor(Tint);
		}
		else
		{
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.TintColor = FSlateColor(Tint);
		}
		return Brush;
	}

	/**
	 * 为 UBorder 应用 9-Slice 像素贴图：
	 * 贴图有效时必须同步将 BrushColor 设为纯白 (1,1,1,1)，防止旧纯色底板把像素高光/铆钉/网点乘暗；
	 * 贴图为空时回退至干净的纯色矩形画刷。
	 */
	inline void ApplyNineSliceBorder(
		UBorder* Border,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackSolidColor,
		const FLinearColor& Tint = FLinearColor::White)
	{
		if (!Border)
		{
			return;
		}

		if (Tex)
		{
			Border->SetBrush(MakeNineSliceBrush(Tex, Margin, Tint));
			Border->SetBrushColor(FLinearColor::White);
		}
		else
		{
			FSlateBrush SolidBrush;
			SolidBrush.DrawAs = ESlateBrushDrawType::Box;
			SolidBrush.TintColor = FSlateColor(FLinearColor::White);
			Border->SetBrush(SolidBrush);
			Border->SetBrushColor(FallbackSolidColor);
		}
	}

	/**
	 * 为 UButton 应用 9-Slice 像素键帽/按钮四态样式：
	 * 同步将 BackgroundColor 重置为纯白，避免蓝图中原透明 BackgroundColor (Alpha=0) 把贴图乘成全透明。
	 */
	inline void ApplyNineSliceButton(
		UButton* Button,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackNormal,
		const FLinearColor& FallbackHover,
		const FLinearColor& FallbackPress)
	{
		if (!Button)
		{
			return;
		}

		FButtonStyle Style = Button->GetStyle();
		if (Tex)
		{
			Style.SetNormal(MakeNineSliceBrush(Tex, Margin, FLinearColor::White));
			Style.SetHovered(MakeNineSliceBrush(Tex, Margin, FLinearColor(1.08f, 1.08f, 1.08f, 1.0f)));
			Style.SetPressed(MakeNineSliceBrush(Tex, Margin, FLinearColor(0.86f, 0.86f, 0.86f, 1.0f)));
			Style.SetDisabled(MakeNineSliceBrush(Tex, Margin, FLinearColor(0.5f, 0.5f, 0.5f, 0.75f)));
		}
		else
		{
			auto MakeSolidBrush = [](const FLinearColor& Col)
			{
				FSlateBrush SolidBrush;
				SolidBrush.DrawAs = ESlateBrushDrawType::Box;
				SolidBrush.TintColor = FSlateColor(Col);
				return SolidBrush;
			};

			Style.SetNormal(MakeSolidBrush(FallbackNormal));
			Style.SetHovered(MakeSolidBrush(FallbackHover));
			Style.SetPressed(MakeSolidBrush(FallbackPress));
			Style.SetDisabled(MakeSolidBrush(FallbackNormal * FLinearColor(0.5f, 0.5f, 0.5f, 0.75f)));
		}

		Button->SetStyle(Style);
		Button->SetBackgroundColor(FLinearColor::White);
	}
}
