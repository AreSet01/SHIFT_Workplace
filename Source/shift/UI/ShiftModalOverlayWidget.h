#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftModalOverlayWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;
class UVerticalBox;

/**
 * 全屏模态弹窗遮罩基类（对应 WBP_ModalOverlay，主框宽度 700px）：
 * 承载新手引导（GameIntro）、单日结算（DaySummary）、同事发火（ColleagueBoom）、
 * 周五通关（Victory）与过劳/优化结局（GameOver_Overwork / Dismissal），
 * 动态拼装 128x128 像素角色立绘列（含已离场/过劳灰态渲染）与凸起黄铜确认按键。
 * 严格零 FindWidget，全部控件通过 BindWidgetOptional 绑定。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftModalOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<USizeBox> Size_ModalBox;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UBorder> Border_ModalFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UBorder> Border_ModalHeader;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UTextBlock> Txt_ModalTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UHorizontalBox> Box_ModalSprites;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UBorder> Border_ModalDivider;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UTextBlock> Txt_ModalBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UButton> Btn_ModalConfirm;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UTextBlock> Txt_ModalFooter;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Modal")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Modal")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnModalConfirmClicked();

	UFUNCTION()
	void OnReturnToTitleClicked();

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Modal")
	void BP_OnModalOpened(EShiftModalType ModalType, bool bIsDangerModal);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	/** 结局弹窗（Victory / GameOver）并排附加的「返回大厅」次按钮与容器 */
	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> Box_EndingActionRow;

	UPROPERTY(Transient)
	TObjectPtr<UButton> Btn_ReturnToTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ReturnToTitleLabel;

	/** [V5.1] DaySummary 结构化结算分层容器（挂载于 Txt_ModalBody 正下方，非 DaySummary 自动折叠） */
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Box_DaySummaryPanel;

	float ConfirmBtnHoverAlpha = 0.0f;
	bool bLastConfirmPressed = false;
	float ReturnBtnHoverAlpha = 0.0f;
	bool bLastReturnPressed = false;

	UShiftGameSubsystem* GetShiftSubsystem() const;
	void EnsureEndingReturnButtonCreated();
	void EnsureDaySummaryPanelCreated();
	void RebuildStructuredDaySummary(const FShiftModalData& Modal);
	void RebuildStructuredEndingReport(const FShiftModalData& Modal);
	void RebuildStructuredBoomReport(const FShiftModalData& Modal);
	UTexture2D* ResolveModalIcon(uint8 IconEnumVal) const;
	void ApplyStaticChromeAndTypography();
	void UpdateConfirmHoverVisuals();
	void RebuildModalSprites(const UShiftGameSubsystem* Subsystem, const FShiftModalData& Modal);
};
