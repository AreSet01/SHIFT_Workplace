#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShiftWhiteboardWidget.generated.h"

class UBorder;
class UDataTable;
class UHorizontalBox;
class UImage;
class URichTextBlock;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class UTextBlock;

/**
 * 3D 正中办公室白板日程看板基类（对应 WBP_WhiteboardSchedule，建议设计分辨率 520x300）：
 * 挂载于 AShiftOfficeStageActor::WhiteboardWidgetComp（Space = World），
 * 集中展示星期/打卡时段、6 格阶段进度灯、当日 KPI 目标进度条与表/里态磁贴。
 * 严格零 FindWidget，全部控件通过 BindWidgetOptional 绑定。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftWhiteboardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UTextBlock> Txt_ShiftClock;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UHorizontalBox> Box_PhaseDots;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UImage> Img_IconKPI;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UTextBlock> Txt_KPIProgress;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UBorder> Border_KPITrack;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UHorizontalBox> Box_KPIBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UBorder> Border_AttitudeMagnet;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UTextBlock> Txt_AttitudeState;

	/** [V3.2] 3D 白板下方醒目操作回显横幅（替代旧右下角 ActionEcho 胶囊，默认 Collapsed） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UBorder> Border_EchoBanner;

	/** [V3.2] 白板回显正文（15pt 高对比像素字，支持自动换行） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UTextBlock> Txt_EchoBanner;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void InitBoard(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void RefreshDarkModeMagnet(bool bIsDarkMode);

	/** [V3.2] 在白板 KPI 下方留白区展示高对比回显横幅 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void ShowActionEcho(const FText& EchoText, bool bIsWarning);

	/** [V3.2] 清空并隐藏白板回显横幅 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void ClearActionEcho();

protected:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Whiteboard")
	void BP_OnWhiteboardUpdated(int32 DayIndex, int32 PhaseIndex, int32 KPI, int32 MaxKPI, bool bIsDarkMode);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	/** [V4] 回显横幅富文本：第一行大字结论，第二行彩色短标签（负面/锦囊/数值） */
	UPROPERTY(Transient)
	TObjectPtr<URichTextBlock> Rich_EchoBanner;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> EchoStyleNormal;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> EchoStyleWarning;

	TWeakObjectPtr<const UObject> CachedEchoFontAsset;

	void EnsureRichEchoWidget();
	UDataTable* GetEchoStyle(bool bIsWarning);
	void ApplyStaticChrome();
	void ApplyTypography();
};
