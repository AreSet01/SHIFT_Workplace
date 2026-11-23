#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ShiftTypes.h"
#include "ShiftUIThemeDataAsset.generated.h"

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

	// =========================================================================
	// 2. 角色头像 (7 张)
	// =========================================================================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Me;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_MeDark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Li;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Zhang;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Chen;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_Boss;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters")
	TObjectPtr<UTexture2D> Spr_HR;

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
	// 9. 兜底加载与发言人解析 API
	// =========================================================================

	/** 对任意未配置的贴图与字体槽位按标准 /Game/UI/* 路径静默回退加载 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Theme")
	void EnsureDefaultAssetsLoaded();

	/** 尝试加载 /Game/Blueprint/UI/DA_ShiftUITheme，若不存在则构造临时默认主题并补全资产 */
	static UShiftUIThemeDataAsset* LoadOrCreateDefaultTheme(UObject* Outer = nullptr);

	/** [V3 核心] 从发言人姓名/职级解析其对应的在座同事 ID（非在座高层/HR 返回 EShiftColleagueId::None） */
	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	EShiftColleagueId ResolveSpeakerColleagueId(const FString& SpeakerName, const FString& SpeakerRole) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetColleagueAvatar(EShiftColleagueId ColleagueId) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolveSpeakerAvatar(const FString& SpeakerName, const FString& SpeakerRole, EShiftEventType FallbackType) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolveSpeakerPortraitFrame(const FString& SpeakerName, const FString& SpeakerRole, EShiftEventType FallbackType, const UTexture2D* AvatarTex) const;
};
