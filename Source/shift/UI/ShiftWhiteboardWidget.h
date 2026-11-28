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

// 3D 办公室白板世界空间看板（挂载于 WhiteboardWidgetComp）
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

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UBorder> Border_EchoBanner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard")
	TObjectPtr<UTextBlock> Txt_EchoBanner;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void InitBoard(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void RefreshDarkModeMagnet(bool bIsDarkMode);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void ShowActionEcho(const FText& EchoText, bool bIsWarning);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard")
	void ClearActionEcho();

protected:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Whiteboard")
	void BP_OnWhiteboardUpdated(int32 DayIndex, int32 PhaseIndex, int32 KPI, int32 MaxKPI, bool bIsDarkMode);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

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
