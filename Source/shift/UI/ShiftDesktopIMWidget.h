#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftDesktopIMWidget.generated.h"

class UBorder;
class UDataTable;
class UHorizontalBox;
class UImage;
class UOverlay;
class URichTextBlock;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class USizeBox;
class UTextBlock;
class UVerticalBox;

// 不在座/离场角色的桌面职聊弹窗，锚定 3D 显示器弹出
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftDesktopIMWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UBorder> Border_IMWindow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UHorizontalBox> Box_IMTopRow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_WindowTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UBorder> Border_EventTypeTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_EventType;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UBorder> Border_SenderAvatarFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UImage> Img_SenderAvatar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_SenderName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_SenderRole;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UImage> Img_IncomingTailTop;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UBorder> Border_IncomingBubble;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_IncomingMsg;

	// 追加气泡：HandReady 显示反问，ShiftResult 显示玩家回复
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UBorder> Border_FollowupBubble;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_FollowupMsg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_StatusHint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UBorder> Border_DropBadge;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_DropBadge;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM")
	void InitPanel(const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM")
	void ShowEventMessage(const UShiftGameSubsystem* Subsystem);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM")
	void ShowInteractionMessage(const UShiftGameSubsystem* Subsystem);

	// 配合发信飞行动画控制玩家回复气泡显露时机
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM")
	void SetPlayerReplyRevealed(bool bRevealed);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM")
	void SetDropHighlight(bool bIsHovered);

	UFUNCTION(BlueprintPure, Category = "Shift|UI|DesktopIM")
	bool IsScreenPositionInside(const FVector2D& ScreenSpacePos) const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|DesktopIM")
	void BP_OnMessageArrived(bool bIsUrgentReply);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|DesktopIM")
	void BP_OnDropZoneHoverChanged(bool bIsHovered);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> DynamicIncomingVBox;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> Size_IncomingBodyClip;

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> Overlay_IncomingBody;

	UPROPERTY(Transient)
	TObjectPtr<URichTextBlock> Rich_IncomingMsg;

	UPROPERTY(Transient)
	TObjectPtr<URichTextBlock> Rich_OutgoingMsg;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Txt_ExpandToggleHint;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> CachedRichStyleTable;

	TWeakObjectPtr<const UObject> CachedRichFontAsset;
	bool bCachedRichMismatchAngry = false;
	FName LastDisplayedEventId = NAME_None;
	FString CachedConciseIncomingText;
	FString CachedFullIncomingText;
	FString LastRenderedRichMarkup;
	bool bHasExpandableFullText = false;
	bool bExpandedFullText = false;
	float ExpandHoverAlpha = 0.0f;
	float ExpandHoverPulseClock = 0.0f;
	float ExpandHintPopRemaining = 0.0f;

	bool bDropHighlighted = false;
	bool bUrgentMode = false;
	bool bMismatchAngryMode = false;
	bool bBossInterjectMode = false;
	bool bHasPendingResultReply = false;
	bool bPlayerReplyRevealed = true;

	void EnsureRichIncomingWidgets();
	void RefreshIncomingRichText(bool bAnimateTransition = false);
	void UpdateExpandHintInteractiveVisual(float InDeltaTime);
	void ApplyWindowChrome();
	void ApplySenderHeader(
		const UShiftGameSubsystem* Subsystem,
		const FString& SpeakerName,
		const FString& SpeakerRole,
		EShiftEventType FallbackEventType);
	void ApplyTypography();
};
