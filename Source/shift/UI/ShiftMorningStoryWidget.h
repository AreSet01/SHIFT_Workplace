#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftMorningStoryWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class UTextBlock;

/**
 * 每日 09:00 早会小剧场 AVG 覆盖层（对应 EShiftFlowState::MorningStory）：
 * - 顶部像素章节日历条（DAY X · 周几 ｜ 副标题），切换新一天自动弹出；
 * - 底部经典像素 AVG 对话条（96x96 双表情头像、角色职称胶囊、逐字打字机演出、进度计数与 [跳过早会]）；
 * - 当主角收尾台词配有腹黑内心 OS 时，点亮脉冲 [SHIFT] 切换胶囊，联动全局暗红紫光实时变脸；
 * - 纯 C++ 自动构树，零蓝图连线依赖，顶栏与中景保持透明穿透直通 3D 办公室与右上角暂停菜单。
 */
UCLASS(Blueprintable)
class SHIFT_API UShiftMorningStoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Story")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Story")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnDialogueAreaClicked();

	UFUNCTION()
	void OnContinueClicked();

	UFUNCTION()
	void OnShiftThoughtClicked();

	UFUNCTION()
	void OnSkipClicked();

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_BottomScrim;

	// --- 顶部像素章节日历条 ---
	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_ChapterRibbon;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_DayPill;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_DayPill;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ChapterSubtitle;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_ClockTag;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ClockTag;

	// --- 底部像素 AVG 对话栏 ---
	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_DialogueShell;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_PortraitFrame;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Img_SpeakerPortrait;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_SpeakerName;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_RolePill;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_SpeakerRole;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_DarkThoughtPill;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_DarkThoughtPill;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_LineProgress;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_SkipStory;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_SkipLabel;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_HeaderDivider;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_DialogueHit;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_DialogueBody;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_ShiftThought;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ShiftThoughtLabel;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_Continue;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ContinueLabel;

	bool bTreeBuilt = false;
	int32 CachedDayIndex = INDEX_NONE;
	int32 CachedLineIndex = INDEX_NONE;
	bool bCachedDarkThought = false;
	bool bCachedIsLastLine = false;

	FString TargetFullLine;
	float TypewriterElapsed = 0.0f;
	float TypewriterCharsPerSec = 44.0f;
	int32 LastRevealedChars = 0;
	int32 LastTickSoundChars = 0;

	float PortraitPopRemaining = 0.0f;
	float RibbonPopRemaining = 0.0f;
	float PulseClock = 0.0f;

	void EnsureWidgetTreeBuilt();
	void StartLineTypewriter(const FString& InFullText, bool bFastReveal);
	bool IsTypewriterComplete() const;
	void FinishTypewriterImmediate();
	void HandleAdvanceOrFinishTyping();
	UTexture2D* ResolveSpeakerPortrait(EShiftMorningSpeaker Speaker, bool bAngry, bool bDarkThought) const;
	FLinearColor ResolveSpeakerAccentColor(EShiftMorningSpeaker Speaker, bool bDarkThought) const;
	UShiftGameSubsystem* GetShiftSubsystem() const;
};
