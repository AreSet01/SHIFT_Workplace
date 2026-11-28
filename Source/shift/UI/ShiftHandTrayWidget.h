#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "UI/ShiftCardWidget.h"
#include "ShiftHandTrayWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftHandTrayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|HandTray")
	TSubclassOf<UShiftCardWidget> CardWidgetClass;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UHorizontalBox> Box_HandArea;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<USizeBox> Size_EndCard;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UButton> Btn_EndPhase;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UBorder> Border_EndCardBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UTextBlock> Txt_EndPhaseHeader;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UImage> Img_EndPhaseIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UTextBlock> Txt_EndPhaseLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|HandTray")
	TObjectPtr<UTextBlock> Txt_EndPhaseSub;

	FOnShiftCardHoverTargetChanged OnCardHoverTargetChanged;

	FOnShiftCardBlurredClicked OnBlurredCardClicked;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|HandTray")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|HandTray")
	void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|HandTray")
	void SetInspectBlurAlpha(float InAlpha);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|HandTray")
	void TriggerWaveFlipRipple();

	UFUNCTION(BlueprintPure, Category = "Shift|UI|HandTray")
	bool IsAnyInteractiveControlHovered() const;

	UFUNCTION(BlueprintPure, Category = "Shift|UI|HandTray")
	EShiftColleagueId GetCurrentHoveredTargetColleague() const;

	UFUNCTION(BlueprintPure, Category = "Shift|UI|HandTray")
	UShiftCardWidget* FindCardWidgetByInstanceId(int32 InstanceId) const;

	UFUNCTION(BlueprintPure, Category = "Shift|UI|HandTray")
	UShiftCardWidget* FindCardWidgetByCardId(FName CardId) const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void OnEndPhaseClicked();

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|HandTray")
	void BP_OnEndPhaseCardRefreshed(bool bPhaseResolved, bool bIsFinalPhase, bool bCanInteract);

private:
	void EnsureCardWidgetClassResolved();
	void RefreshEndPhaseTicket(bool bPhaseResolved, bool bIsFinalPhase, bool bHandInteractive, int32 ExtraSlackBlame = 0);
	void UpdateEndCardAnimatedTransform();
	void HandleChildCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered);
	void HandleChildCardBlurredClicked();
	void ClearAllActiveCards();
	void SyncHandWidgetsNow(
		const UShiftGameSubsystem* Subsystem,
		bool bAnimateSingleDraw,
		bool bAnimateFullRedraw,
		bool bClearExistingNewBadges);
	void PlayDealAudioCue(bool bIsFullShuffle);

	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	// 按 CardInstanceId 索引，差量复用手牌控件避免刷新闪烁
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UShiftCardWidget>> ActiveCardWidgets;

	// 记录上次 HandReady 时的槽位索引，用于计算留存牌左滑补位偏移
	TMap<int32, int32> PreviousSlotIndexByInstanceId;

	int32 LastObservedHandRefreshRevision = INDEX_NONE;
	EShiftFlowState LastObservedFlowState = EShiftFlowState::ModalPopup;
	bool bPendingFullShuffleSwap = false;
	float FullShuffleExitRemaining = 0.0f;
	bool bPendingOpeningDealWhenReady = false;

	bool bTriedResolveCardClass = false;
	float CurrentInspectBlurAlpha = 0.0f;
	float CurrentEndCardHoverAlpha = 0.0f;
};
