#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShiftStatusBarWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class UTextBlock;

/**
 * V3 左上角精简个人状态条基类（对应 Content/Blueprint/UI/WBP_StatusBar）：
 * 仅展示玩家个人精力与黑锅 LED 像素仪表（KPI 与打卡钟已移入 3D 正中白板，同事工牌已移至角色铭牌）。
 * 严格单层 9-Slice + 零 FindWidget（全走 BindWidgetOptional）。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftStatusBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// =========================================================================
	// 1. BindWidgetOptional（左上角个人状态岛）
	// =========================================================================

	/** 左上悬浮钢壳状态岛容器（承载 T_UI_HUDStripTop） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UBorder> Border_StatusIsland;

	/** 精力 32x32 像素图标（T_Icon_San） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UImage> Img_IconEnergy;

	/** 精力数值文本（12pt，如 "精力 6/8"） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UTextBlock> Txt_Energy;

	/** 精力 LED 仪表玻璃管外壳（承载 T_UI_GaugeTrack） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UBorder> Border_EnergyTrack;

	/** 精力 LED 仪表格容器（动态填充 14x18 像素灯珠） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UHorizontalBox> Box_EnergyBar;

	/** 黑锅 32x32 像素图标（T_Icon_Blame） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UImage> Img_IconBlame;

	/** 黑锅数值文本（12pt，如 "黑锅 2/8"） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UTextBlock> Txt_Blame;

	/** 黑锅 LED 仪表玻璃管外壳（承载 T_UI_GaugeTrack） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UBorder> Border_BlameTrack;

	/** 黑锅 LED 仪表格容器（动态填充 14x18 像素灯珠） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UHorizontalBox> Box_BlameBar;

	// =========================================================================
	// 2. Public API
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|StatusBar")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|StatusBar")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

protected:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|StatusBar")
	void BP_OnPlayerStatusRefreshed(int32 Energy, int32 Blame, bool bLowEnergy, bool bHighBlame);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	void ApplyStaticChromeAndTypography();
};
