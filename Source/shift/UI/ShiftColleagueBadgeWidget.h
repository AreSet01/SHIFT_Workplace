#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftColleagueBadgeWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class UTextBlock;

/**
 * V3 角色随身紧凑工位铭牌基类（对应 Content/Blueprint/UI/WBP_ColleagueBadge）：
 * 投影锚定在 3 位同事 2.5D 立牌底座/胸口前侧，移除重复小头像，仅展示：
 * 姓名/顶班/离场状态 + 4 格 16x16 迷你黑锅 + 背锅目标/满锅危悬浮胶囊标。
 * 严格单层 9-Slice + 零 FindWidget（全走 BindWidgetOptional）。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftColleagueBadgeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|UI|Badge")
	EShiftColleagueId ColleagueId = EShiftColleagueId::Li;

	// =========================================================================
	// 1. BindWidgetOptional（V3 紧凑无头像工位铭牌）
	// =========================================================================

	/** 单层 9-Slice 铭牌底板（承载 T_UI_BadgeNormal / T_UI_BadgeTarget） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UBorder> Border_BadgeBg;

	/** 同事姓名与顶班/离场短标（12pt） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UTextBlock> Txt_Name;

	/** 4 格 16x16 迷你铸铁黑锅像素图标列 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UHorizontalBox> Box_Pots;

	/** 顶部右上悬浮状态胶囊（背锅目标 / 满锅危，常态 Collapsed） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UBorder> Border_StatusTag;

	/** 状态胶囊内 16x16 像素准星/警报图标 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UImage> Img_StatusIcon;

	/** 状态胶囊文字（9pt） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UTextBlock> Txt_StatusTag;

	// =========================================================================
	// 2. Public API
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
	void InitBadge(EShiftColleagueId InColleagueId, const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
	void RefreshBadge(const UShiftGameSubsystem* Subsystem, bool bInIsTargeted);

	/** [V3.6] 甩锅命中时触发同事铭牌与黑锅槽的弹性弹跳高亮 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
	void TriggerBlamePop();

	/** [V4 B方案] 选卡聚光态控制：闲置无锅同事自动隐去铭牌，被瞄准/有锅/发言/巡视时立即亮起 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
	void SetSpotlightContext(bool bInSpotlightActive, bool bInIsCurrentSpeaker);

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Badge")
	EShiftColleagueId GetColleagueId() const { return ColleagueId; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Badge")
	void BP_OnBadgeRefreshed(int32 CurrentBlame, bool bIsLeaves, bool bIsTargeted, bool bIsBoomWarn);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	bool bLastTargeted = false;
	bool bLastHasActiveDebuff = false;
	bool bLastIsGone = false;
	int32 LastCurrentBlame = 0;
	bool bSpotlightFocusActive = false;
	bool bIsCurrentSpeaker = false;
	float CurrentSpotlightVisAlpha = 1.0f;
	float BlamePopRemaining = 0.0f;
	float BlameHighlightRemaining = 0.0f;
	static constexpr float BlamePopDuration = 0.36f;
	static constexpr float BlameHighlightDuration = 2.2f;

	void ApplyTypography();
	void UpdateBlamePopTransform();
	float ComputeDesiredBadgeOpacity() const;
	FString GetCompactDebuffTagText(bool bJustBlamed) const;
};
