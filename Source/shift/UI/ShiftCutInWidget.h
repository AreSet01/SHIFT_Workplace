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

/**
 * [V3.6] 顶层轻量漫画爆发特效层（对应 Content/Blueprint/UI/WBP_ShiftCutIn，挂在 WBP_MainHUD ZOrder=40）：
 * - 全程 HitTestInvisible，绝不拦截任何鼠标点击或拖拽；
 * - 专为二段 SHIFT「当场变脸！/ 甩锅反转！/ 我反对！」打造 0.45s 干脆逆转风爆发印章 + 白闪顿帧 + 四周双帧集中线；
 * - 同步承接答非所问红闪脉冲、全局翻面微扫光与同事爆煲重红冲击线。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftCutInWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 全屏高对比闪帧遮罩（白闪 / 绯红反相闪，常态 Collapsed） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UBorder> Border_ImpactFlash;

	/** 全屏外圈像素漫画集中线（双帧交替，中央镂空不遮挡同事与白板） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UImage> Img_ImpactLines;

	/** 居中偏上漫画爆发印章锚点容器（承载锯齿爆发底板 + 巨型像素印章字） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UOverlay> Overlay_StampRoot;

	/** 锯齿漫画爆发气泡底板（T_VFX_ShiftStampBurst，360x176 @ 2x） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UImage> Img_StampBurst;

	/** 印章大字文案（当场变脸！/ 甩锅反转！/ 我反对！） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|CutIn")
	TObjectPtr<UTextBlock> Txt_StampLabel;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	/** 按反馈分级播放对应的 2D 顶层爆发 / 闪帧演出 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	void PlayCue(const FShiftFeedbackCueData& CueData);

	/** 立即中止并隐藏当前特效（新开局或弹窗切换时调用） */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	void StopImmediate();

	/** [Editor Automation] 以标准 BindWidgetOptional 结构构建 WBP_ShiftCutIn 控件树 */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|CutIn")
	static bool BuildCutInWidgetTree(UWidgetTree* TargetTree, UTexture2D* StampBurstTex, UTexture2D* ImpactLinesTex);

	/** [Editor Automation] 将 WBP_ShiftCutIn 作为 Panel_CutIn 挂载至 WBP_MainHUD 顶层画布 (ZOrder=40) */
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
