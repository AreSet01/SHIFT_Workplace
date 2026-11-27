#include "UI/ShiftDesktopIMWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftTypes.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/RichTextBlock.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "InputCoreTypes.h"
#include "Layout/Geometry.h"
#include "Styling/SlateColor.h"

void UShiftDesktopIMWidget::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureRichIncomingWidgets();
	ApplyWindowChrome();
	ApplyTypography();
}

FReply UShiftDesktopIMWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && bHasExpandableFullText)
	{
		const bool bInsideBubble = Border_IncomingBubble
			? Border_IncomingBubble->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition())
			: true;
		if (bInsideBubble)
		{
			bExpandedFullText = !bExpandedFullText;
			ShiftPixelWidgetUtils::PlayUISound(
				this,
				ThemeAsset.Get(),
				bExpandedFullText ? ShiftPixelWidgetUtils::EShiftUISoundKind::Click : ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel,
				0.76f,
				bExpandedFullText ? 1.12f : 0.98f);
			RefreshIncomingRichText();
			ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UShiftDesktopIMWidget::EnsureRichIncomingWidgets()
{
	if (Rich_IncomingMsg && DynamicIncomingVBox && Txt_ExpandToggleHint)
	{
		return;
	}
	if (!WidgetTree || !Border_IncomingBubble)
	{
		return;
	}

	DynamicIncomingVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Rich_IncomingMsg = WidgetTree->ConstructWidget<URichTextBlock>(URichTextBlock::StaticClass());
	Txt_ExpandToggleHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	if (!DynamicIncomingVBox || !Rich_IncomingMsg || !Txt_ExpandToggleHint)
	{
		return;
	}

	Rich_IncomingMsg->SetAutoWrapText(true);
	Rich_IncomingMsg->SetLineHeightPercentage(1.34f);
	Rich_IncomingMsg->SetVisibility(ESlateVisibility::HitTestInvisible);

	Txt_ExpandToggleHint->SetJustification(ETextJustify::Right);
	Txt_ExpandToggleHint->SetVisibility(ESlateVisibility::Collapsed);

	if (UVerticalBoxSlot* RichSlot = DynamicIncomingVBox->AddChildToVerticalBox(Rich_IncomingMsg))
	{
		RichSlot->SetHorizontalAlignment(HAlign_Fill);
		RichSlot->SetPadding(FMargin(0.0f));
	}
	if (UVerticalBoxSlot* HintSlot = DynamicIncomingVBox->AddChildToVerticalBox(Txt_ExpandToggleHint))
	{
		HintSlot->SetHorizontalAlignment(HAlign_Right);
		HintSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}
	if (Txt_IncomingMsg)
	{
		Txt_IncomingMsg->SetVisibility(ESlateVisibility::Collapsed);
		DynamicIncomingVBox->AddChildToVerticalBox(Txt_IncomingMsg);
	}

	Border_IncomingBubble->SetContent(DynamicIncomingVBox);
}

void UShiftDesktopIMWidget::RefreshIncomingRichText()
{
	EnsureRichIncomingWidgets();

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;
	if (!CachedRichStyleTable ||
		CachedRichFontAsset.Get() != FontAsset ||
		bCachedRichMismatchAngry != bMismatchAngryMode)
	{
		CachedRichStyleTable = ShiftPixelWidgetUtils::CreatePixelRichTextStyleSet(
			this,
			FontAsset,
			bMismatchAngryMode ? ShiftPixelStyle::FontSizeMD : ShiftPixelStyle::FontSizeSM,
			bMismatchAngryMode ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::BubbleInk(),
			bMismatchAngryMode,
			bMismatchAngryMode ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
		CachedRichFontAsset = FontAsset;
		bCachedRichMismatchAngry = bMismatchAngryMode;
		if (Rich_IncomingMsg && CachedRichStyleTable)
		{
			Rich_IncomingMsg->SetTextStyleSet(CachedRichStyleTable);
		}
	}

	const FString& DisplayRaw = (!bHasExpandableFullText || bExpandedFullText)
		? CachedFullIncomingText
		: CachedConciseIncomingText;
	const FString HighlightedMarkup = bMismatchAngryMode
		? ShiftPixelWidgetUtils::EscapeRichTextMarkup(DisplayRaw)
		: ShiftPixelWidgetUtils::FormatRichKeywords(DisplayRaw, 3);

	if (Rich_IncomingMsg)
	{
		if (CachedRichStyleTable && Rich_IncomingMsg->GetTextStyleSet() != CachedRichStyleTable)
		{
			Rich_IncomingMsg->SetTextStyleSet(CachedRichStyleTable);
		}
		Rich_IncomingMsg->SetText(FText::FromString(HighlightedMarkup));
		Rich_IncomingMsg->SetLineHeightPercentage(1.34f);
		Rich_IncomingMsg->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (Txt_IncomingMsg)
	{
		Txt_IncomingMsg->SetText(FText::FromString(DisplayRaw));
		Txt_IncomingMsg->SetVisibility(Rich_IncomingMsg ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}

	if (Txt_ExpandToggleHint)
	{
		if (bHasExpandableFullText)
		{
			Txt_ExpandToggleHint->SetText(FText::FromString(bExpandedFullText ? TEXT("收起 ▲") : TEXT("展开原文 ▼")));
			Txt_ExpandToggleHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::SteelLight()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_ExpandToggleHint,
				FontAsset,
				ShiftPixelStyle::FontSizeXS,
				FVector2D::ZeroVector);
			Txt_ExpandToggleHint->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Txt_ExpandToggleHint->SetText(FText::GetEmpty());
			Txt_ExpandToggleHint->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Border_IncomingBubble)
	{
		Border_IncomingBubble->SetCursor(bHasExpandableFullText ? EMouseCursor::Hand : EMouseCursor::Default);
	}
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
	bMismatchAngryMode = Subsystem->IsMismatchBeatActive() && !Subsystem->GetEventReactionText().IsEmpty();
	if (bMismatchAngryMode && bDropHighlighted)
	{
		bDropHighlighted = false;
		BP_OnDropZoneHoverChanged(false);
	}
	const FShiftEventDefinition& CurrentEvent = Subsystem->GetCurrentEvent();
	const bool bResolved = Subsystem->IsPhaseResolved();

	ApplyWindowChrome();
	ApplyTypography();

	// 1. 职聊窗蓝色顶栏状态文案（V3.4 精简：去除“职场通 · ”前缀；不切题顿挫期区分软容错提示 vs 正式红警）
	const bool bSoftGraceMode = bMismatchAngryMode && Subsystem->IsSoftGraceMismatchActive();
	if (Txt_WindowTitle)
	{
		const TCHAR* TitleLabel = bMismatchAngryMode
			? (bSoftGraceMode ? TEXT("读空气提示") : TEXT("答非所问!"))
			: TEXT("新消息");
		Txt_WindowTitle->SetText(FText::FromString(TitleLabel));
		Txt_WindowTitle->SetColorAndOpacity(FSlateColor(
			bMismatchAngryMode ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PureWhite()));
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

	// 3. 对方来信气泡（不切题顿挫期：软容错走暖琥珀金提示泡，正式误出走深红警报泡；常态为暖米泡）
	if (Border_IncomingBubble)
	{
		if (bMismatchAngryMode)
		{
			FSlateBrush AngryBubbleBrush;
			AngryBubbleBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
			AngryBubbleBrush.TintColor = FSlateColor(bSoftGraceMode
				? ShiftPixelStyle::FromHex(TEXT("#4A2B0A"))
				: ShiftPixelStyle::FromHex(TEXT("#5A0D1C")));
			AngryBubbleBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
			AngryBubbleBrush.OutlineSettings.Color = FSlateColor(bSoftGraceMode
				? ShiftPixelStyle::BrassGold()
				: ShiftPixelStyle::Red());
			AngryBubbleBrush.OutlineSettings.Width = 3.0f;
			AngryBubbleBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
			AngryBubbleBrush.OutlineSettings.bUseBrushTransparency = false;
			Border_IncomingBubble->SetBrush(AngryBubbleBrush);
			Border_IncomingBubble->SetBrushColor(FLinearColor::White);
		}
		else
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
		}
		Border_IncomingBubble->SetPadding(FMargin(14.0f, 12.0f, 14.0f, 14.0f));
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
				bMismatchAngryMode
					? (bSoftGraceMode ? ShiftPixelStyle::FromHex(TEXT("#4A2B0A")) : ShiftPixelStyle::FromHex(TEXT("#5A0D1C")))
					: ShiftPixelStyle::BubbleFrontBg());
		}
		else
		{
			Img_IncomingTailTop->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 3.5 [V4 B+D方案] 不切题顿挫期就地显示怒怼台词；常态默认展示 1 行精炼核心句 + 关键词高亮
	if (bMismatchAngryMode)
	{
		const FString AngryClean = ShiftPixelWidgetUtils::SanitizePixelString(Subsystem->GetEventReactionText().ToString());
		const FString AngryLine = FString::Printf(TEXT("「%s」"), *AngryClean);
		CachedFullIncomingText = AngryLine;
		CachedConciseIncomingText = AngryLine;
		bHasExpandableFullText = false;
		bExpandedFullText = true;
	}
	else
	{
		const FString FullClean = ShiftPixelWidgetUtils::SanitizePixelString(CurrentEvent.DialogueText.ToString());
		const FString ConciseClean = ShiftPixelWidgetUtils::GetConciseEventDialogue(CurrentEvent.EventId, FullClean);
		if (LastDisplayedEventId != CurrentEvent.EventId)
		{
			LastDisplayedEventId = CurrentEvent.EventId;
			bExpandedFullText = false;
		}
		CachedFullIncomingText = FullClean;
		CachedConciseIncomingText = ConciseClean;
		bHasExpandableFullText = (!ConciseClean.IsEmpty() && ConciseClean != FullClean);
	}
	RefreshIncomingRichText();

	// 4. V3.2 独立拆出：不匹配反问由 UShiftMainWidget::Border_MismatchPopup 单独弹出，职聊窗内不挤占行内气泡
	bHasPendingResultReply = false;
	bPlayerReplyRevealed = true;
	if (Border_FollowupBubble)
	{
		ShiftPixelWidgetUtils::TriggerSmoothReplyUnfold(WidgetTree, Border_FollowupBubble, false, false);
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
	bMismatchAngryMode = false;
	if (bDropHighlighted)
	{
		bDropHighlighted = false;
		BP_OnDropZoneHoverChanged(false);
	}

	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const FShiftEventDefinition& CurrentEvent = Subsystem->GetCurrentEvent();
	const FShiftChoiceTimeInteraction& Inter = Subsystem->GetActiveInteraction();
	const bool bIsResult = (FlowState == EShiftFlowState::ShiftResult);
	if (!bIsResult)
	{
		bPlayerReplyRevealed = true;
	}

	ApplyWindowChrome();
	ApplyTypography();

	// 1. 职聊蓝色顶栏状态文案（若正在播放发送短信飞行过渡则暂显“发送中...”，落地后切“回复已送达”）
	if (Txt_WindowTitle)
	{
		const TCHAR* StatusTitle = bIsResult
			? (bPlayerReplyRevealed ? TEXT("回复已送达") : TEXT("发送中..."))
			: TEXT("紧急追问!");
		Txt_WindowTitle->SetText(FText::FromString(StatusTitle));
		Txt_WindowTitle->SetColorAndOpacity(FSlateColor(
			(bIsResult && bPlayerReplyRevealed) ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight()));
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
		Border_IncomingBubble->SetPadding(FMargin(14.0f, 12.0f, 14.0f, 14.0f));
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

	// 二段追问保留完整线索，叠加关键词高亮便于瞬时捕捉语气与陷阱
	const FString ReplyFullClean = ShiftPixelWidgetUtils::SanitizePixelString(Inter.CurrentBranch.ReplyText.ToString());
	CachedFullIncomingText = ReplyFullClean;
	CachedConciseIncomingText = ReplyFullClean;
	bHasExpandableFullText = false;
	bExpandedFullText = true;
	RefreshIncomingRichText();

	// 4. ShiftResult 状态下在 Border_FollowupBubble 展示玩家已发送的回复泡泡（支持发短信飞行过渡落位后再显露）
	const FString PlayerSayClean = bIsResult
		? ShiftPixelWidgetUtils::SanitizePixelString(Inter.ChosenResult.PlayerSay.ToString())
		: FString();
	bHasPendingResultReply = (bIsResult && !PlayerSayClean.IsEmpty());
	if (bHasPendingResultReply)
	{
		const bool bShifted = Inter.bChoseShiftFace;
		if (Border_FollowupBubble)
		{
			ShiftPixelWidgetUtils::TriggerSmoothReplyUnfold(WidgetTree, Border_FollowupBubble, bPlayerReplyRevealed, false);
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
			Border_FollowupBubble->SetPadding(FMargin(14.0f, 11.0f, 14.0f, 18.0f));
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
			ShiftPixelWidgetUtils::TriggerSmoothReplyUnfold(WidgetTree, Border_FollowupBubble, false, false);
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

void UShiftDesktopIMWidget::SetPlayerReplyRevealed(bool bRevealed)
{
	const bool bJustRevealing = (bRevealed && !bPlayerReplyRevealed && bHasPendingResultReply);
	bPlayerReplyRevealed = bRevealed;
	if (Border_FollowupBubble)
	{
		ShiftPixelWidgetUtils::TriggerSmoothReplyUnfold(
			WidgetTree,
			Border_FollowupBubble,
			bHasPendingResultReply && bPlayerReplyRevealed,
			bJustRevealing);
	}
	if (Txt_WindowTitle && bUrgentMode && bHasPendingResultReply)
	{
		Txt_WindowTitle->SetText(FText::FromString(bPlayerReplyRevealed ? TEXT("回复已送达") : TEXT("发送中...")));
		Txt_WindowTitle->SetColorAndOpacity(FSlateColor(
			bPlayerReplyRevealed ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight()));
	}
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
			bMismatchAngryMode ? FLinearColor(1.24f, 0.46f, 0.52f, 1.0f) : FLinearColor::White,
			1.0f);
	}
	else
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_IMWindow,
			FallbackFrameTex,
			ShiftSliceMargins::DialogFrame,
			bMismatchAngryMode ? ShiftPixelStyle::FromHex(TEXT("#5A0D1C")) : ShiftPixelStyle::PanelBg(),
			bMismatchAngryMode ? FLinearColor(1.24f, 0.46f, 0.52f, 1.0f) : FLinearColor::White,
			1.0f);
	}

	// V3.4：让 Box_IMTopRow 精准居中落入 T_UI_DesktopIMFrame 顶部蓝条内框（实测 Top=4.5 偏高 3.5px、Top=8.0 偏低 4.5px -> 精确插值 Top=6.0 / Bottom=10.0）
	const bool bUsingDesktopChrome = (DesktopIMTex != nullptr && !(bDropHighlighted && DropTex));
	Border_IMWindow->SetPadding(bUsingDesktopChrome
		? FMargin(12.0f, 2.0f, 14.0f, 16.0f)
		: FMargin(16.0f, 14.0f, 18.0f, 16.0f));

	if (Box_IMTopRow)
	{
		if (UVerticalBoxSlot* TopRowSlot = Cast<UVerticalBoxSlot>(Box_IMTopRow->Slot))
		{
			TopRowSlot->SetPadding(bUsingDesktopChrome
				? FMargin(24.0f, 6.0f, 46.0f, 10.0f)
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

	bool bSpeakerStressedOrAngry = false;
	if (ThemeAsset && Subsystem)
	{
		const EShiftColleagueId ColId = ThemeAsset->ResolveSpeakerColleagueId(SpeakerName, SpeakerRole);
		if (ColId != EShiftColleagueId::None)
		{
			const FShiftColleagueRunTime ColState = Subsystem->GetColleagueState(ColId);
			bSpeakerStressedOrAngry = UShiftUIThemeDataAsset::IsColleagueHighBlame(ColState.CurrentBlame, ColState.bIsLeaves) || bMismatchAngryMode;
		}
		else
		{
			const bool bPlayerHighBlame = UShiftUIThemeDataAsset::IsPlayerHighBlame(Subsystem->GetBlame());
			const bool bConfrontation = bUrgentMode && (Subsystem->GetFlowState() == EShiftFlowState::ShiftChoosing);
			bSpeakerStressedOrAngry = bPlayerHighBlame || bMismatchAngryMode || bConfrontation;
		}
	}

	UTexture2D* AvatarTex = ThemeAsset
		? ThemeAsset->ResolveSpeakerAvatar(SpeakerName, SpeakerRole, FallbackEventType, bSpeakerStressedOrAngry)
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
		Border_SenderAvatarFrame->SetPadding(FMargin(6.0f, 6.0f, 6.0f, 4.0f));
		Border_SenderAvatarFrame->SetClipping(EWidgetClipping::ClipToBounds);
	}

	ShiftPixelWidgetUtils::ApplyCrispImage(Img_SenderAvatar, AvatarTex, FVector2D(64.0f, 64.0f));
	if (Img_SenderAvatar)
	{
		if (UBorderSlot* ImgBorderSlot = Cast<UBorderSlot>(Img_SenderAvatar->Slot))
		{
			ImgBorderSlot->SetHorizontalAlignment(HAlign_Center);
			ImgBorderSlot->SetVerticalAlignment(VAlign_Bottom);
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
	if (Rich_IncomingMsg)
	{
		RefreshIncomingRichText();
	}
}
