#include "UI/ShiftUIThemeDataAsset.h"
#include "Engine/Texture2D.h"
#include "UObject/Package.h"

namespace ShiftUIThemeInternal
{
	static void TryLoadTexture(TObjectPtr<UTexture2D>& SlotPtr, const TCHAR* AssetPath)
	{
		if (!SlotPtr && AssetPath && AssetPath[0] != TEXT('\0'))
		{
			SlotPtr = LoadObject<UTexture2D>(nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
	}

	static void TryLoadTextureWithFallback(TObjectPtr<UTexture2D>& SlotPtr, const TCHAR* PrimaryPath, const TCHAR* FallbackPath)
	{
		TryLoadTexture(SlotPtr, PrimaryPath);
		if (!SlotPtr)
		{
			TryLoadTexture(SlotPtr, FallbackPath);
		}
	}

	static bool ContainsNonSeatedTitle(const FString& Combined)
	{
		return Combined.Contains(TEXT("HR")) ||
			Combined.Contains(TEXT("人事")) ||
			Combined.Contains(TEXT("行政")) ||
			Combined.Contains(TEXT("老板")) ||
			Combined.Contains(TEXT("总监")) ||
			Combined.Contains(TEXT("主管")) ||
			Combined.Contains(TEXT("组长")) ||
			Combined.Contains(TEXT("领导"));
	}
}

void UShiftUIThemeDataAsset::EnsureDefaultAssetsLoaded()
{
	using namespace ShiftUIThemeInternal;

	// 1. 像素字体（依次尝试标准路径）
	if (!PixelFontAsset)
	{
		PixelFontAsset = LoadObject<UObject>(nullptr, TEXT("/Game/UI/Fonts/Font_ShiftPixel.Font_ShiftPixel"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!PixelFontAsset)
	{
		PixelFontAsset = LoadObject<UObject>(nullptr, TEXT("/Game/UI/Fonts/F_ShiftPixel.F_ShiftPixel"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!PixelFontAsset)
	{
		PixelFontAsset = LoadObject<UObject>(nullptr, TEXT("/Game/UI/Fonts/F_ShiftPixel_Font.F_ShiftPixel_Font"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	// 2. 角色头像 (7 张)
	TryLoadTexture(Spr_Me,     TEXT("/Game/UI/PixelArt/T_Spr_Me.T_Spr_Me"));
	TryLoadTexture(Spr_MeDark, TEXT("/Game/UI/PixelArt/T_Spr_MeDark.T_Spr_MeDark"));
	TryLoadTexture(Spr_Li,     TEXT("/Game/UI/PixelArt/T_Spr_Li.T_Spr_Li"));
	TryLoadTexture(Spr_Zhang,  TEXT("/Game/UI/PixelArt/T_Spr_Zhang.T_Spr_Zhang"));
	TryLoadTexture(Spr_Chen,   TEXT("/Game/UI/PixelArt/T_Spr_Chen.T_Spr_Chen"));
	TryLoadTexture(Spr_Boss,   TEXT("/Game/UI/PixelArt/T_Spr_Boss.T_Spr_Boss"));
	TryLoadTexture(Spr_HR,     TEXT("/Game/UI/PixelArt/T_Spr_HR.T_Spr_HR"));

	// 3. 语义图标 (9 张)
	TryLoadTexture(Icon_San,             TEXT("/Game/UI/PixelArt/T_Icon_San.T_Icon_San"));
	TryLoadTexture(Icon_Blame,           TEXT("/Game/UI/PixelArt/T_Icon_Blame.T_Icon_Blame"));
	TryLoadTexture(Icon_KPI,             TEXT("/Game/UI/PixelArt/T_Icon_KPI.T_Icon_KPI"));
	TryLoadTexture(Icon_ShiftArrow,      TEXT("/Game/UI/PixelArt/T_Icon_ShiftArrow.T_Icon_ShiftArrow"));
	TryLoadTexture(Icon_Slacking,        TEXT("/Game/UI/PixelArt/T_Icon_Slacking.T_Icon_Slacking"));
	TryLoadTexture(Icon_ClockOut,        TEXT("/Game/UI/PixelArt/T_Icon_ClockOut.T_Icon_ClockOut"));
	TryLoadTexture(Icon_TargetCrosshair, TEXT("/Game/UI/PixelArt/T_Icon_TargetCrosshair.T_Icon_TargetCrosshair"));
	TryLoadTexture(Icon_BoomWarn,        TEXT("/Game/UI/PixelArt/T_Icon_BoomWarn.T_Icon_BoomWarn"));
	TryLoadTexture(Icon_CursorDown,      TEXT("/Game/UI/PixelArt/T_Icon_CursorDown.T_Icon_CursorDown"));

	// 4. 面板外壳与暗角 (9 张存量 + 1 张 V3 桌面电脑职聊弹窗)
	TryLoadTexture(UI_HUDStripTop,        TEXT("/Game/UI/PixelArt/T_UI_HUDStripTop.T_UI_HUDStripTop"));
	TryLoadTexture(UI_GaugeTrack,         TEXT("/Game/UI/PixelArt/T_UI_GaugeTrack.T_UI_GaugeTrack"));
	TryLoadTexture(UI_ClockHousing,       TEXT("/Game/UI/PixelArt/T_UI_ClockHousing.T_UI_ClockHousing"));
	TryLoadTexture(UI_DialogFrame,        TEXT("/Game/UI/PixelArt/T_UI_DialogFrame.T_UI_DialogFrame"));
	TryLoadTexture(UI_DialogFrame_Dark,   TEXT("/Game/UI/PixelArt/T_UI_DialogFrame_Dark.T_UI_DialogFrame_Dark"));
	TryLoadTexture(UI_DialogFrame_Drop,   TEXT("/Game/UI/PixelArt/T_UI_DialogFrame_Drop.T_UI_DialogFrame_Drop"));
	TryLoadTexture(UI_ModalHeader,        TEXT("/Game/UI/PixelArt/T_UI_ModalHeader.T_UI_ModalHeader"));
	TryLoadTexture(UI_ModalHeader_Danger, TEXT("/Game/UI/PixelArt/T_UI_ModalHeader_Danger.T_UI_ModalHeader_Danger"));
	TryLoadTexture(UI_DarkVignetteCorner, TEXT("/Game/UI/PixelArt/T_UI_DarkVignetteCorner.T_UI_DarkVignetteCorner"));
	TryLoadTexture(UI_DesktopIMFrame,     TEXT("/Game/UI/PixelArt/T_UI_DesktopIMFrame.T_UI_DesktopIMFrame"));

	// 5. 相框、对白气泡与指向尖角 (5 张存量 + 2 张 V3 尖角)
	TryLoadTexture(UI_PortraitBox_Normal, TEXT("/Game/UI/PixelArt/T_UI_PortraitBox_Normal.T_UI_PortraitBox_Normal"));
	TryLoadTexture(UI_PortraitBox_Boss,   TEXT("/Game/UI/PixelArt/T_UI_PortraitBox_Boss.T_UI_PortraitBox_Boss"));
	TryLoadTexture(UI_PortraitBox_Dark,   TEXT("/Game/UI/PixelArt/T_UI_PortraitBox_Dark.T_UI_PortraitBox_Dark"));
	TryLoadTexture(UI_BubbleLight,        TEXT("/Game/UI/PixelArt/T_UI_BubbleLight.T_UI_BubbleLight"));
	TryLoadTexture(UI_BubbleDark,         TEXT("/Game/UI/PixelArt/T_UI_BubbleDark.T_UI_BubbleDark"));
	TryLoadTextureWithFallback(
		UI_BubbleBoxLight,
		TEXT("/Game/UI/PixelArt/T_UI_BubbleBoxLight.T_UI_BubbleBoxLight"),
		TEXT("/Game/UI/PixelArt/T_UI_BubbleLight.T_UI_BubbleLight"));
	TryLoadTextureWithFallback(
		UI_BubbleBoxDark,
		TEXT("/Game/UI/PixelArt/T_UI_BubbleBoxDark.T_UI_BubbleBoxDark"),
		TEXT("/Game/UI/PixelArt/T_UI_BubbleDark.T_UI_BubbleDark"));
	TryLoadTextureWithFallback(
		UI_BubbleTail_Left,
		TEXT("/Game/UI/PixelArt/T_UI_BubbleTail_L.T_UI_BubbleTail_L"),
		TEXT("/Game/UI/PixelArt/T_UI_BubbleTail_Left.T_UI_BubbleTail_Left"));
	TryLoadTextureWithFallback(
		UI_BubbleTail_Right,
		TEXT("/Game/UI/PixelArt/T_UI_BubbleTail_R.T_UI_BubbleTail_R"),
		TEXT("/Game/UI/PixelArt/T_UI_BubbleTail_Right.T_UI_BubbleTail_Right"));
	TryLoadTexture(UI_BubbleTail_TopLeft, TEXT("/Game/UI/PixelArt/T_UI_BubbleTail_TL.T_UI_BubbleTail_TL"));

	// 6. 卡牌与打卡票 (8 张，含悬停态)
	TryLoadTexture(UI_CardFront,         TEXT("/Game/UI/PixelArt/T_UI_CardFront.T_UI_CardFront"));
	TryLoadTexture(UI_CardFront_Hover,   TEXT("/Game/UI/PixelArt/T_UI_CardFront_Hover.T_UI_CardFront_Hover"));
	TryLoadTexture(UI_CardBack,          TEXT("/Game/UI/PixelArt/T_UI_CardBack.T_UI_CardBack"));
	TryLoadTexture(UI_CardBack_Hover,    TEXT("/Game/UI/PixelArt/T_UI_CardBack_Hover.T_UI_CardBack_Hover"));
	TryLoadTexture(UI_EndCard,           TEXT("/Game/UI/PixelArt/T_UI_EndCard.T_UI_EndCard"));
	TryLoadTexture(UI_EndCard_Hover,     TEXT("/Game/UI/PixelArt/T_UI_EndCard_Hover.T_UI_EndCard_Hover"));
	TryLoadTexture(UI_EndCardSafe,       TEXT("/Game/UI/PixelArt/T_UI_EndCardSafe.T_UI_EndCardSafe"));
	TryLoadTexture(UI_EndCardSafe_Hover, TEXT("/Game/UI/PixelArt/T_UI_EndCardSafe_Hover.T_UI_EndCardSafe_Hover"));

	// 7. 按钮、键帽、工牌与胶囊 (9 张)
	TryLoadTexture(UI_ChoiceKeep,    TEXT("/Game/UI/PixelArt/T_UI_ChoiceKeep.T_UI_ChoiceKeep"));
	TryLoadTexture(UI_ChoiceShift,   TEXT("/Game/UI/PixelArt/T_UI_ChoiceShift.T_UI_ChoiceShift"));
	TryLoadTexture(UI_BtnConfirm,    TEXT("/Game/UI/PixelArt/T_UI_BtnConfirm.T_UI_BtnConfirm"));
	TryLoadTexture(UI_KeycapNormal,  TEXT("/Game/UI/PixelArt/T_UI_KeycapNormal.T_UI_KeycapNormal"));
	TryLoadTexture(UI_KeycapDark,    TEXT("/Game/UI/PixelArt/T_UI_KeycapDark.T_UI_KeycapDark"));
	TryLoadTexture(UI_BadgeNormal,   TEXT("/Game/UI/PixelArt/T_UI_BadgeNormal.T_UI_BadgeNormal"));
	TryLoadTexture(UI_BadgeTarget,   TEXT("/Game/UI/PixelArt/T_UI_BadgeTarget.T_UI_BadgeTarget"));
	TryLoadTexture(UI_ChipPill,      TEXT("/Game/UI/PixelArt/T_UI_ChipPill.T_UI_ChipPill"));
	TryLoadTexture(UI_DividerDashed, TEXT("/Game/UI/PixelArt/T_UI_DividerDashed.T_UI_DividerDashed"));

	// 8. LED 仪表格、阶段灯与迷你黑锅 (11 张)
	TryLoadTexture(UI_Pip_Energy,    TEXT("/Game/UI/PixelArt/T_UI_Pip_Energy.T_UI_Pip_Energy"));
	TryLoadTexture(UI_Pip_Blame,     TEXT("/Game/UI/PixelArt/T_UI_Pip_Blame.T_UI_Pip_Blame"));
	TryLoadTexture(UI_Pip_BlameCrit, TEXT("/Game/UI/PixelArt/T_UI_Pip_BlameCrit.T_UI_Pip_BlameCrit"));
	TryLoadTexture(UI_Pip_KPI,       TEXT("/Game/UI/PixelArt/T_UI_Pip_KPI.T_UI_Pip_KPI"));
	TryLoadTexture(UI_Pip_Empty,     TEXT("/Game/UI/PixelArt/T_UI_Pip_Empty.T_UI_Pip_Empty"));
	TryLoadTexture(UI_PhaseDot_Done, TEXT("/Game/UI/PixelArt/T_UI_PhaseDot_Done.T_UI_PhaseDot_Done"));
	TryLoadTexture(UI_PhaseDot_Now,  TEXT("/Game/UI/PixelArt/T_UI_PhaseDot_Now.T_UI_PhaseDot_Now"));
	TryLoadTexture(UI_PhaseDot_Todo, TEXT("/Game/UI/PixelArt/T_UI_PhaseDot_Todo.T_UI_PhaseDot_Todo"));
	TryLoadTexture(UI_MiniPot_On,    TEXT("/Game/UI/PixelArt/T_UI_MiniPot_On.T_UI_MiniPot_On"));
	TryLoadTexture(UI_MiniPot_Warn,  TEXT("/Game/UI/PixelArt/T_UI_MiniPot_Warn.T_UI_MiniPot_Warn"));
	TryLoadTexture(UI_MiniPot_Empty, TEXT("/Game/UI/PixelArt/T_UI_MiniPot_Empty.T_UI_MiniPot_Empty"));
}

UShiftUIThemeDataAsset* UShiftUIThemeDataAsset::LoadOrCreateDefaultTheme(UObject* Outer)
{
	UShiftUIThemeDataAsset* Theme = LoadObject<UShiftUIThemeDataAsset>(
		nullptr,
		TEXT("/Game/Blueprint/UI/DA_ShiftUITheme.DA_ShiftUITheme"),
		nullptr,
		LOAD_NoWarn | LOAD_Quiet);
	if (!Theme)
	{
		Theme = NewObject<UShiftUIThemeDataAsset>(Outer ? Outer : GetTransientPackage());
	}
	if (Theme)
	{
		Theme->EnsureDefaultAssetsLoaded();
	}
	return Theme;
}

EShiftColleagueId UShiftUIThemeDataAsset::ResolveSpeakerColleagueId(
	const FString& SpeakerName,
	const FString& SpeakerRole) const
{
	const FString Combined = SpeakerName + TEXT(" ") + SpeakerRole;

	// 1. 优先精确匹配三位在座同事姓名/昵称与专属身份词
	if (Combined.Contains(TEXT("小李")) || Combined.Contains(TEXT("实习")))
	{
		return EShiftColleagueId::Li;
	}
	if (Combined.Contains(TEXT("老张")) || Combined.Contains(TEXT("张哥")) || Combined.Contains(TEXT("外包")))
	{
		return EShiftColleagueId::Zhang;
	}
	if (Combined.Contains(TEXT("陈哥")) || Combined.Contains(TEXT("王哥")))
	{
		return EShiftColleagueId::Chen;
	}

	// 2. 排除明确的非在座高层与 HR/行政（防止如“产品总监”被误判为陈哥）
	if (ShiftUIThemeInternal::ContainsNonSeatedTitle(Combined))
	{
		return EShiftColleagueId::None;
	}

	// 3. 职级写“产品”（如“产品经理”）兜底归属陈哥
	if (Combined.Contains(TEXT("产品")))
	{
		return EShiftColleagueId::Chen;
	}

	return EShiftColleagueId::None;
}

UTexture2D* UShiftUIThemeDataAsset::GetColleagueAvatar(EShiftColleagueId ColleagueId) const
{
	switch (ColleagueId)
	{
	case EShiftColleagueId::Li:    return Spr_Li.Get();
	case EShiftColleagueId::Zhang: return Spr_Zhang.Get();
	case EShiftColleagueId::Chen:  return Spr_Chen.Get();
	default: return nullptr;
	}
}

UTexture2D* UShiftUIThemeDataAsset::ResolveSpeakerAvatar(
	const FString& SpeakerName,
	const FString& SpeakerRole,
	EShiftEventType FallbackType) const
{
	const EShiftColleagueId ColleagueId = ResolveSpeakerColleagueId(SpeakerName, SpeakerRole);
	if (ColleagueId != EShiftColleagueId::None)
	{
		if (UTexture2D* ColleagueTex = GetColleagueAvatar(ColleagueId))
		{
			return ColleagueTex;
		}
	}

	const FString Combined = SpeakerName + TEXT(" ") + SpeakerRole;
	if (Combined.Contains(TEXT("HR")) || Combined.Contains(TEXT("人事")) || Combined.Contains(TEXT("行政")))
	{
		return Spr_HR.Get();
	}
	if (Combined.Contains(TEXT("老板")) || Combined.Contains(TEXT("总监")) || Combined.Contains(TEXT("主管")) ||
		Combined.Contains(TEXT("组长")) || Combined.Contains(TEXT("领导")))
	{
		return Spr_Boss.Get();
	}

	switch (FallbackType)
	{
	case EShiftEventType::TypeB: return Spr_Chen ? Spr_Chen.Get() : Spr_Boss.Get();
	case EShiftEventType::TypeC: return Spr_HR ? Spr_HR.Get() : Spr_Boss.Get();
	case EShiftEventType::TypeA:
	default: return Spr_Boss.Get();
	}
}

UTexture2D* UShiftUIThemeDataAsset::ResolveSpeakerPortraitFrame(
	const FString& SpeakerName,
	const FString& SpeakerRole,
	EShiftEventType FallbackType,
	const UTexture2D* AvatarTex) const
{
	if (AvatarTex)
	{
		if (AvatarTex == Spr_MeDark.Get())
		{
			return UI_PortraitBox_Dark.Get();
		}
		if (AvatarTex == Spr_Boss.Get() || AvatarTex == Spr_HR.Get())
		{
			return UI_PortraitBox_Boss.Get();
		}
		if (AvatarTex == Spr_Li.Get() || AvatarTex == Spr_Zhang.Get() ||
			AvatarTex == Spr_Chen.Get() || AvatarTex == Spr_Me.Get())
		{
			return UI_PortraitBox_Normal.Get();
		}
	}

	if (ResolveSpeakerColleagueId(SpeakerName, SpeakerRole) != EShiftColleagueId::None)
	{
		return UI_PortraitBox_Normal.Get();
	}

	const FString Combined = SpeakerName + TEXT(" ") + SpeakerRole;
	if (ShiftUIThemeInternal::ContainsNonSeatedTitle(Combined))
	{
		return UI_PortraitBox_Boss.Get();
	}

	return (FallbackType == EShiftEventType::TypeB)
		? UI_PortraitBox_Normal.Get()
		: UI_PortraitBox_Boss.Get();
}
