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
 * 《Shift Happens》 V2 复古职场文具 × 像素漫画（Retro Corporate Stationery x Comic Pixel）
 * 统一 48 色色板、2x 统一像素网格九宫格画刷与 Zpix 清晰字号样式工具。
 * 注意：仅在 .cpp 实现文件中包含本头文件，避免在公开头文件中暴露 SlateCore 私有模块依赖。
 */
namespace ShiftPixelStyle
{
	/** 将 sRGB 十六进制色值（如 "#161B2E"）精确转换为 UMG 线性空间 FLinearColor，杜绝 Gamma 发灰泛白 */
	inline FLinearColor FromHex(const TCHAR* Hex)
	{
		return Hex ? FLinearColor::FromSRGBColor(FColor::FromHex(Hex)) : FLinearColor::Transparent;
	}

	// =========================================================================
	// 1. V2 复古职场文具 48 色主色板（与 ArtSource/Aseprite/Palette/shift_comic48.pal 1:1 同步）
	// =========================================================================
	inline FLinearColor BgDark()          { return FromHex(TEXT("#0B0E1A")); }
	inline FLinearColor PanelBg()         { return FromHex(TEXT("#161B2E")); }
	inline FLinearColor PanelMid()        { return FromHex(TEXT("#222B45")); }
	inline FLinearColor SlotDarkBg()      { return FromHex(TEXT("#0B0E1A")); }
	inline FLinearColor BarTrackBg()      { return FromHex(TEXT("#0B0E1A")); }
	inline FLinearColor Black()           { return FromHex(TEXT("#000000")); }
	inline FLinearColor InkDark()         { return FromHex(TEXT("#161B2E")); }
	inline FLinearColor BubbleInk()       { return FromHex(TEXT("#161B2E")); }
	inline FLinearColor White()           { return FromHex(TEXT("#F5EFE0")); }
	inline FLinearColor PureWhite()       { return FromHex(TEXT("#FFFDF7")); }
	inline FLinearColor Muted()           { return FromHex(TEXT("#8B9BB4")); }
	inline FLinearColor Dim()             { return FromHex(TEXT("#475569")); }
	inline FLinearColor SteelLight()      { return FromHex(TEXT("#5A78A8")); }
	inline FLinearColor SteelHighlight()  { return FromHex(TEXT("#8AB4E8")); }

	// 暖米便签纸质阶 & 黄铜金阶
	inline FLinearColor PaperCream()      { return FromHex(TEXT("#F5EFE0")); }
	inline FLinearColor PaperHighlight()  { return FromHex(TEXT("#FFFDF7")); }
	inline FLinearColor PaperShade()      { return FromHex(TEXT("#E2D9C2")); }
	inline FLinearColor PaperDark()       { return FromHex(TEXT("#B8AA8E")); }
	inline FLinearColor BrassGold()       { return FromHex(TEXT("#FFCA47")); }
	inline FLinearColor BrassHighlight()  { return FromHex(TEXT("#FFF3B0")); }
	inline FLinearColor BrassMid()        { return FromHex(TEXT("#D97706")); }
	inline FLinearColor BrassDark()       { return FromHex(TEXT("#7C4308")); }

	// =========================================================================
	// 2. 高饱和像素功能语义色
	// =========================================================================
	inline FLinearColor Yellow()          { return FromHex(TEXT("#FFCA47")); }
	inline FLinearColor Green()           { return FromHex(TEXT("#38B764")); }
	inline FLinearColor Lime()            { return FromHex(TEXT("#A7F070")); }
	inline FLinearColor Red()             { return FromHex(TEXT("#FF3B5C")); }
	inline FLinearColor CrimsonTag()      { return FromHex(TEXT("#C91F37")); }
	inline FLinearColor Orange()          { return FromHex(TEXT("#F76707")); }
	inline FLinearColor Sky()             { return FromHex(TEXT("#22B8CF")); }
	inline FLinearColor OceanBlue()       { return FromHex(TEXT("#2E6A96")); }
	inline FLinearColor Purple()          { return FromHex(TEXT("#9B5DE5")); }
	inline FLinearColor VioletHi()        { return FromHex(TEXT("#C77DFF")); }

	// 高对比像素胶囊专用深色底（保证白字 9pt 在任意浅/深背景上均锐利醒目）
	inline FLinearColor PillGreen()       { return FromHex(TEXT("#1E7E45")); }
	inline FLinearColor PillSky()         { return FromHex(TEXT("#147891")); }
	inline FLinearColor PillOrange()      { return FromHex(TEXT("#C84E06")); }
	inline FLinearColor PillRed()         { return FromHex(TEXT("#B81D3A")); }
	inline FLinearColor PillPurple()      { return FromHex(TEXT("#6E34B5")); }
	inline FLinearColor PillSlate()       { return FromHex(TEXT("#374663")); }

	// =========================================================================
	// 3. 卡牌、气泡、二段抉择与行动卡专属色板
	// =========================================================================
	inline FLinearColor CardFrontBg()     { return FromHex(TEXT("#F5EFE0")); }
	inline FLinearColor CardBackBg()      { return FromHex(TEXT("#241034")); }
	inline FLinearColor BubbleFrontBg()   { return FromHex(TEXT("#FFFDF7")); }
	inline FLinearColor BubbleBackBg()    { return FromHex(TEXT("#3B1533")); }
	inline FLinearColor TitleNavy()       { return FromHex(TEXT("#161B2E")); }
	inline FLinearColor TitleCream()      { return FromHex(TEXT("#FFFDF7")); }
	inline FLinearColor TitlePink()       { return FromHex(TEXT("#FF8FA3")); }
	inline FLinearColor QuotePink()       { return FromHex(TEXT("#FFD6E0")); }
	inline FLinearColor KeepOptBg()       { return FromHex(TEXT("#222B45")); }
	inline FLinearColor ShiftOptBg()      { return FromHex(TEXT("#3B1533")); }
	inline FLinearColor EndCardBg()       { return FromHex(TEXT("#222B45")); }
	inline FLinearColor EndCardSafeBg()   { return FromHex(TEXT("#14532D")); }
	inline FLinearColor TargetedBadgeBg() { return FromHex(TEXT("#450B16")); }

	// =========================================================================
	// 4. 轻量 V2 贴图懒加载缓存（弱引用缓存，零 GC 泄漏，完全兼容 UE5 Live Coding）
	// =========================================================================
	inline UTexture2D* LoadPixelTex(const TCHAR* AssetPath)
	{
		if (!AssetPath || AssetPath[0] == TEXT('\0'))
		{
			return nullptr;
		}

		static TMap<FName, TWeakObjectPtr<UTexture2D>> GTexCache;
		const FName Key(AssetPath);
		if (const TWeakObjectPtr<UTexture2D>* Found = GTexCache.Find(Key))
		{
			if (Found->IsValid())
			{
				return Found->Get();
			}
		}

		UTexture2D* Loaded = LoadObject<UTexture2D>(nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Loaded)
		{
			GTexCache.Add(Key, Loaded);
		}
		return Loaded;
	}

	// =========================================================================
	// 5. Zpix 像素字体与整数硬边投影注入工具（全站对齐 9 / 12 / 15 / 18pt 清晰栅格）
	// =========================================================================
	inline void ApplyPixelTextStyle(
		UTextBlock* TextWidget,
		UObject* FontAsset,
		float SizePt,
		const FVector2D& ShadowOffset = FVector2D(2.0f, 2.0f),
		const FLinearColor& ShadowColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.88f))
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
	// 6. Aseprite 2x 统一像素网格 9-Slice 画刷工具（九宫格拉伸保角不糊边）
	// =========================================================================

	/**
	 * 构建带精确像素尺寸与九宫格边距的 Box 9-Slice 画刷：
	 * 导出的 V2 9-Slice 贴图已按严格 2x NEAREST 预烘焙（原生 .aseprite 保持 1x 便于手绘），
	 * 使 UE5 Slate Box 切角直接以 1:1 纹理像素精确锁定全屏 2x 漫画颗粒网格！
	 */
	inline FSlateBrush MakeNineSliceBrush(
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& Tint = FLinearColor::White,
		float PixelScale = 1.0f)
	{
		FSlateBrush Brush;
		if (Tex)
		{
			const float EffectiveScale = FMath::Max(0.5f, PixelScale);
			Brush.SetResourceObject(Tex);
			Brush.ImageSize = FVector2D(
				static_cast<float>(FMath::Max(1, Tex->GetSizeX())) * EffectiveScale,
				static_cast<float>(FMath::Max(1, Tex->GetSizeY())) * EffectiveScale);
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
	 * 贴图有效时同步将 BrushColor 设为纯白 (1,1,1,1)，防止旧纯色底板把像素高光/黄铜角标乘暗。
	 */
	inline void ApplyNineSliceBorder(
		UBorder* Border,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackSolidColor,
		const FLinearColor& Tint = FLinearColor::White,
		float PixelScale = 1.0f)
	{
		if (!Border)
		{
			return;
		}

		if (Tex)
		{
			Border->SetBrush(MakeNineSliceBrush(Tex, Margin, Tint, PixelScale));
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

	/** 为小标签 / 数值胶囊应用 T_UI_ChipPill（32x20，1x 清晰切角像素胶囊 + 语义着色） */
	inline void ApplyChipPill(
		UBorder* PillBorder,
		const FLinearColor& PillTint,
		const FMargin& ContentPadding = FMargin(7.0f, 2.0f, 7.0f, 2.0f))
	{
		if (!PillBorder)
		{
			return;
		}

		UTexture2D* PillTex = LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_ChipPill.T_UI_ChipPill"));
		if (PillTex)
		{
			ApplyNineSliceBorder(PillBorder, PillTex, FMargin(0.25f, 0.30f, 0.25f, 0.30f), PillTint, PillTint, 1.0f);
		}
		else
		{
			ApplyNineSliceBorder(PillBorder, nullptr, FMargin(0.0f), PillTint);
		}
		PillBorder->SetPadding(ContentPadding);
	}

	/** 为水平分隔线应用 2x 复古黄铜双线分隔条（T_UI_DividerDashed，64x6 @ 2x = 12px 高） */
	inline void ApplyBrassDivider(UBorder* DividerBorder)
	{
		if (!DividerBorder)
		{
			return;
		}

		UTexture2D* DivTex = LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_DividerDashed.T_UI_DividerDashed"));
		if (DivTex)
		{
			ApplyNineSliceBorder(
				DividerBorder,
				DivTex,
				FMargin(0.1875f, 0.16667f, 0.1875f, 0.16667f),
				BrassDark(),
				FLinearColor::White,
				1.0f);
		}
		else
		{
			ApplyNineSliceBorder(DividerBorder, nullptr, FMargin(0.0f), Dim());
		}
	}

	/**
	 * 为 UButton 应用 9-Slice 像素按钮四态样式（带悬停提亮、按下深压与纯白 BackgroundColor 复位）。
	 */
	inline void ApplyNineSliceButton(
		UButton* Button,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackNormal,
		const FLinearColor& FallbackHover,
		const FLinearColor& FallbackPress,
		float PixelScale = 1.0f)
	{
		if (!Button)
		{
			return;
		}

		FButtonStyle Style = Button->GetStyle();
		if (Tex)
		{
			Style.SetNormal(MakeNineSliceBrush(Tex, Margin, FLinearColor::White, PixelScale));
			Style.SetHovered(MakeNineSliceBrush(Tex, Margin, FLinearColor(1.10f, 1.08f, 1.04f, 1.0f), PixelScale));
			Style.SetPressed(MakeNineSliceBrush(Tex, Margin, FLinearColor(0.84f, 0.84f, 0.86f, 1.0f), PixelScale));
			Style.SetDisabled(MakeNineSliceBrush(Tex, Margin, FLinearColor(0.48f, 0.48f, 0.52f, 0.72f), PixelScale));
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
