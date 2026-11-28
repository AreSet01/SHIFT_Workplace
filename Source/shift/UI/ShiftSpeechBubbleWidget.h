#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShiftSpeechBubbleWidget.generated.h"

class UBorder;
class UDataTable;
class UImage;
class UOverlay;
class URichTextBlock;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;

// 在座同事的世界投影漫画气泡，通过左右尖角指向发话人
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftSpeechBubbleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UBorder> Border_BubbleFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UBorder> Border_EventTypeTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UTextBlock> Txt_EventType;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UTextBlock> Txt_SpeakerName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UTextBlock> Txt_SpeakerRole;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UTextBlock> Txt_DialogueBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UTextBlock> Txt_ReactionLine;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UTextBlock> Txt_StatusHint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UImage> Img_TailLeft;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UImage> Img_TailRight;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UBorder> Border_DropBadge;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble")
	TObjectPtr<UTextBlock> Txt_DropBadge;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble")
	void ShowEventDialogue(const UShiftGameSubsystem* Subsystem, bool bPointTailLeft);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble")
	void ShowInteractionReply(const UShiftGameSubsystem* Subsystem, bool bPointTailLeft);

	// 配合话语飞行过渡控制玩家回话气泡显露时机
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble")
	void SetPlayerReplyRevealed(bool bRevealed);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble")
	void SetDropHighlight(bool bIsHovered);

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Bubble")
	bool IsScreenPositionInside(const FVector2D& ScreenSpacePos) const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Bubble")
	void BP_OnBubblePopped(bool bIsInteractionMode);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Bubble")
	void BP_OnDropZoneHoverChanged(bool bIsHovered);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> Size_DialogueBodyClip;

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> Overlay_DialogueBody;

	UPROPERTY(Transient)
	TObjectPtr<URichTextBlock> Rich_DialogueBody;

	UPROPERTY(Transient)
	TObjectPtr<URichTextBlock> Rich_OutgoingBody;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ExpandToggleHint;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> CachedRichStyleTable;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> DynamicPlayerReplyBorder;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DynamicPlayerReplyText;

	TWeakObjectPtr<const UObject> CachedRichFontAsset;
	bool bCachedRichDarkSurface = false;
	bool bCachedRichDropHighlight = false;
	bool bCachedRichMismatchAngry = false;
	FName LastDisplayedEventId = NAME_None;
	FString CachedConciseDialogueText;
	FString CachedFullDialogueText;
	FString LastRenderedRichMarkup;
	bool bHasExpandableFullText = false;
	bool bExpandedFullText = false;
	float ExpandHoverAlpha = 0.0f;
	float ExpandHoverPulseClock = 0.0f;
	float ExpandHintPopRemaining = 0.0f;

	bool bDropHighlighted = false;
	bool bInteractionVisualMode = false;
	bool bMismatchAngryMode = false;
	bool bSoftGraceMismatchMode = false;
	bool bTailPointsLeft = true;
	bool bLastPhaseResolved = false;
	bool bLastReactionBad = false;
	bool bHasPendingResultReply = false;
	bool bPlayerReplyRevealed = true;

	void EnsureRichDialogueWidgets();
	void RefreshDialogueRichText(bool bAnimateTransition = false);
	void UpdateExpandHintInteractiveVisual(float InDeltaTime);
	void EnsureDynamicPlayerReplyWidgets();
	void ApplyBubbleChrome();
	void ApplyTailDirection(bool bPointTailLeft);
	void ApplyTypography();
};
