#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftCutInWidget.generated.h"

class UBorder;
class UImage;
class UOverlay;
class UShiftUIThemeDataAsset;
class UTextBlock;
class UTexture2D;
class UWidgetTree;

// 顶层爆发特效覆盖层（ZOrder=40，全程 HitTestInvisible 不拦截输入）
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftCutInWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UBorder> Border_ImpactFlash;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UImage> Img_ImpactLines;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UOverlay> Overlay_StampRoot;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UImage> Img_StampBurst;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UTextBlock> Txt_StampLabel;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	void PlayCue(const FShiftFeedbackCueData& CueData);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	void StopImmediate();

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	static bool BuildCutInWidgetTree(UWidgetTree* TargetTree, UTexture2D* StampBurstTex, UTexture2D* ImpactLinesTex);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	static bool MountCutInOnMainCanvas(UWidgetTree* MainWidgetTree, TSubclassOf<UShiftCutInWidget> CutInClass);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|CutIn")
	void BP_OnCutInStarted(EShiftFeedbackCue Cue, const FText& StampLabel);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	EShiftFeedbackCue ActiveCue = EShiftFeedbackCue::None;
	float ElapsedTime = 0.0f;
	float TotalDuration = 0.0f;
	bool bActiveDarkFlip = false;
	bool bShowingLinesFrameB = false;
	float LinesFrameTimer = 0.0f;

	void ApplyStaticVisuals();
	void UpdateConfrontationShiftFrame(float T);
	void UpdateMismatchFlashFrame(float T);
	void UpdateColleagueBoomFrame(float T);
	void UpdateGlobalFlipFlashFrame(float T);
	void SwapImpactLinesFrame(bool bUseFrameB, const FLinearColor& Tint);
};
