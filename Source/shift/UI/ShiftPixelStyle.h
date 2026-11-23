#pragma once

#include "CoreMinimal.h"
#include "Layout/Margin.h"

/**
 * 《Shift Happens》 V3 复古职场文具 × 像素漫画（Retro Corporate Stationery x Comic Pixel）
 * 零状态纯样式常量头：仅含 48 色色板、4 档 Zpix 清晰字号与标准 9-Slice 归一化边距常量。
 * 不含任何贴图加载、UMG 控件操作或重型 Slate 头文件依赖。
 */
namespace ShiftPixelStyle
{
	/** 将 sRGB 十六进制色值（如 "#161B2E"）精确转换为 UMG 线性空间 FLinearColor，杜绝 Gamma 发灰泛白 */
	inline FLinearColor FromHex(const TCHAR* Hex)
	{
		return Hex ? FLinearColor::FromSRGBColor(FColor::FromHex(Hex)) : FLinearColor::Transparent;
	}

	// =========================================================================
	// 1. Zpix 像素字体 4 档清晰字号栅格（全站严格对齐 9 / 12 / 15 / 18pt）
	// =========================================================================
	inline constexpr float FontSizeXS = 9.0f;
	inline constexpr float FontSizeSM = 12.0f;
	inline constexpr float FontSizeMD = 15.0f;
	inline constexpr float FontSizeLG = 18.0f;

	// =========================================================================
	// 2. V2/V3 复古职场文具 48 色主色板（与 ArtSource/Aseprite/Palette/shift_comic48.pal 1:1 同步）
	// =========================================================================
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
	// 3. 高饱和像素功能语义色
	// =========================================================================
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

	// 高对比像素胶囊专用深色底（保证白字 9pt 在任意浅/深背景上均锐利醒目）
	inline FLinearColor PillGreen()       { return FromHex(TEXT("#1E7E45")); }
	inline FLinearColor PillSky()         { return FromHex(TEXT("#147891")); }
	inline FLinearColor PillOrange()      { return FromHex(TEXT("#C84E06")); }
	inline FLinearColor PillRed()         { return FromHex(TEXT("#B81D3A")); }
	inline FLinearColor PillPurple()      { return FromHex(TEXT("#6E34B5")); }
	inline FLinearColor PillSlate()       { return FromHex(TEXT("#374663")); }

	// =========================================================================
	// 4. 卡牌、气泡、二段抉择与行动卡专属色板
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
}

/**
 * 标准 2x 统一像素网格 9-Slice 归一化边距常量（与 Aseprite NineSlice 切片中心严格对应）
 */
namespace ShiftSliceMargins
{
	/** T_UI_DialogFrame / _Dark / _Drop (96x96, center 20,20,56,56) */
	inline const FMargin DialogFrame(0.20833f);

	/** T_UI_DesktopIMFrame (96x96, center 18,18,48,66 -> 2x = 36/36/60/24px，保护右上 3 颗窗口按钮不被拉伸) */
	inline const FMargin DesktopIMFrame(0.1875f, 0.1875f, 0.3125f, 0.1250f);

	/** T_UI_PortraitBox_Normal / _Boss / _Dark (64x64, center 8,8,48,48 -> V4 4px 精致细框，40x40 卡片头像零压缩) */
	inline const FMargin PortraitBox(0.125f);

	/** T_UI_BubbleLight / T_UI_BubbleDark (64x64, center 14,12,36,36，自带右下角小尖角，专用于卡牌内部对话泡) */
	inline const FMargin SpeechBubble(0.21875f, 0.1875f, 0.21875f, 0.25f);

	/** T_UI_BubbleBoxLight / T_UI_BubbleBoxDark (64x64, center 12,12,40,40，无内置尾巴，配合独立指向尖角零双尾) */
	inline const FMargin BubbleBox(0.1875f);

	/** T_UI_CardFront / _Hover / Back / _Hover / EndCard / _Hover / EndCardSafe / _Hover (80x104, center 16,18,48,68) */
	inline const FMargin CardFrame(0.20f, 0.17308f, 0.20f, 0.17308f);

	/** T_UI_ChipPill (32x20, center 8,6,16,8) */
	inline const FMargin ChipPill(0.25f, 0.30f, 0.25f, 0.30f);

	/** T_UI_BtnConfirm (64x32, center 14,8,36,14) */
	inline const FMargin ConfirmBtn(0.21875f, 0.25f, 0.21875f, 0.3125f);

	/** T_UI_KeycapNormal / T_UI_KeycapDark (88x22 -> 176x44 @ 2x, center 16,12,56,2 -> LED 锁死右上未拉伸区，零纵向挤压) */
	inline const FMargin Keycap(0.18182f, 0.54545f, 0.18182f, 0.36364f);

	/** T_UI_BadgeNormal / T_UI_BadgeTarget (64x32 -> 128x64 @ 2x, center 12,8,40,16 -> 纤薄桌牌零压缩) */
	inline const FMargin Badge(0.1875f, 0.25f, 0.1875f, 0.25f);

	/** T_UI_GaugeTrack (48x24, center 8,6,32,12) */
	inline const FMargin GaugeTrack(0.16667f, 0.25f, 0.16667f, 0.25f);

	/** T_UI_HUDStripTop (64x48, center 14,12,36,24) */
	inline const FMargin HUDStripTop(0.21875f, 0.25f, 0.21875f, 0.25f);

	/** T_UI_ClockHousing (96x48, center 18,12,60,24) */
	inline const FMargin ClockHousing(0.1875f, 0.25f, 0.1875f, 0.25f);

	/** T_UI_ModalHeader / T_UI_ModalHeader_Danger (96x32, center 18,8,60,16) */
	inline const FMargin ModalHeader(0.1875f, 0.25f, 0.1875f, 0.25f);

	/** T_UI_DividerDashed (64x6, center 12,2,40,1) */
	inline const FMargin DividerDashed(0.1875f, 0.33333f, 0.1875f, 0.50f);

	/** T_UI_ChoiceKeep / T_UI_ChoiceShift (96x48, center 16,12,64,24) */
	inline const FMargin ChoiceBtn(0.16667f, 0.25f, 0.16667f, 0.25f);

	/** T_UI_DarkVignetteCorner (64x64, center 24,24,16,16) */
	inline const FMargin DarkVignette(0.375f);
}
