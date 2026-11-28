#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ShiftTypes.h"
#include "ShiftUIThemeDataAsset.generated.h"

class USoundBase;
class UTexture2D;

/**
 * 《Shift Happens》 V3 全局像素 UI 主题数据资产（对应 Content/Blueprint/UI/DA_ShiftUITheme）：
 * 集中托管全部像素贴图（58 张存量含 EndCard Hover + 3 张 V3 增量）与像素字体，
 * 并提供路径自动回退加载、在座同事身份解析与发言人头像/相框解析。
 */
UCLASS(BlueprintType)
class SHIFT_API UShiftUIThemeDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// =========================================================================
	// 1. 像素字体
	// =========================================================================

	/** 像素字体资产（UFont 或 UFontFace，默认回退 /Game/UI/Fonts/Font_ShiftPixel） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Font")
	TObjectPtr<UObject> PixelFontAsset;

	/** 英文比例像素字体资产（默认回退 /Game/UI/Fonts/Font_ShiftPixel_EN 或 F_ShiftPixel_EN） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Font")
	TObjectPtr<UObject> PixelFontAsset_EN;

	// =========================================================================
	// 2. 角色头像 (7 张低锅常态 + 7 张高锅破防/暴怒态 = 14 张 128x128)
	// =========================================================================

	static constexpr int32 ColleagueHighBlameThreshold = 2;
	static constexpr int32 PlayerHighBlameThreshold = 4;

	static bool IsColleagueHighBlame(int32 CurrentBlame, bool bIsLeaves = false)
	{
		return bIsLeaves || CurrentBlame >= ColleagueHighBlameThreshold;
	}

	static bool IsPlayerHighBlame(int32 PlayerBlame)
	{
		return PlayerBlame >= PlayerHighBlameThreshold;
	}

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Me;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Me_HighBlame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_MeDark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_MeDark_HighBlame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Li;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Li_HighBlame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Zhang;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Zhang_HighBlame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Chen;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Chen_HighBlame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Boss;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Boss_Angry;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_HR;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_HR_Angry;

	// =========================================================================
	// 3. 语义图标 (9 张)
	// =========================================================================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_San;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_Blame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_KPI;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_ShiftArrow;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_Slacking;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_ClockOut;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_TargetCrosshair;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_BoomWarn;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_CursorDown;

	/** [V5] 卡牌 14~16px 迷你数值胶囊专用 16x16 清晰像素微图标（防止 64x64 图标 Nearest 缩糊丢点） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_Chip_KPI;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_Chip_San;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_Chip_Blame;

	/** [V4/V5 图标化卡牌] 14 张卡牌表态专属 64x64 像素图标映射（按 CardId 索引：card_01 ~ card_14） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|CardIcons")
	TMap<FName, TObjectPtr<UTexture2D>> CardIconMap;

	/** [V5 翻面双图] 14 张卡牌里态专属 64x64 暗黑变体像素图标映射（按 CardId 索引：card_01 ~ card_14） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|CardIcons")
	TMap<FName, TObjectPtr<UTexture2D>> CardIconBackMap;

	/** [V5 每日锦囊] 17 个每日锦囊 1 对 1 专属 64x64 职场道具图标映射（按 PerkId 索引） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|PerkIcons")
	TMap<FName, TObjectPtr<UTexture2D>> PerkIconMap;

	/** [V4 聚光焦点] 选卡阶段压暗办公室背景的柔边聚光遮罩（护住左下 3D 显示器与正中白板） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|VFX")
	TObjectPtr<UTexture2D> UI_SpotlightScrim;

	/** 开始标题界面双面像素 Logo：表·老实态《我爱上班》（640x240 @ 2x） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|TitleScreen")
	TObjectPtr<UTexture2D> UI_TitleLogo_Normal;

	/** 开始标题界面双面像素 Logo：里·腹黑态《谁爱上谁上！》（640x240 @ 2x） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|TitleScreen")
	TObjectPtr<UTexture2D> UI_TitleLogo_Dark;

	/** 开始标题界面英文双面像素 Logo：表·老实态 "LIVE TO WORK"（640x240 @ 2x） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|TitleScreen")
	TObjectPtr<UTexture2D> UI_TitleLogo_Normal_EN;

	/** 开始标题界面英文双面像素 Logo：里·腹黑态 "NOT MY JOB!"（640x240 @ 2x） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|TitleScreen")
	TObjectPtr<UTexture2D> UI_TitleLogo_Dark_EN;

	/** 3D 办公室墙面海报贴图（中英文动态切换） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Stage3D")
	TObjectPtr<UTexture2D> Poster_Align_ZH;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Stage3D")
	TObjectPtr<UTexture2D> Poster_Align_EN;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Stage3D")
	TObjectPtr<UTexture2D> Poster_KPI_ZH;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Stage3D")
	TObjectPtr<UTexture2D> Poster_KPI_EN;

	// =========================================================================
	// 4. 面板外壳与暗角 (9 张存量 + 1 张 V3 桌面电脑职聊弹窗)
	// =========================================================================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_HUDStripTop;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_GaugeTrack;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_ClockHousing;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_DialogFrame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_DialogFrame_Dark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_DialogFrame_Drop;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_ModalHeader;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_ModalHeader_Danger;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_DarkVignetteCorner;

	/** [V3 新增] 玩家桌面电脑职聊弹窗外壳 9-Slice（空时调用方可回退 UI_DialogFrame + DialogFrame 边距） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_DesktopIMFrame;

	// =========================================================================
	// 5. 相框、对白气泡与指向尖角 (5 张存量 + 2 张 V3 尖角)
	// =========================================================================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_PortraitBox_Normal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_PortraitBox_Boss;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_PortraitBox_Dark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleLight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleDark;

	/** [V3.3 新增] 无尾巴暖米对话气泡 9-Slice（用于可切换左右/上左尖角的场景气泡、职聊与单气泡回复，彻底杜绝双尾巴） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleBoxLight;

	/** [V3.3 新增] 无尾巴暗紫红对话气泡 9-Slice（二段交锋/腹黑单气泡专用，彻底杜绝双尾巴） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleBoxDark;

	/** [V3 新增] 漫画气泡左下指向尖角（左侧同事向右上方延展时显示） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleTail_Left;

	/** [V3 新增] 漫画气泡右下指向尖角（右侧同事向左上方延展时显示） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleTail_Right;

	/** [V3.3 新增] 漫画气泡左上指向尖角（职聊窗中来信气泡指向上方老板/HR 头像） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleTail_TopLeft;

	// =========================================================================
	// 6. 卡牌与打卡票 (8 张，含摸鱼/下班打卡票悬停高光态)
	// =========================================================================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards")
	TObjectPtr<UTexture2D> UI_CardFront;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards")
	TObjectPtr<UTexture2D> UI_CardFront_Hover;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards")
	TObjectPtr<UTexture2D> UI_CardBack;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards")
	TObjectPtr<UTexture2D> UI_CardBack_Hover;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards")
	TObjectPtr<UTexture2D> UI_EndCard;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards")
	TObjectPtr<UTexture2D> UI_EndCard_Hover;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards")
	TObjectPtr<UTexture2D> UI_EndCardSafe;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards")
	TObjectPtr<UTexture2D> UI_EndCardSafe_Hover;

	// =========================================================================
	// 7. 按钮、键帽、工牌与胶囊 (9 张)
	// =========================================================================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_ChoiceKeep;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_ChoiceShift;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_BtnConfirm;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_KeycapNormal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_KeycapDark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_BadgeNormal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_BadgeTarget;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_ChipPill;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls")
	TObjectPtr<UTexture2D> UI_DividerDashed;

	// =========================================================================
	// 8. LED 仪表格、阶段灯与迷你黑锅 (11 张)
	// =========================================================================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_Pip_Energy;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_Pip_Blame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_Pip_BlameCrit;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_Pip_KPI;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_Pip_Empty;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_PhaseDot_Done;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_PhaseDot_Now;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_PhaseDot_Todo;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_MiniPot_On;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_MiniPot_Warn;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters")
	TObjectPtr<UTexture2D> UI_MiniPot_Empty;

	// =========================================================================
	// 8.5 [V3.6] 逆转风漫画爆发特效贴图 (3 张) 与可选分级音效预留槽 (7 槽)
	// =========================================================================

	/** 锯齿漫画爆发印章底板（360x176 @ 2x，明黄内芯 + 炽红尖刺 + 粗黑描边） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|VFX")
	TObjectPtr<UTexture2D> VFX_ShiftStampBurst;

	/** 全屏外圈像素漫画集中线 A 帧（320x180 @ 2x，中央透明不遮挡角色与白板） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|VFX")
	TObjectPtr<UTexture2D> VFX_ImpactLines_A;

	/** 全屏外圈像素漫画集中线 B 帧（320x180 @ 2x，与 A 帧高速交替） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|VFX")
	TObjectPtr<UTexture2D> VFX_ImpactLines_B;

	/** 可选音效：切题出牌递交 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardPlay;

	/** 可选音效：全局 SHIFT 翻面洗牌 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_GlobalFlip;

	/** 可选音效：二段顺着说确认 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_KeepReply;

	/** 可选音效：答非所问 / 目标离场拦截 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_Mismatch;

	/** 可选音效：二段 SHIFT 逆转拍桌爆发 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_ShiftObjection;

	/** 可选音效：同事甩锅命中 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_BlameHit;

	/** 可选音效：同事爆煲警报 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_ColleagueBoom;

	/** [V4.2] 可选音效：每阶段补抽新牌 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardDeal;

	/** [V4.2] 可选音效：摸鱼 / 新一天整手重洗 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_HandShuffle;

	/** [V4.3] 可选音效：右键/双击单张翻牌 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardFlipSingle;

	/** [V4.3] 可选音效：鼠标悬停手牌微触感 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardHover;

	/** [V4.3] 可选音效：拖拽拿起手牌 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardPickup;

	/** [V4.3] 可选音效：桌面职聊 IM 新消息提示音 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_IMNotify;

	/** [V4.3] 可选音效：变脸/顺着说踩坑反噬喜剧滑音 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_Backfire;

	/** [V4.3] 可选音效：弹窗确认 / 每日锦囊拾取确认 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_UIConfirm;

	/** [V4.3] 可选音效：单日下班结算 / 周五通关胜利号角 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_DayVictory;

	/** [V4.3] 可选音效：被开除 / 过劳结局哀乐 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_GameOver;

	/** [V5] 可选音效：二段 [SHIFT] 长按蓄力上升嗡鸣 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_ShiftCharge;

	/** [V5] 可选音效：每满 3 连顺风轻奖励清脆琶音 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_ComboBonus;

	/** 按反馈分级解析可选音效（未配置时返回 nullptr，静默跳过） */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme|Audio")
	USoundBase* ResolveFeedbackSFX(EShiftFeedbackCue Cue) const;

	/** [V4.2] 解析发牌 / 整手重洗可选音效（未配置时返回 nullptr，静默跳过） */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme|Audio")
	USoundBase* ResolveCardDealSFX(bool bIsFullShuffle) const;

	/** [V4.3] 播放完整分级反馈音效（结合正反面/反噬语义与微音高变化） */
	void PlayFeedbackCueSFX(const UObject* WorldContextObject, const FShiftFeedbackCueData& CueData) const;

	/** [V4.3] 播放模态弹窗弹出音效（同事爆煲已由 Cue 播放，不重复触发） */
	void PlayModalOpenSFX(const UObject* WorldContextObject, EShiftModalType ModalType) const;

	/** [V4.3] 通用 2D 软引用槽位播放（空槽静默跳过） */
	void PlaySoundSlot2D(
		const UObject* WorldContextObject,
		const TSoftObjectPtr<USoundBase>& SoundSlot,
		float VolumeMultiplier = 1.0f,
		float PitchMultiplier = 1.0f) const;

	// =========================================================================
	// 9. 兜底加载与发言人解析 API
	// =========================================================================

	/** 对任意未配置的贴图与字体槽位按标准 /Game/UI/* 路径静默回退加载 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Theme")
	void EnsureDefaultAssetsLoaded();

	/** 尝试加载 /Game/Blueprint/UI/DA_ShiftUITheme，若不存在则构造临时默认主题并补全资产 */
	static UShiftUIThemeDataAsset* LoadOrCreateDefaultTheme(UObject* Outer = nullptr);

	/** 返回当前激活语言对应的像素字体资产 */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UObject* GetActivePixelFont() const;

	/** 返回当前激活语言及表/里态对应的标题像素 Logo 贴图 */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetActiveTitleLogo(bool bDarkMode) const;

	/** [V3 核心] 从发言人姓名/职级解析其对应的在座同事 ID（非在座高层/HR 返回 EShiftColleagueId::None） */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	EShiftColleagueId ResolveSpeakerColleagueId(const FString& SpeakerName, const FString& SpeakerRole) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetColleagueAvatar(EShiftColleagueId ColleagueId, bool bHighBlame = false) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetPlayerAvatar(bool bDarkFace, bool bHighBlame = false) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolveSpeakerAvatar(const FString& SpeakerName, const FString& SpeakerRole, EShiftEventType FallbackType, bool bStressedOrAngry = false) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolveSpeakerPortraitFrame(const FString& SpeakerName, const FString& SpeakerRole, EShiftEventType FallbackType, const UTexture2D* AvatarTex) const;

	/** 按锦囊语义图标类型返回对应像素图标 */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolvePerkIcon(EShiftPerkIconType IconType) const;

	/** [V5] 按 PerkId 精准返回 1 对 1 专属 64x64 职场道具图标（缺失时回退语义图标） */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolvePerkIconById(FName PerkId, EShiftPerkIconType FallbackIconType) const;

	/** [V4/V5 图标化卡牌] 按 CardId 与表/里状态返回专属 64x64 像素图标（里态缺失时回退表态） */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolveCardIcon(FName CardId, bool bBackSide = false) const;

	/** [V5] 获取卡牌数值胶囊用 16x16 微图标（缺失时回退 64x64 主图标） */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetChipIconKPI() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetChipIconSan() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetChipIconBlame() const;
};
