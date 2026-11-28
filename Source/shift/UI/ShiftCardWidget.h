#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftCardWidget.generated.h"

class UBorder;
class UDragDropOperation;
class UHorizontalBox;
class UImage;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnShiftCardHoverTargetChanged, EShiftColleagueId /*TargetColleague*/, bool /*bIsHovered*/);

DECLARE_MULTICAST_DELEGATE(FOnShiftCardBlurredClicked);

UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UImage> Img_HoverArrow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_CardFace;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_CardTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_FitChip;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_FitTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_Bubble;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_Quote;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UHorizontalBox> Box_EffectChips;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<USizeBox> Size_CardFooter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_SideChip;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_SideTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UTextBlock> Txt_TargetWarning;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UBorder> Border_AvatarFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card")
	TObjectPtr<UImage> Img_CardAvatar;

	FOnShiftCardHoverTargetChanged OnCardHoverTargetChanged;

	FOnShiftCardBlurredClicked OnBlurredCardClicked;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void InitTheme(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void SetupCardView(
		int32 InHandIndex,
		int32 InTotalHandCount,
		const FShiftHandCardInstance& InInstance,
		const FShiftCardDefinition& InDef,
		bool bInCanPlay,
		bool bInIsRelevant,
		bool bInIsDragVisual = false);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void RestoreFromDrag();

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void SetHiddenForBounceReturn(bool bHidden);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void PlayBounceLandingPop();

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void SetInspectBlurAlpha(float InAlpha);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void ApplyWaveFlipDelay(float InDelaySeconds);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void PlayDealEntrance(
		float InDelaySeconds,
		const FVector2D& InStartOffset,
		float InStartAngleDeg,
		bool bInShowNewBadge);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void TriggerSlotSlideFromDeltaX(float InDeltaX);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void PlayShuffleOut(float InDuration = 0.14f);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card")
	void SetNewBadgeVisible(bool bVisible);

	// 为 true 时常驻显示台词，否则仅悬停/拖拽时展开
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Card")
	bool bAlwaysShowCardQuote = false;

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	EShiftColleagueId GetTargetColleagueId() const { return ActiveTargetColleagueId; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	int32 GetHandIndex() const { return HandIndex; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	int32 GetCardInstanceId() const { return CardInstanceId; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	FName GetCardId() const { return CachedCardId; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	bool IsCardFlipped() const { return bIsFlipped; }

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Card")
	bool IsCardHovered() const { return bIsCardHovered; }

protected:
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Card")
	void BP_OnCardRefreshed(bool bIsBackSide, bool bIsPlayable, bool bIsRelevant);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Card")
	void BP_OnCardFlipped(bool bNewIsBackSide);

private:
	void RefreshCardFrameVisuals(bool bShowHoverVisual);
	void RefreshCardAvatarVisual();
	void RefreshHoverArrowAsset();
	void RebuildEffectChipPills(const FShiftCardSide& Side, const FString& TargetShortName, uint32 ActiveDebuffMask);
	void ApplyHoverVisuals(bool bShowHoverVisual);
	void UpdateAnimatedTransformAndTint();
	void SetTargetHighlightActive(bool bActive);
	void ApplyCardTypography();
	void EnsureCardIconWidget();
	void RefreshCardIconVisual();
	void RefreshQuoteReveal(bool bShowHoverVisual);
	void EnsureNewBadgeWidget();
	void RefreshNewBadgeVisual();
	void EnsureRmbHintWidget();
	void RefreshRmbHintVisual(bool bShowHoverVisual);
	void SettleDealEntranceForInteraction();

	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Img_CardIcon;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_NewBadge;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_NewBadge;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Border_RmbHint;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_RmbHint;

	bool bQuoteRevealed = false;

	int32 HandIndex = INDEX_NONE;
	int32 TotalHandCount = 1;
	int32 CardInstanceId = 0;
	FName CachedCardId = NAME_None;

	bool bHasInitializedOnce = false;
	bool bIsFlipped = false;
	bool bCanPlay = true;
	bool bCardRelevant = true;
	bool bIsDragVisual = false;
	bool bIsCardHovered = false;
	bool bIsDraggingCard = false;
	bool bHiddenForBounceReturn = false;
	bool bTargetHighlightActive = false;

	EShiftColleagueId ActiveTargetColleagueId = EShiftColleagueId::None;

	// 缓存数值胶囊签名，避免手牌刷新时重复重建子控件
	bool bEffectChipsBuilt = false;
	FName CachedChipsCardId = NAME_None;
	bool bCachedChipsFlipped = false;
	uint32 CachedChipsDebuffMask = 0u;
	TWeakObjectPtr<const UShiftUIThemeDataAsset> CachedChipsTheme;
	FLinearColor CachedFitChipColor = FLinearColor::Transparent;

	float CurrentInspectBlurAlpha = 0.0f;
	float CurrentHoverAlpha = 0.0f;
	float HoverArrowBobTime = 0.0f;
	bool bIsFlipAnimating = false;
	float FlipDelayRemaining = 0.0f;
	float FlipElapsed = 0.0f;
	float FlipDuration = 0.20f;
	float ColorFlashRemaining = 0.0f;
	float ColorFlashDuration = 0.26f;
	bool bColorFlashToDark = false;

	float SlotSlideOffsetX = 0.0f;
	bool bIsDealAnimating = false;
	float DealDelayRemaining = 0.0f;
	float DealElapsed = 0.0f;
	float DealDuration = 0.28f;
	FVector2D DealStartOffset = FVector2D::ZeroVector;
	float DealStartAngle = 0.0f;
	float DealGlintRemaining = 0.0f;
	float DealGlintDuration = 0.36f;

	bool bIsShuffleOutAnimating = false;
	float ShuffleOutElapsed = 0.0f;
	float ShuffleOutDuration = 0.14f;

	bool bNewBadgeActive = false;
	float NewBadgePulseTime = 0.0f;
};
