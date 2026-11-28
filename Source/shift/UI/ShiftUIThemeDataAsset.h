#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ShiftTypes.h"
#include "ShiftUIThemeDataAsset.generated.h"

class USoundBase;
class UTexture2D;

UCLASS(BlueprintType)
class SHIFT_API UShiftUIThemeDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Font")
	TObjectPtr<UObject> PixelFontAsset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Font")
	TObjectPtr<UObject> PixelFontAsset_EN;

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

	// 16x16 迷你胶囊专用微图标，避免 64x64 主图标在 Nearest 采样下缩糊丢点
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_Chip_KPI;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_Chip_San;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons")
	TObjectPtr<UTexture2D> Icon_Chip_Blame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|CardIcons")
	TMap<FName, TObjectPtr<UTexture2D>> CardIconMap;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|CardIcons")
	TMap<FName, TObjectPtr<UTexture2D>> CardIconBackMap;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|PerkIcons")
	TMap<FName, TObjectPtr<UTexture2D>> PerkIconMap;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|VFX")
	TObjectPtr<UTexture2D> UI_SpotlightScrim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|TitleScreen")
	TObjectPtr<UTexture2D> UI_TitleLogo_Normal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|TitleScreen")
	TObjectPtr<UTexture2D> UI_TitleLogo_Dark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|TitleScreen")
	TObjectPtr<UTexture2D> UI_TitleLogo_Normal_EN;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|TitleScreen")
	TObjectPtr<UTexture2D> UI_TitleLogo_Dark_EN;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Stage3D")
	TObjectPtr<UTexture2D> Poster_Align_ZH;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Stage3D")
	TObjectPtr<UTexture2D> Poster_Align_EN;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Stage3D")
	TObjectPtr<UTexture2D> Poster_KPI_ZH;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Stage3D")
	TObjectPtr<UTexture2D> Poster_KPI_EN;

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames")
	TObjectPtr<UTexture2D> UI_DesktopIMFrame;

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

	// 无内置尾巴，配合独立 UI_BubbleTail_* 拼接
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleBoxLight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleBoxDark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleTail_Left;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleTail_Right;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue")
	TObjectPtr<UTexture2D> UI_BubbleTail_TopLeft;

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|VFX")
	TObjectPtr<UTexture2D> VFX_ShiftStampBurst;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|VFX")
	TObjectPtr<UTexture2D> VFX_ImpactLines_A;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|VFX")
	TObjectPtr<UTexture2D> VFX_ImpactLines_B;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardPlay;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_GlobalFlip;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_KeepReply;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_Mismatch;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_ShiftObjection;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_BlameHit;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_ColleagueBoom;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardDeal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_HandShuffle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardFlipSingle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardHover;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_CardPickup;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_IMNotify;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_Backfire;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_UIConfirm;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_DayVictory;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_GameOver;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_ShiftCharge;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Audio")
	TSoftObjectPtr<USoundBase> SFX_ComboBonus;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme|Audio")
	USoundBase* ResolveFeedbackSFX(EShiftFeedbackCue Cue) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme|Audio")
	USoundBase* ResolveCardDealSFX(bool bIsFullShuffle) const;

	void PlayFeedbackCueSFX(const UObject* WorldContextObject, const FShiftFeedbackCueData& CueData) const;

	void PlayModalOpenSFX(const UObject* WorldContextObject, EShiftModalType ModalType) const;

	void PlaySoundSlot2D(
		const UObject* WorldContextObject,
		const TSoftObjectPtr<USoundBase>& SoundSlot,
		float VolumeMultiplier = 1.0f,
		float PitchMultiplier = 1.0f) const;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Theme")
	void EnsureDefaultAssetsLoaded();

	static UShiftUIThemeDataAsset* LoadOrCreateDefaultTheme(UObject* Outer = nullptr);

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UObject* GetActivePixelFont() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetActiveTitleLogo(bool bDarkMode) const;

	// 非在座高层/HR 返回 EShiftColleagueId::None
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

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolvePerkIcon(EShiftPerkIconType IconType) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolvePerkIconById(FName PerkId, EShiftPerkIconType FallbackIconType) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* ResolveCardIcon(FName CardId, bool bBackSide = false) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetChipIconKPI() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetChipIconSan() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Theme")
	UTexture2D* GetChipIconBlame() const;
};
