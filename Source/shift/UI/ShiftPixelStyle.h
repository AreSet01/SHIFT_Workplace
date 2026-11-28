#pragma once

#include "CoreMinimal.h"
#include "Layout/Margin.h"

namespace ShiftPixelStyle
{
	// sRGB Hex 转线性 FLinearColor，避免 UMG Gamma 发灰
	inline FLinearColor FromHex(const TCHAR* Hex)
	{
		return Hex ? FLinearColor::FromSRGBColor(FColor::FromHex(Hex)) : FLinearColor::Transparent;
	}

	inline constexpr float FontSizeXS = 9.0f;
	inline constexpr float FontSizeSM = 12.0f;
	inline constexpr float FontSizeMD = 15.0f;
	inline constexpr float FontSizeLG = 18.0f;

	// 与 ArtSource/Aseprite/Palette/shift_comic48.pal 同步
	inline FLinearColor BgDark()          { return FromHex(TEXT("#0B0E1A")); }
	inline FLinearColor PanelBg()         { return FromHex(TEXT("#161B2E")); }
	inline FLinearColor PanelMid()        { return FromHex(TEXT("#222B45")); }
	inline FLinearColor PanelLight()      { return FromHex(TEXT("#344269")); }
	inline FLinearColor SlotDarkBg()      { return FromHex(TEXT("#0B0E1A")); }
	inline FLinearColor BarTrackBg()      { return FromHex(TEXT("#0B0E1A")); }
	inline FLinearColor Black()           { return FromHex(TEXT("#000000")); }
	inline FLinearColor InkDark()         { return FromHex(TEXT("#161B2E")); }
	inline FLinearColor BubbleInk()       { return FromHex(TEXT("#161B2E")); }
	inline FLinearColor White()           { return FromHex(TEXT("#F5EFE0")); }
	inline FLinearColor PureWhite()       { return FromHex(TEXT("#FFFDF7")); }
	inline FLinearColor TrueWhite()       { return FromHex(TEXT("#FFFFFF")); }
	inline FLinearColor Muted()           { return FromHex(TEXT("#8B9BB4")); }
	inline FLinearColor SlateLight()      { return FromHex(TEXT("#CBD5E1")); }
	inline FLinearColor Dim()             { return FromHex(TEXT("#475569")); }
	inline FLinearColor SteelLight()      { return FromHex(TEXT("#5A78A8")); }
	inline FLinearColor SteelHighlight()  { return FromHex(TEXT("#8AB4E8")); }

	inline FLinearColor PaperCream()      { return FromHex(TEXT("#F5EFE0")); }
	inline FLinearColor PaperHighlight()  { return FromHex(TEXT("#FFFDF7")); }
	inline FLinearColor PaperShade()      { return FromHex(TEXT("#E2D9C2")); }
	inline FLinearColor PaperDark()       { return FromHex(TEXT("#B8AA8E")); }
	inline FLinearColor BrassGold()       { return FromHex(TEXT("#FFCA47")); }
	inline FLinearColor BrassHighlight()  { return FromHex(TEXT("#FFF3B0")); }
	inline FLinearColor BrassMid()        { return FromHex(TEXT("#D97706")); }
	inline FLinearColor BrassDark()       { return FromHex(TEXT("#7C4308")); }

	inline FLinearColor Yellow()          { return FromHex(TEXT("#FFCA47")); }
	inline FLinearColor Green()           { return FromHex(TEXT("#38B764")); }
	inline FLinearColor GreenDark()       { return FromHex(TEXT("#14532D")); }
	inline FLinearColor Lime()            { return FromHex(TEXT("#A7F070")); }
	inline FLinearColor Red()             { return FromHex(TEXT("#FF3B5C")); }
	inline FLinearColor CrimsonTag()      { return FromHex(TEXT("#C91F37")); }
	inline FLinearColor CrimsonDark()     { return FromHex(TEXT("#8A1428")); }
	inline FLinearColor Orange()          { return FromHex(TEXT("#F76707")); }
	inline FLinearColor OrangeLight()     { return FromHex(TEXT("#FFC078")); }
	inline FLinearColor OrangeDark()      { return FromHex(TEXT("#7C2D12")); }
	inline FLinearColor Sky()             { return FromHex(TEXT("#22B8CF")); }
	inline FLinearColor SkyLight()        { return FromHex(TEXT("#99E9F2")); }
	inline FLinearColor SkyDark()         { return FromHex(TEXT("#164E63")); }
	inline FLinearColor OceanDark()       { return FromHex(TEXT("#183153")); }
	inline FLinearColor OceanBlue()       { return FromHex(TEXT("#2E6A96")); }
	inline FLinearColor OceanHighlight()  { return FromHex(TEXT("#48A9E6")); }
	inline FLinearColor Purple()          { return FromHex(TEXT("#9B5DE5")); }
	inline FLinearColor VioletHi()        { return FromHex(TEXT("#C77DFF")); }
	inline FLinearColor VioletDark()      { return FromHex(TEXT("#5E189C")); }
	inline FLinearColor PlumDeep()        { return FromHex(TEXT("#14071F")); }
	inline FLinearColor CoffeeDark()      { return FromHex(TEXT("#4A2C1D")); }
	inline FLinearColor CoffeeMid()       { return FromHex(TEXT("#8C5A3C")); }
	inline FLinearColor CoffeeLight()     { return FromHex(TEXT("#D9A773")); }
	inline FLinearColor Coral()           { return FromHex(TEXT("#FF7F50")); }
	inline FLinearColor Mint()            { return FromHex(TEXT("#5EEAD4")); }

	inline FLinearColor PillGreen()       { return FromHex(TEXT("#1E7E45")); }
	inline FLinearColor PillSky()         { return FromHex(TEXT("#147891")); }
	inline FLinearColor PillOrange()      { return FromHex(TEXT("#C84E06")); }
	inline FLinearColor PillRed()         { return FromHex(TEXT("#B81D3A")); }
	inline FLinearColor PillPurple()      { return FromHex(TEXT("#6E34B5")); }
	inline FLinearColor PillSlate()       { return FromHex(TEXT("#374663")); }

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
}

namespace ShiftSliceMargins
{
	// 9-Slice 归一化边距（源图尺寸与中心切片矩形）
	inline const FMargin DialogFrame(0.20833f);                              // 96x96, center (20,20,56,56)
	inline const FMargin DesktopIMFrame(0.1875f, 0.1875f, 0.3125f, 0.1250f); // 96x96, center (18,18,48,66) 保护右上 3 颗窗口按钮
	inline const FMargin PortraitBox(0.125f);                                // 64x64, center (8,8,48,48)
	inline const FMargin SpeechBubble(0.21875f, 0.1875f, 0.21875f, 0.25f);   // 64x64, center (14,12,36,36) 含右下尖角，仅卡牌内用
	inline const FMargin BubbleBox(0.1875f);                                 // 64x64, center (12,12,40,40) 无尾巴，配独立尖角
	inline const FMargin CardFrame(0.20f, 0.17308f, 0.20f, 0.17308f);        // 80x104, center (16,18,48,68)
	inline const FMargin ChipPill(0.25f, 0.30f, 0.25f, 0.30f);               // 32x20, center (8,6,16,8)
	inline const FMargin ConfirmBtn(0.21875f, 0.25f, 0.21875f, 0.3125f);     // 64x32, center (14,8,36,14)
	inline const FMargin Keycap(0.18182f, 0.54545f, 0.18182f, 0.36364f);     // 88x22, center (16,12,56,2) 锁死右上 LED 不拉伸
	inline const FMargin Badge(0.1875f, 0.25f, 0.1875f, 0.25f);              // 64x32, center (12,8,40,16)
	inline const FMargin GaugeTrack(0.16667f, 0.25f, 0.16667f, 0.25f);       // 48x24, center (8,6,32,12)
	inline const FMargin HUDStripTop(0.21875f, 0.25f, 0.21875f, 0.25f);      // 64x48, center (14,12,36,24)
	inline const FMargin ClockHousing(0.1875f, 0.25f, 0.1875f, 0.25f);       // 96x48, center (18,12,60,24)
	inline const FMargin ModalHeader(0.1875f, 0.25f, 0.1875f, 0.25f);        // 96x32, center (18,8,60,16)
	inline const FMargin DividerDashed(0.1875f, 0.33333f, 0.1875f, 0.50f);   // 64x6, center (12,2,40,1)
	inline const FMargin ChoiceBtn(0.16667f, 0.25f, 0.16667f, 0.25f);        // 96x48, center (16,12,64,24)
	inline const FMargin DarkVignette(0.375f);                               // 64x64, center (24,24,16,16)
}
