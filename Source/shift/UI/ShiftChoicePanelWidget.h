#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftChoicePanelWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class UTextBlock;
class UWidget;

UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftChoicePanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UBorder> Border_DeckFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UTextBlock> Txt_ChoiceHint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UWidget> Panel_ChoiceButtons;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UButton> Btn_KeepOption;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UBorder> Border_KeepKeyChip;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UTextBlock> Txt_KeepKeyTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UTextBlock> Txt_KeepOptionSay;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UButton> Btn_ShiftOption;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UBorder> Border_ShiftKeyChip;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UTextBlock> Txt_ShiftKeyTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UTextBlock> Txt_ShiftOptionSay;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UWidget> Panel_ResultReveal;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UBorder> Border_PlayerAvatarFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UImage> Img_PlayerAvatar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UBorder> Border_RevealBubble;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UHorizontalBox> Box_ResultChips;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UTextBlock> Txt_ResultDetail;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UButton> Btn_ConfirmResult;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice")
	TObjectPtr<UTextBlock> Txt_ResultContinueHint;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Choice")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Choice")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem, bool bPlayerSayAlreadyShownInIM = false);

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Choice")
	bool IsPointerHoveringControls() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnKeepOptionClicked();

	UFUNCTION()
	void OnShiftOptionClicked();

	UFUNCTION()
	void OnConfirmResultClicked();

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Choice")
	void BP_OnChoicePhaseChanged(EShiftFlowState FlowState, bool bChoseShiftFace);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_CausalBreakdown;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_CausalBreakdown;

	float KeepBubbleHoverAlpha = 0.0f;
	float ConfirmBtnHoverAlpha = 0.0f;
	bool bLastKeepPressed = false;
	bool bLastConfirmPressed = false;

	UShiftGameSubsystem* GetShiftSubsystem() const;
	void ApplyStaticChromeAndTypography();
	void UpdateHoverVisuals();
	void RebuildResultDeltaChips(const UShiftGameSubsystem* Subsystem, const FShiftReplyChoice& Chosen);
	void EnsureCausalBreakdownWidget();
	void RefreshCausalBreakdown(const UShiftGameSubsystem* Subsystem);
};
