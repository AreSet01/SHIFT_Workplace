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

UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftStatusBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UBorder> Border_StatusIsland;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UImage> Img_IconEnergy;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UTextBlock> Txt_Energy;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UBorder> Border_EnergyTrack;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UHorizontalBox> Box_EnergyBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UImage> Img_IconBlame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UTextBlock> Txt_Blame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UBorder> Border_BlameTrack;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar")
	TObjectPtr<UHorizontalBox> Box_BlameBar;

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
