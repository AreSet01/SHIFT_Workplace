#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftDesktopIMWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class UTextBlock;

/**
 * 通道 B：玩家桌面电脑像素职聊弹窗基类（对应 WBP_DesktopIM，宽约 380px）：
 * 当发言人为不在座角色（王总监 / 刘主管 / 大老板 / HR姐姐）或已爆煲离场同事时，
 * 锚定于玩家左偏前 3D 显示器 MonitorPopupAnchor 弹出（仿飞书/钉钉桌面端通知窗），
 * 展示对方头像、姓名/职级、来信气泡、答非所问追加回复及 ShiftResult 下玩家的发出回复气泡。
 * 严格零 FindWidget，全部控件通过 BindWidgetOptional 绑定。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftDesktopIMWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UBorder> Border_IMWindow;

	/** 顶部蓝色状态栏文字容器（精准落入 T_UI_DesktopIMFrame 22px 蓝底标题栏内） */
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

	/** [V3.3 新增] 来信气泡左上指向尖角（直指上方发送者头像，与无尾巴来信气泡无缝衔接） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UImage> Img_IncomingTailTop;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UBorder> Border_IncomingBubble;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM")
	TObjectPtr<UTextBlock> Txt_IncomingMsg;

	/** 追加消息泡（HandReady 下答非所问生气回复，或 ShiftResult 下玩家发出的简短回复气泡） */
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

	/** 刷新常态事件来信消息（HandReady） */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM")
	void ShowEventMessage(const UShiftGameSubsystem* Subsystem);

	/** 刷新二段交锋追问与玩家发出回复泡（ShiftChoosing / ShiftResult） */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM")
	void ShowInteractionMessage(const UShiftGameSubsystem* Subsystem);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM")
	void SetDropHighlight(bool bIsHovered);

	UFUNCTION(BlueprintPure, Category = "Shift|UI|DesktopIM")
	bool IsScreenPositionInside(const FVector2D& ScreenSpacePos) const;

protected:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|DesktopIM")
	void BP_OnMessageArrived(bool bIsUrgentReply);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|DesktopIM")
	void BP_OnDropZoneHoverChanged(bool bIsHovered);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	bool bDropHighlighted = false;
	bool bUrgentMode = false;

	void ApplyWindowChrome();
	void ApplySenderHeader(
		const UShiftGameSubsystem* Subsystem,
		const FString& SpeakerName,
		const FString& SpeakerRole,
		EShiftEventType FallbackEventType);
	void ApplyTypography();
};
