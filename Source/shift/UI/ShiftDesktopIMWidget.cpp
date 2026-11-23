#include "UI/ShiftDesktopIMWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftTypes.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Layout/Geometry.h"
#include "Styling/SlateColor.h"

void UShiftDesktopIMWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyWindowChrome();
	ApplyTypography();
}

void UShiftDesktopIMWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	ApplyWindowChrome();
	ApplyTypography();
}

void UShiftDesktopIMWidget::ShowEventMessage(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	bUrgentMode = false;
	const FShiftEventDefinition& CurrentEvent = Subsystem->GetCurrentEvent();
	const bool bResolved = Subsystem->IsPhaseResolved();

	ApplyWindowChrome();
	ApplyTypography();

	// 1. 职聊窗蓝色顶栏状态文案（V3.4 精简：去除“职场通 · ”前缀，直接居中落入顶部状态栏）
	if (Txt_WindowTitle)
	{
		Txt_WindowTitle->SetText(FText::FromString(TEXT("新消息")));
		Txt_WindowTitle->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
	}

	// V3.1 精简：隐藏事件类型标签胶囊（稳步推进/翻车倒后/飞来横事）
	if (Border_EventTypeTag)
	{
		Border_EventTypeTag->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_EventType)
	{
		Txt_EventType->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 2. 发送者 64x64 像素头像、姓名与职级
	ApplySenderHeader(
		Subsystem,
		CurrentEvent.SpeakerName.ToString(),
		CurrentEvent.SpeakerRole.ToString(),
		CurrentEvent.EventType);

	// 3. 对方来信气泡（无底尾暖米泡 + 顶部左上尖角直指老板/HR 头像）
	if (Border_IncomingBubble)
	{
		UTexture2D* BoxTex = ThemeAsset
			? (ThemeAsset->UI_BubbleBoxLight ? ThemeAsset->UI_BubbleBoxLight.Get() : ThemeAsset->UI_BubbleLight.Get())
			: nullptr;
		const FMargin BoxMargin = (ThemeAsset && ThemeAsset->UI_BubbleBoxLight)
			? ShiftSliceMargins::BubbleBox
			: ShiftSliceMargins::SpeechBubble;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_IncomingBubble,
			BoxTex,
			BoxMargin,
			ShiftPixelStyle::BubbleFrontBg(),
			FLinearColor::White,
			1.0f);
		Border_IncomingBubble->SetPadding(FMargin(10.0f, 8.0f, 10.0f, 10.0f));
	}
	if (Img_IncomingTailTop)
	{
		UTexture2D* TopTailTex = ThemeAsset ? ThemeAsset->UI_BubbleTail_TopLeft.Get() : nullptr;
		if (TopTailTex)
		{
			ShiftPixelWidgetUtils::ApplyCrispImage(
				Img_IncomingTailTop,
				TopTailTex,
				FVector2D(24.0f, 16.0f),
				ShiftPixelStyle::BubbleFrontBg());
		}
		else
		{
			Img_IncomingTailTop->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_IncomingMsg)
	{
		Txt_IncomingMsg->SetText(FText::FromString(
			ShiftPixelWidgetUtils::SanitizePixelString(CurrentEvent.DialogueText.ToString())));
		Txt_IncomingMsg->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BubbleInk()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_IncomingMsg,
			ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
			ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
		Txt_IncomingMsg->SetLineHeightPercentage(1.30f);
	}

	// 4. V3.2 独立拆出：不匹配反问由 UShiftMainWidget::Border_MismatchPopup 单独弹出，职聊窗内不挤占行内气泡
	if (Border_FollowupBubble)
	{
		Border_FollowupBubble->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_FollowupMsg)
	{
		Txt_FollowupMsg->SetText(FText::GetEmpty());
	}

	// 5. V3.2 精简：去除底部常驻操作提示（后续由新手教程承载）
	if (Txt_StatusHint)
	{
		Txt_StatusHint->SetText(FText::GetEmpty());
		Txt_StatusHint->SetVisibility(ESlateVisibility::Collapsed);
	}

	BP_OnMessageArrived(false);
}

void UShiftDesktopIMWidget::ShowInteractionMessage(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	bUrgentMode = true;
	if (bDropHighlighted)
	{
		bDropHighlighted = false;
		BP_OnDropZoneHoverChanged(false);
	}

	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const FShiftEventDefinition& CurrentEvent = Subsystem->GetCurrentEvent();
	const FShiftChoiceTimeInteraction& Inter = Subsystem->GetActiveInteraction();
	const bool bIsResult = (FlowState == EShiftFlowState::ShiftResult);

	ApplyWindowChrome();
	ApplyTypography();

	// 1. 职聊蓝色顶栏状态文案（V3.4 精简：仅保留状态词，直接居中落入顶部状态栏）
	if (Txt_WindowTitle)
	{
		Txt_WindowTitle->SetText(FText::FromString(
			bIsResult ? TEXT("回复已送达") : TEXT("紧急追问!")));
		Txt_WindowTitle->SetColorAndOpacity(FSlateColor(
			bIsResult ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight()));
	}

	// V3.4：顶栏仅留纯状态文案，隐藏右侧标签胶囊以免撑高 22px 蓝色标题栏或挤碰窗口三键
	if (Border_EventTypeTag)
	{
		Border_EventTypeTag->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_EventType)
	{
		Txt_EventType->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 2. 回应人头像与身份
	const FText& EffectiveSpeaker = !Inter.CurrentBranch.ResponderName.IsEmpty()
		? Inter.CurrentBranch.ResponderName
		: CurrentEvent.SpeakerName;
	const FString EffectiveRole = EffectiveSpeaker.EqualTo(CurrentEvent.SpeakerName)
		? CurrentEvent.SpeakerRole.ToString()
		: FString();
	ApplySenderHeader(
		Subsystem,
		EffectiveSpeaker.ToString(),
		EffectiveRole,
		CurrentEvent.EventType);

	// 3. 对方追问/反驳来信泡（无底尾暖米泡 + 顶部左上尖角直指上方头像）
	if (Border_IncomingBubble)
	{
		UTexture2D* BoxTex = ThemeAsset
			? (ThemeAsset->UI_BubbleBoxLight ? ThemeAsset->UI_BubbleBoxLight.Get() : ThemeAsset->UI_BubbleLight.Get())
			: nullptr;
		const FMargin BoxMargin = (ThemeAsset && ThemeAsset->UI_BubbleBoxLight)
			? ShiftSliceMargins::BubbleBox
			: ShiftSliceMargins::SpeechBubble;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_IncomingBubble,
			BoxTex,
			BoxMargin,
			ShiftPixelStyle::BubbleFrontBg(),
			FLinearColor::White,
			1.0f);
		Border_IncomingBubble->SetPadding(FMargin(10.0f, 8.0f, 10.0f, 10.0f));
	}
	if (Img_IncomingTailTop)
	{
		UTexture2D* TopTailTex = ThemeAsset ? ThemeAsset->UI_BubbleTail_TopLeft.Get() : nullptr;
		if (TopTailTex)
		{
			ShiftPixelWidgetUtils::ApplyCrispImage(
				Img_IncomingTailTop,
				TopTailTex,
				FVector2D(24.0f, 16.0f),
				ShiftPixelStyle::BubbleFrontBg());
		}
		else
		{
			Img_IncomingTailTop->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_IncomingMsg)
	{
		Txt_IncomingMsg->SetText(FText::FromString(
			ShiftPixelWidgetUtils::SanitizePixelString(Inter.CurrentBranch.ReplyText.ToString())));
		Txt_IncomingMsg->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BubbleInk()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_IncomingMsg,
			ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
			ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
		Txt_IncomingMsg->SetLineHeightPercentage(1.30f);
	}

	// 4. ShiftResult 状态下在 Border_FollowupBubble 展示玩家已发送的回复泡泡
	const FString PlayerSayClean = bIsResult
		? ShiftPixelWidgetUtils::SanitizePixelString(Inter.ChosenResult.PlayerSay.ToString())
		: FString();
	if (bIsResult && !PlayerSayClean.IsEmpty())
	{
		const bool bShifted = Inter.bChoseShiftFace;
		if (Border_FollowupBubble)
		{
			Border_FollowupBubble->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			if (bShifted)
			{
				ShiftPixelWidgetUtils::ApplyNineSliceBorder(
					Border_FollowupBubble,
					ThemeAsset ? ThemeAsset->UI_BubbleDark.Get() : nullptr,
					ShiftSliceMargins::SpeechBubble,
					ShiftPixelStyle::BubbleBackBg(),
					FLinearColor::White,
					1.0f);
			}
			else
			{
				// 表态顺着说：淡青天蓝着色职聊发出泡，与对方暖米来信泡形成清晰一问一答
				ShiftPixelWidgetUtils::ApplyNineSliceBorder(
					Border_FollowupBubble,
					ThemeAsset ? ThemeAsset->UI_BubbleLight.Get() : nullptr,
					ShiftSliceMargins::SpeechBubble,
					ShiftPixelStyle::SkyLight(),
					ShiftPixelStyle::SkyLight(),
					1.0f);
			}
			Border_FollowupBubble->SetPadding(FMargin(10.0f, 6.0f, 10.0f, 12.0f));
		}

		if (Txt_FollowupMsg)
		{
			const FString ReplyLine = FString::Printf(
				TEXT("我（%s）：「%s」"),
				bShifted ? TEXT("当场变脸!") : TEXT("顺着说"),
				*PlayerSayClean);
			Txt_FollowupMsg->SetText(FText::FromString(ReplyLine));
			Txt_FollowupMsg->SetColorAndOpacity(FSlateColor(
				bShifted ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_FollowupMsg,
				ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
				ShiftPixelStyle::FontSizeSM,
				bShifted ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
			Txt_FollowupMsg->SetLineHeightPercentage(1.30f);
		}
	}
	else
	{
		if (Border_FollowupBubble)
		{
			Border_FollowupBubble->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Txt_FollowupMsg)
		{
			Txt_FollowupMsg->SetText(FText::GetEmpty());
		}
	}

	// 5. V3.2 精简：去除底部教学提示
	if (Txt_StatusHint)
	{
		Txt_StatusHint->SetText(FText::GetEmpty());
		Txt_StatusHint->SetVisibility(ESlateVisibility::Collapsed);
	}

	BP_OnMessageArrived(true);
}

void UShiftDesktopIMWidget::SetDropHighlight(bool bIsHovered)
{
	const bool bChanged = (bDropHighlighted != bIsHovered);
	bDropHighlighted = bIsHovered;

	ApplyWindowChrome();

	if (bChanged)
	{
		BP_OnDropZoneHoverChanged(bDropHighlighted);
	}
}

bool UShiftDesktopIMWidget::IsScreenPositionInside(const FVector2D& ScreenSpacePos) const
{
	if (!IsVisible())
	{
		return false;
	}

	const UWidget* HitTarget = Border_IMWindow
		? static_cast<const UWidget*>(Border_IMWindow.Get())
		: static_cast<const UWidget*>(this);
	return HitTarget->GetCachedGeometry().IsUnderLocation(ScreenSpacePos);
}

void UShiftDesktopIMWidget::ApplyWindowChrome()
{
	if (Border_DropBadge)
	{
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_DropBadge,
			ThemeAsset.Get(),
			ShiftPixelStyle::BrassGold(),
			FMargin(10.0f, 3.0f, 10.0f, 3.0f));
		Border_DropBadge->SetVisibility(bDropHighlighted
			? ESlateVisibility::HitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (Txt_DropBadge)
	{
		Txt_DropBadge->SetText(FText::FromString(TEXT("松手打出 ▲")));
		Txt_DropBadge->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}

	if (!Border_IMWindow)
	{
		return;
	}

	UTexture2D* DesktopIMTex = ThemeAsset ? ThemeAsset->UI_DesktopIMFrame.Get() : nullptr;
	UTexture2D* DropTex = ThemeAsset ? ThemeAsset->UI_DialogFrame_Drop.Get() : nullptr;
	UTexture2D* FallbackFrameTex = ThemeAsset
		? ((bUrgentMode && ThemeAsset->UI_DialogFrame_Dark) ? ThemeAsset->UI_DialogFrame_Dark.Get() : ThemeAsset->UI_DialogFrame.Get())
		: nullptr;

	if (bDropHighlighted && DropTex)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_IMWindow,
			DropTex,
			ShiftSliceMargins::DialogFrame,
			ShiftPixelStyle::PanelMid(),
			FLinearColor::White,
			1.0f);
	}
	else if (DesktopIMTex)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_IMWindow,
			DesktopIMTex,
			ShiftSliceMargins::DesktopIMFrame,
			ShiftPixelStyle::PanelBg(),
			FLinearColor::White,
			1.0f);
	}
	else
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_IMWindow,
			FallbackFrameTex,
			ShiftSliceMargins::DialogFrame,
			ShiftPixelStyle::PanelBg(),
			FLinearColor::White,
			1.0f);
	}

	// V3.4：让 Box_IMTopRow 直接落入 T_UI_DesktopIMFrame 顶部 22px 蓝色状态栏（y=2..23px）
	// 左侧留白 12+22=34px 精准避开青色图标与绿点（x=8..27px），右侧 14+46=60px 避开窗口三键
	const bool bUsingDesktopChrome = (DesktopIMTex != nullptr && !(bDropHighlighted && DropTex));
	Border_IMWindow->SetPadding(bUsingDesktopChrome
		? FMargin(12.0f, 2.0f, 14.0f, 16.0f)
		: FMargin(16.0f, 14.0f, 18.0f, 16.0f));

	if (Box_IMTopRow)
	{
		if (UVerticalBoxSlot* TopRowSlot = Cast<UVerticalBoxSlot>(Box_IMTopRow->Slot))
		{
			TopRowSlot->SetPadding(bUsingDesktopChrome
				? FMargin(24.0f, 8.0f, 46.0f, 8.0f)
				: FMargin(0.0f, 0.0f, 0.0f, 8.0f));
			TopRowSlot->SetHorizontalAlignment(HAlign_Fill);
			TopRowSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	if (Txt_WindowTitle)
	{
		if (UHorizontalBoxSlot* TitleSlot = Cast<UHorizontalBoxSlot>(Txt_WindowTitle->Slot))
		{
			TitleSlot->SetPadding(FMargin(0.0f));
			TitleSlot->SetHorizontalAlignment(HAlign_Left);
			TitleSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UShiftDesktopIMWidget::ApplySenderHeader(
	const UShiftGameSubsystem* Subsystem,
	const FString& SpeakerName,
	const FString& SpeakerRole,
	EShiftEventType FallbackEventType)
{
	const FString CleanName = ShiftPixelWidgetUtils::SanitizePixelString(SpeakerName);
	FString CleanRole = ShiftPixelWidgetUtils::SanitizePixelString(SpeakerRole);

	// 若原在座同事已爆煲离场，改由桌面职聊远程发声时自动补标（已离场）提示
	if (ThemeAsset && Subsystem)
	{
		const EShiftColleagueId ColId = ThemeAsset->ResolveSpeakerColleagueId(SpeakerName, SpeakerRole);
		if (ColId != EShiftColleagueId::None && Subsystem->GetColleagueState(ColId).bIsLeaves)
		{
			if (!CleanRole.Contains(TEXT("离场")))
			{
				CleanRole = CleanRole.IsEmpty()
					? FString(TEXT("已离场 · 远程留言"))
					: FString::Printf(TEXT("%s · 已离场"), *CleanRole);
			}
		}
	}

	if (Txt_SenderName)
	{
		if (Txt_SenderRole)
		{
			Txt_SenderName->SetText(FText::FromString(CleanName));
		}
		else
		{
			const FString Combined = CleanRole.IsEmpty()
				? CleanName
				: FString::Printf(TEXT("%s · %s"), *CleanName, *CleanRole);
			Txt_SenderName->SetText(FText::FromString(Combined));
		}
		Txt_SenderName->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassGold()));
	}

	if (Txt_SenderRole)
	{
		if (CleanRole.IsEmpty())
		{
			Txt_SenderRole->SetText(FText::GetEmpty());
			Txt_SenderRole->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Txt_SenderRole->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Txt_SenderRole->SetText(FText::FromString(CleanRole));
			Txt_SenderRole->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::SteelHighlight()));
		}
	}

	UTexture2D* AvatarTex = ThemeAsset
		? ThemeAsset->ResolveSpeakerAvatar(SpeakerName, SpeakerRole, FallbackEventType)
		: nullptr;
	UTexture2D* PortraitFrameTex = ThemeAsset
		? ThemeAsset->ResolveSpeakerPortraitFrame(SpeakerName, SpeakerRole, FallbackEventType, AvatarTex)
		: nullptr;

	if (Border_SenderAvatarFrame)
	{
		if (UHorizontalBoxSlot* AvatarHSlot = Cast<UHorizontalBoxSlot>(Border_SenderAvatarFrame->Slot))
		{
			AvatarHSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			AvatarHSlot->SetHorizontalAlignment(HAlign_Left);
			AvatarHSlot->SetVerticalAlignment(VAlign_Center);
		}
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_SenderAvatarFrame,
			PortraitFrameTex,
			ShiftSliceMargins::PortraitBox,
			ShiftPixelStyle::SlotDarkBg(),
			FLinearColor::White,
			1.0f);
		Border_SenderAvatarFrame->SetPadding(FMargin(4.0f));
	}

	ShiftPixelWidgetUtils::ApplyCrispImage(Img_SenderAvatar, AvatarTex, FVector2D(64.0f, 64.0f));
	if (Img_SenderAvatar)
	{
		if (UBorderSlot* ImgBorderSlot = Cast<UBorderSlot>(Img_SenderAvatar->Slot))
		{
			ImgBorderSlot->SetPadding(FMargin(0.0f));
			ImgBorderSlot->SetHorizontalAlignment(HAlign_Center);
			ImgBorderSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UShiftDesktopIMWidget::ApplyTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;
	const FVector2D SmShadow(1.0f, 1.0f);
	const FVector2D LgShadow(2.0f, 2.0f);

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_WindowTitle, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SenderName, FontAsset, ShiftPixelStyle::FontSizeMD, LgShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SenderRole, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_IncomingMsg, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D::ZeroVector);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_FollowupMsg, FontAsset, ShiftPixelStyle::FontSizeSM, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_StatusHint, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DropBadge, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D::ZeroVector);

	if (Txt_IncomingMsg)
	{
		Txt_IncomingMsg->SetLineHeightPercentage(1.30f);
	}
	if (Txt_FollowupMsg)
	{
		Txt_FollowupMsg->SetLineHeightPercentage(1.30f);
	}
}
