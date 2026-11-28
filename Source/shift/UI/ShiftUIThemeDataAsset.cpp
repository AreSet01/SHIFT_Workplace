#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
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

	static void TryLoadSound(TSoftObjectPtr<USoundBase>& SlotPtr, const TCHAR* AssetPath)
	{
		if (SlotPtr.IsNull() && AssetPath && AssetPath[0] != TEXT('\0'))
		{
			if (USoundBase* LoadedSound = LoadObject<USoundBase>(nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				SlotPtr = LoadedSound;
			}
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

	static bool IsAsciiAlphaNum(TCHAR C)
	{
		return (C >= TEXT('A') && C <= TEXT('Z'))
			|| (C >= TEXT('a') && C <= TEXT('z'))
			|| (C >= TEXT('0') && C <= TEXT('9'));
	}

	static bool ContainsAsciiWord(const FString& Haystack, const TCHAR* Word)
	{
		const int32 WordLen = Word ? FCString::Strlen(Word) : 0;
		if (WordLen <= 0 || Haystack.Len() < WordLen)
		{
			return false;
		}
		int32 SearchStart = 0;
		while (SearchStart <= Haystack.Len() - WordLen)
		{
			const int32 Idx = Haystack.Find(Word, ESearchCase::IgnoreCase, ESearchDir::FromStart, SearchStart);
			if (Idx == INDEX_NONE)
			{
				return false;
			}
			const bool bLeftOk = (Idx == 0) || !IsAsciiAlphaNum(Haystack[Idx - 1]);
			const int32 EndIdx = Idx + WordLen;
			const bool bRightOk = (EndIdx >= Haystack.Len()) || !IsAsciiAlphaNum(Haystack[EndIdx]);
			if (bLeftOk && bRightOk)
			{
				return true;
			}
			SearchStart = Idx + 1;
		}
		return false;
	}

	static bool ContainsHRTitle(const FString& Combined)
	{
		return ContainsAsciiWord(Combined, TEXT("HR")) ||
			ContainsAsciiWord(Combined, TEXT("Brenda")) ||
			Combined.Contains(TEXT("People Ops"), ESearchCase::IgnoreCase) ||
			Combined.Contains(TEXT("人事")) ||
			Combined.Contains(TEXT("行政"));
	}

	static bool ContainsBossTitle(const FString& Combined)
	{
		return ContainsAsciiWord(Combined, TEXT("Director")) ||
			ContainsAsciiWord(Combined, TEXT("Boss")) ||
			ContainsAsciiWord(Combined, TEXT("VP")) ||
			ContainsAsciiWord(Combined, TEXT("Vance")) ||
			Combined.Contains(TEXT("老板")) ||
			Combined.Contains(TEXT("总监")) ||
			Combined.Contains(TEXT("主管")) ||
			Combined.Contains(TEXT("组长")) ||
			Combined.Contains(TEXT("领导"));
	}

	static bool ContainsNonSeatedTitle(const FString& Combined)
	{
		return ContainsHRTitle(Combined) || ContainsBossTitle(Combined);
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

	// 1.1 英文比例像素字体
	if (!PixelFontAsset_EN)
	{
		PixelFontAsset_EN = LoadObject<UObject>(nullptr, TEXT("/Game/UI/Fonts/Font_ShiftPixel_EN.Font_ShiftPixel_EN"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!PixelFontAsset_EN)
	{
		PixelFontAsset_EN = LoadObject<UObject>(nullptr, TEXT("/Game/UI/Fonts/F_ShiftPixel_EN.F_ShiftPixel_EN"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	// 2. 角色头像 (7 张低锅常态 + 7 张高锅破防/暴怒态 = 14 张 128x128)
	TryLoadTexture(Spr_Me,               TEXT("/Game/UI/PixelArt/T_Spr_Me.T_Spr_Me"));
	TryLoadTexture(Spr_Me_HighBlame,     TEXT("/Game/UI/PixelArt/T_Spr_Me_High.T_Spr_Me_High"));
	TryLoadTexture(Spr_MeDark,           TEXT("/Game/UI/PixelArt/T_Spr_MeDark.T_Spr_MeDark"));
	TryLoadTexture(Spr_MeDark_HighBlame, TEXT("/Game/UI/PixelArt/T_Spr_MeDark_High.T_Spr_MeDark_High"));
	TryLoadTexture(Spr_Li,               TEXT("/Game/UI/PixelArt/T_Spr_Li.T_Spr_Li"));
	TryLoadTexture(Spr_Li_HighBlame,     TEXT("/Game/UI/PixelArt/T_Spr_Li_High.T_Spr_Li_High"));
	TryLoadTexture(Spr_Zhang,            TEXT("/Game/UI/PixelArt/T_Spr_Zhang.T_Spr_Zhang"));
	TryLoadTexture(Spr_Zhang_HighBlame,  TEXT("/Game/UI/PixelArt/T_Spr_Zhang_High.T_Spr_Zhang_High"));
	TryLoadTexture(Spr_Chen,             TEXT("/Game/UI/PixelArt/T_Spr_Chen.T_Spr_Chen"));
	TryLoadTexture(Spr_Chen_HighBlame,   TEXT("/Game/UI/PixelArt/T_Spr_Chen_High.T_Spr_Chen_High"));
	TryLoadTexture(Spr_Boss,             TEXT("/Game/UI/PixelArt/T_Spr_Boss.T_Spr_Boss"));
	TryLoadTexture(Spr_Boss_Angry,       TEXT("/Game/UI/PixelArt/T_Spr_Boss_Angry.T_Spr_Boss_Angry"));
	TryLoadTexture(Spr_HR,               TEXT("/Game/UI/PixelArt/T_Spr_HR.T_Spr_HR"));
	TryLoadTexture(Spr_HR_Angry,         TEXT("/Game/UI/PixelArt/T_Spr_HR_Angry.T_Spr_HR_Angry"));

	// 3. 语义图标 (9 张 + 3 张 16x16 迷你数值胶囊微图标)
	TryLoadTexture(Icon_San,             TEXT("/Game/UI/PixelArt/T_Icon_San.T_Icon_San"));
	TryLoadTexture(Icon_Blame,           TEXT("/Game/UI/PixelArt/T_Icon_Blame.T_Icon_Blame"));
	TryLoadTexture(Icon_KPI,             TEXT("/Game/UI/PixelArt/T_Icon_KPI.T_Icon_KPI"));
	TryLoadTexture(Icon_ShiftArrow,      TEXT("/Game/UI/PixelArt/T_Icon_ShiftArrow.T_Icon_ShiftArrow"));
	TryLoadTexture(Icon_Slacking,        TEXT("/Game/UI/PixelArt/T_Icon_Slacking.T_Icon_Slacking"));
	TryLoadTexture(Icon_ClockOut,        TEXT("/Game/UI/PixelArt/T_Icon_ClockOut.T_Icon_ClockOut"));
	TryLoadTexture(Icon_TargetCrosshair, TEXT("/Game/UI/PixelArt/T_Icon_TargetCrosshair.T_Icon_TargetCrosshair"));
	TryLoadTexture(Icon_BoomWarn,        TEXT("/Game/UI/PixelArt/T_Icon_BoomWarn.T_Icon_BoomWarn"));
	TryLoadTexture(Icon_CursorDown,      TEXT("/Game/UI/PixelArt/T_Icon_CursorDown.T_Icon_CursorDown"));
	TryLoadTexture(Icon_Chip_KPI,        TEXT("/Game/UI/PixelArt/T_Icon_Chip_KPI.T_Icon_Chip_KPI"));
	TryLoadTexture(Icon_Chip_San,        TEXT("/Game/UI/PixelArt/T_Icon_Chip_San.T_Icon_Chip_San"));
	TryLoadTexture(Icon_Chip_Blame,      TEXT("/Game/UI/PixelArt/T_Icon_Chip_Blame.T_Icon_Chip_Blame"));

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

	// 8.5 [V3.6] 逆转风漫画爆发特效贴图 (3 张)
	TryLoadTexture(VFX_ShiftStampBurst, TEXT("/Game/UI/PixelArt/T_VFX_ShiftStampBurst.T_VFX_ShiftStampBurst"));
	TryLoadTexture(VFX_ImpactLines_A,   TEXT("/Game/UI/PixelArt/T_VFX_ImpactLines_A.T_VFX_ImpactLines_A"));
	TryLoadTexture(VFX_ImpactLines_B,   TEXT("/Game/UI/PixelArt/T_VFX_ImpactLines_B.T_VFX_ImpactLines_B"));

	// 8.6 [V4] 14 张卡牌专属像素图标与选卡聚光压暗遮罩
	TryLoadTexture(UI_SpotlightScrim, TEXT("/Game/UI/PixelArt/T_UI_SpotlightScrim.T_UI_SpotlightScrim"));
	TryLoadTexture(UI_TitleLogo_Normal, TEXT("/Game/UI/PixelArt/T_UI_TitleLogo_Normal.T_UI_TitleLogo_Normal"));
	TryLoadTexture(UI_TitleLogo_Dark,   TEXT("/Game/UI/PixelArt/T_UI_TitleLogo_Dark.T_UI_TitleLogo_Dark"));
	TryLoadTexture(UI_TitleLogo_Normal_EN, TEXT("/Game/UI/PixelArt/T_UI_TitleLogo_Normal_EN.T_UI_TitleLogo_Normal_EN"));
	TryLoadTexture(UI_TitleLogo_Dark_EN,   TEXT("/Game/UI/PixelArt/T_UI_TitleLogo_Dark_EN.T_UI_TitleLogo_Dark_EN"));
	TryLoadTexture(Poster_Align_ZH, TEXT("/Game/Art/Stage3D/Textures/T_Poster_Align.T_Poster_Align"));
	TryLoadTexture(Poster_Align_EN, TEXT("/Game/Art/Stage3D/Textures/T_Poster_Align_EN.T_Poster_Align_EN"));
	TryLoadTexture(Poster_KPI_ZH,   TEXT("/Game/Art/Stage3D/Textures/T_Poster_KPI.T_Poster_KPI"));
	TryLoadTexture(Poster_KPI_EN,   TEXT("/Game/Art/Stage3D/Textures/T_Poster_KPI_EN.T_Poster_KPI_EN"));
	for (int32 CardNum = 1; CardNum <= 14; ++CardNum)
	{
		const FName CardKey(*FString::Printf(TEXT("card_%02d"), CardNum));
		TObjectPtr<UTexture2D>& SlotRef = CardIconMap.FindOrAdd(CardKey);
		if (!SlotRef)
		{
			const FString AssetPath = FString::Printf(TEXT("/Game/UI/PixelArt/T_Icon_Card%02d.T_Icon_Card%02d"), CardNum, CardNum);
			TryLoadTexture(SlotRef, *AssetPath);
		}

		TObjectPtr<UTexture2D>& BackSlotRef = CardIconBackMap.FindOrAdd(CardKey);
		if (!BackSlotRef)
		{
			const FString DarkAssetPath = FString::Printf(TEXT("/Game/UI/PixelArt/T_Icon_Card%02d_Dark.T_Icon_Card%02d_Dark"), CardNum, CardNum);
			TryLoadTexture(BackSlotRef, *DarkAssetPath);
		}
	}

	// 8.65 [V5] 17 个每日锦囊 1 对 1 专属 64x64 道具图标兜底加载
	struct FPerkIconBinding
	{
		const TCHAR* PerkId;
		const TCHAR* AssetPath;
	};
	static const FPerkIconBinding PerkBindings[] = {
		{ TEXT("perk_p_shift_kpi"),       TEXT("/Game/UI/PixelArt/T_Icon_Perk_Oscar.T_Icon_Perk_Oscar") },
		{ TEXT("perk_p_defuse_free"),     TEXT("/Game/UI/PixelArt/T_Icon_Perk_SlapCandy.T_Icon_Perk_SlapCandy") },
		{ TEXT("perk_p_honest_energy"),   TEXT("/Game/UI/PixelArt/T_Icon_Perk_RedFlower.T_Icon_Perk_RedFlower") },
		{ TEXT("perk_p_universal_talk"),  TEXT("/Game/UI/PixelArt/T_Icon_Perk_TalkBook.T_Icon_Perk_TalkBook") },
		{ TEXT("perk_p_privacy_screen"),  TEXT("/Game/UI/PixelArt/T_Icon_Perk_PrivacyFilm.T_Icon_Perk_PrivacyFilm") },
		{ TEXT("perk_p_big_drawer"),      TEXT("/Game/UI/PixelArt/T_Icon_Perk_BigDrawer.T_Icon_Perk_BigDrawer") },
		{ TEXT("perk_p_triple_coffee"),   TEXT("/Game/UI/PixelArt/T_Icon_Perk_TripleCoffee.T_Icon_Perk_TripleCoffee") },
		{ TEXT("perk_p_pie_master"),      TEXT("/Game/UI/PixelArt/T_Icon_Perk_PieMaster.T_Icon_Perk_PieMaster") },
		{ TEXT("perk_p_team_building"),   TEXT("/Game/UI/PixelArt/T_Icon_Perk_TeamTicket.T_Icon_Perk_TeamTicket") },
		{ TEXT("perk_p_thick_pot_paint"), TEXT("/Game/UI/PixelArt/T_Icon_Perk_PotPaint.T_Icon_Perk_PotPaint") },
		{ TEXT("perk_i_headstart_kpi"),   TEXT("/Game/UI/PixelArt/T_Icon_Perk_SprintShoe.T_Icon_Perk_SprintShoe") },
		{ TEXT("perk_i_boss_pie"),        TEXT("/Game/UI/PixelArt/T_Icon_Perk_BossPie.T_Icon_Perk_BossPie") },
		{ TEXT("perk_i_milk_tea"),        TEXT("/Game/UI/PixelArt/T_Icon_Perk_MilkTeaBox.T_Icon_Perk_MilkTeaBox") },
		{ TEXT("perk_i_delete_logs"),     TEXT("/Game/UI/PixelArt/T_Icon_Perk_Shredder.T_Icon_Perk_Shredder") },
		{ TEXT("perk_i_hr_recall"),       TEXT("/Game/UI/PixelArt/T_Icon_Perk_RecallHook.T_Icon_Perk_RecallHook") },
		{ TEXT("perk_i_overtime_sub"),    TEXT("/Game/UI/PixelArt/T_Icon_Perk_Extinguisher.T_Icon_Perk_Extinguisher") },
		{ TEXT("perk_i_red_bull"),        TEXT("/Game/UI/PixelArt/T_Icon_Perk_RedBullBox.T_Icon_Perk_RedBullBox") },
	};
	for (const FPerkIconBinding& B : PerkBindings)
	{
		TObjectPtr<UTexture2D>& PerkSlot = PerkIconMap.FindOrAdd(FName(B.PerkId));
		if (!PerkSlot)
		{
			TryLoadTexture(PerkSlot, B.AssetPath);
		}
	}

	// 8.7 [V4.3] 程序化 16-bit 像素+职场拟音全套音效兜底加载（/Game/Audio/SFX/*）
	TryLoadSound(SFX_CardPlay,       TEXT("/Game/Audio/SFX/SW_SFX_CardPlay.SW_SFX_CardPlay"));
	TryLoadSound(SFX_GlobalFlip,     TEXT("/Game/Audio/SFX/SW_SFX_GlobalFlip.SW_SFX_GlobalFlip"));
	TryLoadSound(SFX_CardFlipSingle, TEXT("/Game/Audio/SFX/SW_SFX_CardFlipSingle.SW_SFX_CardFlipSingle"));
	TryLoadSound(SFX_KeepReply,      TEXT("/Game/Audio/SFX/SW_SFX_KeepReply.SW_SFX_KeepReply"));
	TryLoadSound(SFX_Mismatch,       TEXT("/Game/Audio/SFX/SW_SFX_Mismatch.SW_SFX_Mismatch"));
	TryLoadSound(SFX_ShiftObjection, TEXT("/Game/Audio/SFX/SW_SFX_ShiftObjection.SW_SFX_ShiftObjection"));
	TryLoadSound(SFX_BlameHit,       TEXT("/Game/Audio/SFX/SW_SFX_BlameHit.SW_SFX_BlameHit"));
	TryLoadSound(SFX_ColleagueBoom,  TEXT("/Game/Audio/SFX/SW_SFX_ColleagueBoom.SW_SFX_ColleagueBoom"));
	TryLoadSound(SFX_CardDeal,       TEXT("/Game/Audio/SFX/SW_SFX_CardDeal.SW_SFX_CardDeal"));
	TryLoadSound(SFX_HandShuffle,    TEXT("/Game/Audio/SFX/SW_SFX_HandShuffle.SW_SFX_HandShuffle"));
	TryLoadSound(SFX_CardHover,      TEXT("/Game/Audio/SFX/SW_SFX_CardHover.SW_SFX_CardHover"));
	TryLoadSound(SFX_CardPickup,     TEXT("/Game/Audio/SFX/SW_SFX_CardPickup.SW_SFX_CardPickup"));
	TryLoadSound(SFX_IMNotify,       TEXT("/Game/Audio/SFX/SW_SFX_IMNotify.SW_SFX_IMNotify"));
	TryLoadSound(SFX_Backfire,       TEXT("/Game/Audio/SFX/SW_SFX_Backfire.SW_SFX_Backfire"));
	TryLoadSound(SFX_UIConfirm,      TEXT("/Game/Audio/SFX/SW_SFX_UIConfirm.SW_SFX_UIConfirm"));
	TryLoadSound(SFX_DayVictory,     TEXT("/Game/Audio/SFX/SW_SFX_DayVictory.SW_SFX_DayVictory"));
	TryLoadSound(SFX_GameOver,       TEXT("/Game/Audio/SFX/SW_SFX_GameOver.SW_SFX_GameOver"));
	TryLoadSound(SFX_ShiftCharge,    TEXT("/Game/Audio/SFX/SW_SFX_ShiftCharge.SW_SFX_ShiftCharge"));
	TryLoadSound(SFX_ComboBonus,     TEXT("/Game/Audio/SFX/SW_SFX_ComboBonus.SW_SFX_ComboBonus"));
}

USoundBase* UShiftUIThemeDataAsset::ResolveFeedbackSFX(EShiftFeedbackCue Cue) const
{
	switch (Cue)
	{
	case EShiftFeedbackCue::CardPlaySnap:       return SFX_CardPlay.IsNull() ? nullptr : SFX_CardPlay.LoadSynchronous();
	case EShiftFeedbackCue::GlobalFaceFlip:     return SFX_GlobalFlip.IsNull() ? nullptr : SFX_GlobalFlip.LoadSynchronous();
	case EShiftFeedbackCue::KeepReplyCommit:    return SFX_KeepReply.IsNull() ? nullptr : SFX_KeepReply.LoadSynchronous();
	case EShiftFeedbackCue::MismatchReject:     return SFX_Mismatch.IsNull() ? nullptr : SFX_Mismatch.LoadSynchronous();
	case EShiftFeedbackCue::ConfrontationShift: return SFX_ShiftObjection.IsNull() ? nullptr : SFX_ShiftObjection.LoadSynchronous();
	case EShiftFeedbackCue::BlameSpike:         return SFX_BlameHit.IsNull() ? nullptr : SFX_BlameHit.LoadSynchronous();
	case EShiftFeedbackCue::ColleagueBoom:      return SFX_ColleagueBoom.IsNull() ? nullptr : SFX_ColleagueBoom.LoadSynchronous();
	default:                                    return nullptr;
	}
}

USoundBase* UShiftUIThemeDataAsset::ResolveCardDealSFX(bool bIsFullShuffle) const
{
	if (bIsFullShuffle)
	{
		if (!SFX_HandShuffle.IsNull())
		{
			return SFX_HandShuffle.LoadSynchronous();
		}
		return SFX_GlobalFlip.IsNull() ? nullptr : SFX_GlobalFlip.LoadSynchronous();
	}
	return SFX_CardDeal.IsNull() ? nullptr : SFX_CardDeal.LoadSynchronous();
}

void UShiftUIThemeDataAsset::PlayFeedbackCueSFX(const UObject* WorldContextObject, const FShiftFeedbackCueData& CueData) const
{
	if (!WorldContextObject)
	{
		return;
	}

	// [V5] Balatro 式连准音高爬升（每连准 +1 半音，上限 +4 半音，无反噬时生效）
	const int32 PitchSteps = (!CueData.bIsBackfire && CueData.ComboCount >= 2)
		? FMath::Clamp(CueData.ComboCount - 1, 0, 4)
		: 0;
	const float ComboPitchMul = (PitchSteps > 0)
		? FMath::Pow(2.0f, static_cast<float>(PitchSteps) / 12.0f)
		: 1.0f;

	switch (CueData.Cue)
	{
	case EShiftFeedbackCue::CardPlaySnap:
		PlaySoundSlot2D(WorldContextObject, SFX_CardPlay, 0.92f, FMath::FRandRange(0.96f, 1.05f));
		break;

	case EShiftFeedbackCue::GlobalFaceFlip:
		PlaySoundSlot2D(WorldContextObject, SFX_GlobalFlip, 0.90f, CueData.bIsDarkTarget ? 0.92f : 1.06f);
		break;

	case EShiftFeedbackCue::KeepReplyCommit:
		if (CueData.bIsBackfire && !SFX_Backfire.IsNull())
		{
			PlaySoundSlot2D(WorldContextObject, SFX_Backfire, 0.92f, 1.0f);
		}
		else
		{
			const float BasePitch = CueData.bIsDarkTarget ? 1.04f : 1.0f;
			PlaySoundSlot2D(WorldContextObject, SFX_KeepReply, 0.92f, BasePitch * ComboPitchMul);
		}
		break;

	case EShiftFeedbackCue::MismatchReject:
		PlaySoundSlot2D(WorldContextObject, SFX_Mismatch, 0.95f, CueData.bIsBackfire ? 0.96f : 1.04f);
		break;

	case EShiftFeedbackCue::ConfrontationShift:
	{
		const float ChargeBoost = FMath::Clamp(CueData.ChargeAlpha, 0.0f, 1.0f);
		const float Vol = 1.0f + 0.16f * ChargeBoost;
		const float Pitch = ComboPitchMul * (1.0f - 0.05f * ChargeBoost);
		PlaySoundSlot2D(WorldContextObject, SFX_ShiftObjection, Vol, Pitch);
		break;
	}

	case EShiftFeedbackCue::BlameSpike:
		PlaySoundSlot2D(WorldContextObject, SFX_BlameHit, 0.82f, FMath::FRandRange(0.95f, 1.06f));
		break;

	case EShiftFeedbackCue::ColleagueBoom:
		PlaySoundSlot2D(WorldContextObject, SFX_ColleagueBoom, 1.0f, 1.0f);
		break;

	default:
		break;
	}
}

void UShiftUIThemeDataAsset::PlayModalOpenSFX(const UObject* WorldContextObject, EShiftModalType ModalType) const
{
	if (!WorldContextObject)
	{
		return;
	}

	switch (ModalType)
	{
	case EShiftModalType::Victory:
		PlaySoundSlot2D(WorldContextObject, SFX_DayVictory, 1.0f, 1.04f);
		break;

	case EShiftModalType::DaySummary:
		PlaySoundSlot2D(WorldContextObject, SFX_DayVictory, 0.82f, 0.96f);
		break;

	case EShiftModalType::GameOver_Dismissal:
	case EShiftModalType::GameOver_Overwork:
		PlaySoundSlot2D(WorldContextObject, SFX_GameOver, 0.95f, 1.0f);
		break;

	case EShiftModalType::GameIntro:
		PlaySoundSlot2D(WorldContextObject, SFX_UIConfirm, 0.72f, 0.98f);
		break;

	case EShiftModalType::ColleagueBoom:
	case EShiftModalType::None:
	default:
		// ColleagueBoom 已由 EShiftFeedbackCue::ColleagueBoom 播过警报爆炸音，避免重复叠加
		break;
	}
}

void UShiftUIThemeDataAsset::PlaySoundSlot2D(
	const UObject* WorldContextObject,
	const TSoftObjectPtr<USoundBase>& SoundSlot,
	float VolumeMultiplier,
	float PitchMultiplier) const
{
	if (!WorldContextObject || SoundSlot.IsNull())
	{
		return;
	}

	float MasterVolume = 1.0f;
	if (GEngine)
	{
		if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull))
		{
			if (const UGameInstance* GI = World->GetGameInstance())
			{
				if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
				{
					MasterVolume = GS->GetSFXVolume();
				}
			}
		}
	}

	const float EffectiveVolume = VolumeMultiplier * MasterVolume;
	if (EffectiveVolume <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	if (USoundBase* Sound = SoundSlot.LoadSynchronous())
	{
		UGameplayStatics::PlaySound2D(WorldContextObject, Sound, EffectiveVolume, PitchMultiplier);
	}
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

UObject* UShiftUIThemeDataAsset::GetActivePixelFont() const
{
	if (ShiftLoc::IsEN() && PixelFontAsset_EN)
	{
		return PixelFontAsset_EN.Get();
	}
	return PixelFontAsset.Get();
}

UTexture2D* UShiftUIThemeDataAsset::GetActiveTitleLogo(bool bDarkMode) const
{
	if (ShiftLoc::IsEN())
	{
		UTexture2D* EnLogo = bDarkMode ? UI_TitleLogo_Dark_EN.Get() : UI_TitleLogo_Normal_EN.Get();
		if (EnLogo)
		{
			return EnLogo;
		}
	}
	return bDarkMode ? UI_TitleLogo_Dark.Get() : UI_TitleLogo_Normal.Get();
}

EShiftColleagueId UShiftUIThemeDataAsset::ResolveSpeakerColleagueId(
	const FString& SpeakerName,
	const FString& SpeakerRole) const
{
	using namespace ShiftUIThemeInternal;

	const FString Combined = SpeakerName + TEXT(" ") + SpeakerRole;

	// 1. 优先精确匹配三位在座同事姓名/昵称与专属身份词（兼容中英文）
	if (Combined.Contains(TEXT("小李")) || Combined.Contains(TEXT("实习")) ||
		ContainsAsciiWord(Combined, TEXT("Leo")) || ContainsAsciiWord(Combined, TEXT("Intern")))
	{
		return EShiftColleagueId::Li;
	}
	if (Combined.Contains(TEXT("老张")) || Combined.Contains(TEXT("张哥")) || Combined.Contains(TEXT("外包")) ||
		ContainsAsciiWord(Combined, TEXT("Hank")) || ContainsAsciiWord(Combined, TEXT("Contractor")) || ContainsAsciiWord(Combined, TEXT("Vendor")))
	{
		return EShiftColleagueId::Zhang;
	}
	if (Combined.Contains(TEXT("陈哥")) || Combined.Contains(TEXT("王哥")) ||
		ContainsAsciiWord(Combined, TEXT("Chad")))
	{
		return EShiftColleagueId::Chen;
	}

	// 2. 排除明确的非在座高层与 HR/行政（防止如“产品总监”/“Product Director”被误判为陈哥/Chad）
	if (ContainsNonSeatedTitle(Combined))
	{
		return EShiftColleagueId::None;
	}

	// 3. 职级写“产品”/“Product”/“PM”兜底归属陈哥/Chad
	if (Combined.Contains(TEXT("产品")) ||
		ContainsAsciiWord(Combined, TEXT("Product")) ||
		ContainsAsciiWord(Combined, TEXT("PM")))
	{
		return EShiftColleagueId::Chen;
	}

	return EShiftColleagueId::None;
}

UTexture2D* UShiftUIThemeDataAsset::GetColleagueAvatar(EShiftColleagueId ColleagueId, bool bHighBlame) const
{
	switch (ColleagueId)
	{
	case EShiftColleagueId::Li:
		return (bHighBlame && Spr_Li_HighBlame) ? Spr_Li_HighBlame.Get() : Spr_Li.Get();
	case EShiftColleagueId::Zhang:
		return (bHighBlame && Spr_Zhang_HighBlame) ? Spr_Zhang_HighBlame.Get() : Spr_Zhang.Get();
	case EShiftColleagueId::Chen:
		return (bHighBlame && Spr_Chen_HighBlame) ? Spr_Chen_HighBlame.Get() : Spr_Chen.Get();
	default:
		return nullptr;
	}
}

UTexture2D* UShiftUIThemeDataAsset::GetPlayerAvatar(bool bDarkFace, bool bHighBlame) const
{
	if (bDarkFace)
	{
		return (bHighBlame && Spr_MeDark_HighBlame) ? Spr_MeDark_HighBlame.Get() : Spr_MeDark.Get();
	}
	return (bHighBlame && Spr_Me_HighBlame) ? Spr_Me_HighBlame.Get() : Spr_Me.Get();
}

UTexture2D* UShiftUIThemeDataAsset::ResolveSpeakerAvatar(
	const FString& SpeakerName,
	const FString& SpeakerRole,
	EShiftEventType FallbackType,
	bool bStressedOrAngry) const
{
	const EShiftColleagueId ColleagueId = ResolveSpeakerColleagueId(SpeakerName, SpeakerRole);
	if (ColleagueId != EShiftColleagueId::None)
	{
		if (UTexture2D* ColleagueTex = GetColleagueAvatar(ColleagueId, bStressedOrAngry))
		{
			return ColleagueTex;
		}
	}

	UTexture2D* BossTex = (bStressedOrAngry && Spr_Boss_Angry) ? Spr_Boss_Angry.Get() : Spr_Boss.Get();
	UTexture2D* HRTex   = (bStressedOrAngry && Spr_HR_Angry)   ? Spr_HR_Angry.Get()   : Spr_HR.Get();

	const FString Combined = SpeakerName + TEXT(" ") + SpeakerRole;
	if (ShiftUIThemeInternal::ContainsHRTitle(Combined))
	{
		return HRTex;
	}
	if (ShiftUIThemeInternal::ContainsBossTitle(Combined))
	{
		return BossTex;
	}

	switch (FallbackType)
	{
	case EShiftEventType::TypeB:
	{
		UTexture2D* ChenTex = GetColleagueAvatar(EShiftColleagueId::Chen, bStressedOrAngry);
		return ChenTex ? ChenTex : BossTex;
	}
	case EShiftEventType::TypeC:
		return HRTex ? HRTex : BossTex;
	case EShiftEventType::TypeA:
	default:
		return BossTex;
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
		if (AvatarTex == Spr_MeDark.Get() || AvatarTex == Spr_MeDark_HighBlame.Get())
		{
			return UI_PortraitBox_Dark.Get();
		}
		if (AvatarTex == Spr_Boss.Get() || AvatarTex == Spr_Boss_Angry.Get() ||
			AvatarTex == Spr_HR.Get() || AvatarTex == Spr_HR_Angry.Get())
		{
			return UI_PortraitBox_Boss.Get();
		}
		if (AvatarTex == Spr_Li.Get() || AvatarTex == Spr_Li_HighBlame.Get() ||
			AvatarTex == Spr_Zhang.Get() || AvatarTex == Spr_Zhang_HighBlame.Get() ||
			AvatarTex == Spr_Chen.Get() || AvatarTex == Spr_Chen_HighBlame.Get() ||
			AvatarTex == Spr_Me.Get() || AvatarTex == Spr_Me_HighBlame.Get())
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

UTexture2D* UShiftUIThemeDataAsset::ResolvePerkIcon(EShiftPerkIconType IconType) const
{
	switch (IconType)
	{
	case EShiftPerkIconType::KPI:             return Icon_KPI.Get();
	case EShiftPerkIconType::San:             return Icon_San.Get();
	case EShiftPerkIconType::Blame:           return Icon_Blame.Get();
	case EShiftPerkIconType::ShiftArrow:      return Icon_ShiftArrow.Get();
	case EShiftPerkIconType::Slacking:        return Icon_Slacking.Get();
	case EShiftPerkIconType::ClockOut:        return Icon_ClockOut.Get();
	case EShiftPerkIconType::TargetCrosshair: return Icon_TargetCrosshair.Get();
	case EShiftPerkIconType::BoomWarn:        return Icon_BoomWarn.Get();
	default:                                  return Icon_KPI.Get();
	}
}

UTexture2D* UShiftUIThemeDataAsset::ResolvePerkIconById(FName PerkId, EShiftPerkIconType FallbackIconType) const
{
	if (!PerkId.IsNone())
	{
		if (const TObjectPtr<UTexture2D>* Found = PerkIconMap.Find(PerkId); Found && Found->Get())
		{
			return Found->Get();
		}
	}
	return ResolvePerkIcon(FallbackIconType);
}

UTexture2D* UShiftUIThemeDataAsset::ResolveCardIcon(FName CardId, bool bBackSide) const
{
	auto LookupInMap = [](const TMap<FName, TObjectPtr<UTexture2D>>& Map, FName Key) -> UTexture2D*
	{
		if (Key.IsNone())
		{
			return nullptr;
		}
		if (const TObjectPtr<UTexture2D>* Found = Map.Find(Key); Found && Found->Get())
		{
			return Found->Get();
		}
		if (Key == FName(TEXT("stub_card_1")))
		{
			if (const TObjectPtr<UTexture2D>* Found = Map.Find(FName(TEXT("card_01"))); Found && Found->Get())
			{
				return Found->Get();
			}
		}
		else if (Key == FName(TEXT("stub_card_2")))
		{
			if (const TObjectPtr<UTexture2D>* Found = Map.Find(FName(TEXT("card_06"))); Found && Found->Get())
			{
				return Found->Get();
			}
		}
		return nullptr;
	};

	if (bBackSide)
	{
		if (UTexture2D* BackTex = LookupInMap(CardIconBackMap, CardId))
		{
			return BackTex;
		}
	}
	if (UTexture2D* FrontTex = LookupInMap(CardIconMap, CardId))
	{
		return FrontTex;
	}

	return Icon_KPI.Get();
}

UTexture2D* UShiftUIThemeDataAsset::GetChipIconKPI() const
{
	return Icon_Chip_KPI ? Icon_Chip_KPI.Get() : Icon_KPI.Get();
}

UTexture2D* UShiftUIThemeDataAsset::GetChipIconSan() const
{
	return Icon_Chip_San ? Icon_Chip_San.Get() : Icon_San.Get();
}

UTexture2D* UShiftUIThemeDataAsset::GetChipIconBlame() const
{
	return Icon_Chip_Blame ? Icon_Chip_Blame.Get() : Icon_Blame.Get();
}
