#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftDailyDraftWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;

/**
 * 每日下班 3 选 1 职场锦囊模态面板（对应 EShiftFlowState::DailyDraft）：
 * - 固定展示 2 常驻被动 + 1 一次性即时补给（自动复用 DA_ShiftUITheme 的 9-Slice 像素卡框与语义图标）；
 * - 支持纯 C++ 运行时自动构树，无需额外编辑蓝图即可在 PIE 与打包版本直接完整显示；
 * - 鼠标点击卡片或键盘 1/2/3 选取，悬停带像素弹起反馈，故意屏蔽 Shift/Space 以防从日终结算连按误选。
 */
UCLASS(Blueprintable)
class SHIFT_API UShiftDailyDraftWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxDraftSlots = 3;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Draft")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Draft")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnChoice0Clicked();

	UFUNCTION()
	void OnChoice1Clicked();

	UFUNCTION()
	void OnChoice2Clicked();

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Draft")
	void BP_OnDraftOpened(int32 DayIndex, int32 OptionCount);

private:
	struct FDraftCardSlotWidgets
	{
		TObjectPtr<USizeBox> SizeBox;
		TObjectPtr<UButton> Button;
		TObjectPtr<UTextBlock> TxtHeaderTag;
		TObjectPtr<UBorder> BorderIconFrame;
		TObjectPtr<UImage> ImgIcon;
		TObjectPtr<UTextBlock> TxtTitle;
		TObjectPtr<UBorder> BorderDescBox;
		TObjectPtr<UTextBlock> TxtEffectDesc;
		TObjectPtr<UTextBlock> TxtFlavor;
		TObjectPtr<UBorder> BorderKeyPill;
		TObjectPtr<UTextBlock> TxtKeyHint;
		float HoverAlpha = 0.0f;
		bool bLastPressed = false;
	};

	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_Backdrop;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> Size_ModalBox;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_ModalFrame;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_Header;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_Title;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_Subtitle;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_Divider;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> Box_CardsRow;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_FooterHint;

	FDraftCardSlotWidgets CardSlots[MaxDraftSlots];
	bool bTreeBuilt = false;

	void EnsureWidgetTreeBuilt();
	void ApplyStaticChromeAndTypography();
	void UpdateCardHoverVisuals(int32 SlotIdx);
	void HandleChoiceClicked(int32 ChoiceIndex);
	UShiftGameSubsystem* GetShiftSubsystem() const;
};
