#include "UI/ShiftDesktopIMWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Core/ShiftTypes.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/RichTextBlock.h"
#include "Components/SizeBox.h"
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

void UShiftDesktopIMWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!IsVisible())
	{
		return;
	}

	UpdateExpandHintInteractiveVisual(InDeltaTime);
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
			ExpandHintPopRemaining = 0.18f;
			ShiftPixelWidgetUtils::PlayUISound(
				this,
				ThemeAsset.Get(),
				bExpandedFullText ? ShiftPixelWidgetUtils::EShiftUISoundKind::Click : ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel,
				0.76f,
				bExpandedFullText ? 1.12f : 0.98f);
			RefreshIncomingRichText(/*bAnimateTransition=*/true);
			ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UShiftDesktopIMWidget::EnsureRichIncomingWidgets()
{
	if (DynamicIncomingVBox && Size_IncomingBodyClip && Overlay_IncomingBody && Rich_IncomingMsg && Rich_OutgoingMsg && Txt_ExpandToggleHint)
	{
		return;
	}
	if (!WidgetTree || !Border_IncomingBubble)
	{
		return;
	}

	DynamicIncomingVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DynamicIncomingVBox"));
	Size_IncomingBodyClip = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_IncomingBodyClip"));
	Overlay_IncomingBody = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Overlay_IncomingBody"));
	Rich_OutgoingMsg = WidgetTree->ConstructWidget<URichTextBlock>(URichTextBlock::StaticClass(), TEXT("Rich_OutgoingMsg"));
	Rich_IncomingMsg = WidgetTree->ConstructWidget<URichTextBlock>(URichTextBlock::StaticClass(), TEXT("Rich_IncomingMsg"));
	Txt_ExpandToggleHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_ExpandToggleHint"));
	if (!DynamicIncomingVBox || !Size_IncomingBodyClip || !Overlay_IncomingBody || !Rich_OutgoingMsg || !Rich_IncomingMsg || !Txt_ExpandToggleHint)
	{
		return;
	}

	Rich_OutgoingMsg->SetAutoWrapText(true);
	Rich_OutgoingMsg->SetLineHeightPercentage(1.34f);
	Rich_OutgoingMsg->SetVisibility(ESlateVisibility::Collapsed);

	Rich_IncomingMsg->SetAutoWrapText(true);
	Rich_IncomingMsg->SetLineHeightPercentage(1.34f);
	Rich_IncomingMsg->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (UOverlaySlot* OutSlot = Overlay_IncomingBody->AddChildToOverlay(Rich_OutgoingMsg))
	{
		OutSlot->SetHorizontalAlignment(HAlign_Fill);
		OutSlot->SetVerticalAlignment(VAlign_Top);
	}
	if (UOverlaySlot* ActiveSlot = Overlay_IncomingBody->AddChildToOverlay(Rich_IncomingMsg))
	{
		ActiveSlot->SetHorizontalAlignment(HAlign_Fill);
		ActiveSlot->SetVerticalAlignment(VAlign_Top);
	}
	Size_IncomingBodyClip->SetContent(Overlay_IncomingBody);
	Size_IncomingBodyClip->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	Txt_ExpandToggleHint->SetJustification(ETextJustify::Right);
	Txt_ExpandToggleHint->SetRenderTransformPivot(FVector2D(1.0f, 0.5f));
	Txt_ExpandToggleHint->SetVisibility(ESlateVisibility::Collapsed);

	if (UVerticalBoxSlot* RichSlot = DynamicIncomingVBox->AddChildToVerticalBox(Size_IncomingBodyClip))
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

void UShiftDesktopIMWidget::RefreshIncomingRichText(bool bAnimateTransition)
{
	EnsureRichIncomingWidgets();

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const bool bAlertBubbleStyle = bMismatchAngryMode || bBossInterjectMode;
	if (!CachedRichStyleTable ||
		CachedRichFontAsset.Get() != FontAsset ||
		bCachedRichMismatchAngry != bAlertBubbleStyle)
	{
		CachedRichStyleTable = ShiftPixelWidgetUtils::CreatePixelRichTextStyleSet(
			this,
			FontAsset,
			bAlertBubbleStyle ? ShiftPixelStyle::FontSizeMD : ShiftPixelStyle::FontSizeSM,
			bAlertBubbleStyle ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::BubbleInk(),
			bAlertBubbleStyle,
			bAlertBubbleStyle ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
		CachedRichFontAsset = FontAsset;
		bCachedRichMismatchAngry = bAlertBubbleStyle;
		if (Rich_IncomingMsg && CachedRichStyleTable)
		{
			Rich_IncomingMsg->SetTextStyleSet(CachedRichStyleTable);
		}
		if (Rich_OutgoingMsg && CachedRichStyleTable)
		{
			Rich_OutgoingMsg->SetTextStyleSet(CachedRichStyleTable);
		}
	}

	const FString& DisplayRaw = (!bHasExpandableFullText || bExpandedFullText)
		? CachedFullIncomingText
		: CachedConciseIncomingText;
	const FString HighlightedMarkup = bAlertBubbleStyle
		? ShiftPixelWidgetUtils::EscapeRichTextMarkup(DisplayRaw)
		: ShiftPixelWidgetUtils::FormatRichKeywords(DisplayRaw, 3);

	if (Rich_IncomingMsg)
	{
		if (CachedRichStyleTable && Rich_IncomingMsg->GetTextStyleSet() != CachedRichStyleTable)
		{
			Rich_IncomingMsg->SetTextStyleSet(CachedRichStyleTable);
		}
		if (Rich_OutgoingMsg && CachedRichStyleTable && Rich_OutgoingMsg->GetTextStyleSet() != CachedRichStyleTable)
		{
			Rich_OutgoingMsg->SetTextStyleSet(CachedRichStyleTable);
		}
		Rich_IncomingMsg->SetLineHeightPercentage(1.34f);
		if (Rich_OutgoingMsg)
		{
			Rich_OutgoingMsg->SetLineHeightPercentage(1.34f);
		}

		if (bAnimateTransition && Size_IncomingBodyClip && LastRenderedRichMarkup != HighlightedMarkup)
		{
			ShiftPixelWidgetUtils::TriggerSmoothDialogueExpand(
				Size_IncomingBodyClip,
				Rich_IncomingMsg,
				Rich_OutgoingMsg,
				Border_IncomingBubble,
				LastRenderedRichMarkup,
				HighlightedMarkup,
				bExpandedFullText,
				FVector2D(0.5, 0.0));
		}
		else
		{
			if (LastRenderedRichMarkup != HighlightedMarkup)
			{
				ShiftPixelWidgetUtils::CancelSmoothDialogueExpand(
					Size_IncomingBodyClip,
					Rich_IncomingMsg,
					Rich_OutgoingMsg,
					Border_IncomingBubble);
			}
			Rich_IncomingMsg->SetText(FText::FromString(HighlightedMarkup));
			Rich_IncomingMsg->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		LastRenderedRichMarkup = HighlightedMarkup;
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
			Txt_ExpandToggleHint->SetText(FText::FromString(bExpandedFullText
				? ShiftLoc::Pick(TEXT("COLLAPSE ^"), TEXT("收起 ▲"))
				: ShiftLoc::Pick(TEXT("EXPAND v"), TEXT("展开原文 ▼"))));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_ExpandToggleHint,
				FontAsset,
				ShiftPixelStyle::FontSizeXS,
				FVector2D::ZeroVector);
			Txt_ExpandToggleHint->SetVisibility(ESlateVisibility::HitTestInvisible);
			UpdateExpandHintInteractiveVisual(0.0f);
		}
		else
		{
			ExpandHoverAlpha = 0.0f;
			ExpandHintPopRemaining = 0.0f;
			Txt_ExpandToggleHint->SetText(FText::GetEmpty());
			Txt_ExpandToggleHint->SetRenderTranslation(FVector2D::ZeroVector);
			Txt_ExpandToggleHint->SetRenderScale(FVector2D(1.0, 1.0));
			Txt_ExpandToggleHint->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Border_IncomingBubble)
	{
		Border_IncomingBubble->SetCursor(bHasExpandableFullText ? EMouseCursor::Hand : EMouseCursor::Default);
	}
}

void UShiftDesktopIMWidget::UpdateExpandHintInteractiveVisual(float InDeltaTime)
{
	if (!Txt_ExpandToggleHint || !bHasExpandableFullText || !Txt_ExpandToggleHint->IsVisible())
	{
		return;
	}

	const bool bHovered = Border_IncomingBubble && Border_IncomingBubble->IsHovered() && !bDropHighlighted;
	if (InDeltaTime > 0.0f)
	{
		ExpandHoverAlpha = FMath::FInterpTo(ExpandHoverAlpha, bHovered ? 1.0f : 0.0f, InDeltaTime, 12.0f);
		if (ExpandHoverAlpha > 0.02f)
		{
			ExpandHoverPulseClock += InDeltaTime;
		}
		else
		{
			ExpandHoverPulseClock = 0.0f;
		}
		if (ExpandHintPopRemaining > 0.0f)
		{
			ExpandHintPopRemaining = FMath::Max(0.0f, ExpandHintPopRemaining - InDeltaTime);
		}
	}

	const FLinearColor BaseCol = ShiftPixelStyle::SteelLight();
	const FLinearColor HoverCol = ShiftPixelStyle::OceanBlue();
	Txt_ExpandToggleHint->SetColorAndOpacity(FSlateColor(FMath::Lerp(BaseCol, HoverCol, ExpandHoverAlpha)));

	const float HoverBreath = (ExpandHoverAlpha > 0.02f)
		? FMath::Sin(ExpandHoverPulseClock * 5.2f) * 1.5f * ExpandHoverAlpha
		: 0.0f;
	const float DirectionBias = bExpandedFullText ? -0.8f : 0.8f;
	Txt_ExpandToggleHint->SetRenderTranslation(FVector2D(0.0, static_cast<double>(DirectionBias * ExpandHoverAlpha + HoverBreath)));

	float PopScale = 1.0f;
	if (ExpandHintPopRemaining > 0.0f)
	{
		const float PopT = 1.0f - (ExpandHintPopRemaining / 0.18f);
		PopScale += FMath::Sin(PopT * PI) * 0.14f;
	}
	const float FinalScale = (1.0f + 0.04f * ExpandHoverAlpha) * PopScale;
	Txt_ExpandToggleHint->SetRenderScale(FVector2D(FinalScale, FinalScale));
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
	bBossInterjectMode = false;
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
			? (bSoftGraceMode
				? ShiftLoc::Pick(TEXT("READ THE ROOM"), TEXT("读空气提示"))
				: ShiftLoc::Pick(TEXT("OFF-TOPIC!"), TEXT("答非所问!")))
			: ShiftLoc::Pick(TEXT("NEW MESSAGE"), TEXT("新消息"));
		Txt_WindowTitle->SetText(FText::FromString(TitleLabel));
		Txt_WindowTitle->SetColorAndOpacity(FSlateColor(
			bMismatchAngryMode ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PureWhite()));
	}

	// [V5 周一训练轮] 仅周一常态展示紧凑中性事件分类便签（推进 / 翻车 / 横事），严格贴合 22px 蓝顶栏不撑高；周二起自动摘除
	const bool bShowMondayEventTag = (Subsystem->GetDayIndex() == 0) && !bMismatchAngryMode;
	if (Border_EventTypeTag && Txt_EventType)
	{
		if (bShowMondayEventTag)
		{
			FLinearColor TagColor = ShiftPixelStyle::FromHex(TEXT("#2B6CB0"));
			switch (CurrentEvent.EventType)
			{
			case EShiftEventType::TypeA: TagColor = ShiftPixelStyle::FromHex(TEXT("#2B6CB0")); break;
			case EShiftEventType::TypeB: TagColor = ShiftPixelStyle::FromHex(TEXT("#C05621")); break;
			case EShiftEventType::TypeC: TagColor = ShiftPixelStyle::FromHex(TEXT("#6B46C1")); break;
			default: break;
			}
			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_EventTypeTag,
				ThemeAsset.Get(),
				TagColor,
				FMargin(6.0f, 0.5f, 6.0f, 0.5f));
			Border_EventTypeTag->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

			Txt_EventType->SetText(FText::FromString(ShiftPixelWidgetUtils::GetEventTypeCompactTag(CurrentEvent.EventType)));
			Txt_EventType->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_EventType,
				ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
				ShiftPixelStyle::FontSizeXS,
				FVector2D(1.0f, 1.0f));
			Txt_EventType->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Border_EventTypeTag->SetVisibility(ESlateVisibility::Collapsed);
			Txt_EventType->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	else
	{
		if (Border_EventTypeTag) { Border_EventTypeTag->SetVisibility(ESlateVisibility::Collapsed); }
		if (Txt_EventType)       { Txt_EventType->SetVisibility(ESlateVisibility::Collapsed); }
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
		const FString AngryLine = ShiftLoc::IsEN()
			? FString::Printf(TEXT("\"%s\""), *AngryClean)
			: FString::Printf(TEXT("「%s」"), *AngryClean);
		CachedFullIncomingText = AngryLine;
		CachedConciseIncomingText = AngryLine;
		bHasExpandableFullText = false;
		bExpandedFullText = true;
	}
	else
	{
		const FString FullClean = ShiftPixelWidgetUtils::SanitizePixelString(CurrentEvent.DialogueText.ToString());
		const FString ConciseRaw = CurrentEvent.ConciseText.IsEmpty()
			? FullClean
			: ShiftPixelWidgetUtils::SanitizePixelString(CurrentEvent.ConciseText.ToString());
		const FString ConciseClean = ConciseRaw.IsEmpty() ? FullClean : ConciseRaw;
		if (LastDisplayedEventId != CurrentEvent.EventId)
		{
			LastDisplayedEventId = CurrentEvent.EventId;
			bExpandedFullText = false;
		}
		CachedFullIncomingText = FullClean;
		CachedConciseIncomingText = ConciseClean;
		bHasExpandableFullText = (!ConciseClean.IsEmpty() && ConciseClean != FullClean);
	}
	RefreshIncomingRichText(/*bAnimateTransition=*/false);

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
	bBossInterjectMode = bIsResult && !Inter.ChosenResult.InterjectQuote.IsEmpty();
	if (!bIsResult)
	{
		bPlayerReplyRevealed = true;
	}

	ApplyWindowChrome();
	ApplyTypography();

	const FText InterjectSpeaker = !Inter.ChosenResult.InterjectSpeakerName.IsEmpty()
		? Inter.ChosenResult.InterjectSpeakerName
		: ShiftLoc::Text(TEXT("Director Vance"), TEXT("王总监"));
	const FString InterjectSpeakerStr = InterjectSpeaker.ToString();
	const bool bIsHRInterject = bBossInterjectMode && (
		InterjectSpeakerStr.Contains(TEXT("HR"), ESearchCase::IgnoreCase) ||
		InterjectSpeakerStr.Contains(TEXT("人事")) ||
		InterjectSpeakerStr.Contains(TEXT("Brenda"), ESearchCase::IgnoreCase));

	// 1. 职聊顶栏状态文案（上司/HR空降定责时标红预警；否则若正在播放发送短信飞行过渡则暂显“发送中...”，落地后切“回复已送达”）
	if (Txt_WindowTitle)
	{
		const TCHAR* StatusTitle = bBossInterjectMode
			? (bIsHRInterject
				? ShiftLoc::Pick(TEXT("HR INTERJECTS!"), TEXT("人事介入通报!"))
				: ShiftLoc::Pick(TEXT("BOSS INTERJECTS!"), TEXT("上司介入定责!")))
			: (bIsResult
				? (bPlayerReplyRevealed
					? ShiftLoc::Pick(TEXT("REPLY SENT"), TEXT("回复已送达"))
					: ShiftLoc::Pick(TEXT("SENDING..."), TEXT("发送中...")))
				: ShiftLoc::Pick(TEXT("FOLLOW-UP!"), TEXT("紧急追问!")));
		Txt_WindowTitle->SetText(FText::FromString(StatusTitle));
		Txt_WindowTitle->SetColorAndOpacity(FSlateColor(
			bBossInterjectMode
				? ShiftPixelStyle::BrassHighlight()
				: ((bIsResult && bPlayerReplyRevealed) ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight())));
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

	// 2. 回应人头像与身份（同级冲突被抓现行时切换为空降定责的王总监或HR姐姐）
	const FText EffectiveSpeaker = bBossInterjectMode
		? InterjectSpeaker
		: (!Inter.CurrentBranch.ResponderName.IsEmpty()
			? Inter.CurrentBranch.ResponderName
			: CurrentEvent.SpeakerName);
	const FString EffectiveRole = bBossInterjectMode
		? (bIsHRInterject
			? ShiftLoc::Str(TEXT("HR Specialist"), TEXT("人事专员"))
			: ShiftLoc::Str(TEXT("Department Director"), TEXT("部门总监")))
		: (EffectiveSpeaker.EqualTo(CurrentEvent.SpeakerName)
			? CurrentEvent.SpeakerRole.ToString()
			: FString());
	ApplySenderHeader(
		Subsystem,
		EffectiveSpeaker.ToString(),
		EffectiveRole,
		CurrentEvent.EventType);

	// 3. 对方追问/反驳来信泡（上司/HR空降定责时改为深红警报泡；常态为无底尾暖米泡 + 顶部左上尖角直指上方头像）
	if (Border_IncomingBubble)
	{
		if (bBossInterjectMode)
		{
			FSlateBrush AlertBubbleBrush;
			AlertBubbleBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
			AlertBubbleBrush.TintColor = FSlateColor(ShiftPixelStyle::FromHex(TEXT("#5A0D1C")));
			AlertBubbleBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
			AlertBubbleBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::Red());
			AlertBubbleBrush.OutlineSettings.Width = 3.0f;
			AlertBubbleBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
			AlertBubbleBrush.OutlineSettings.bUseBrushTransparency = false;
			Border_IncomingBubble->SetBrush(AlertBubbleBrush);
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
				bBossInterjectMode
					? ShiftPixelStyle::FromHex(TEXT("#5A0D1C"))
					: ShiftPixelStyle::BubbleFrontBg());
		}
		else
		{
			Img_IncomingTailTop->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 上司/HR空降定责时展示直接喊话；其余二段追问保留完整线索并叠加关键词高亮
	if (bBossInterjectMode)
	{
		const FString QuoteClean = ShiftPixelWidgetUtils::SanitizePixelString(Inter.ChosenResult.InterjectQuote.ToString());
		const FString QuoteLine = ShiftLoc::IsEN()
			? FString::Printf(TEXT("\"%s\""), *QuoteClean)
			: FString::Printf(TEXT("「%s」"), *QuoteClean);
		CachedFullIncomingText = QuoteLine;
		CachedConciseIncomingText = QuoteLine;
	}
	else
	{
		const FString ReplyFullClean = ShiftPixelWidgetUtils::SanitizePixelString(Inter.CurrentBranch.ReplyText.ToString());
		CachedFullIncomingText = ReplyFullClean;
		CachedConciseIncomingText = ReplyFullClean;
	}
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
			const FString ReplyLine = ShiftLoc::IsEN()
				? FString::Printf(TEXT("Me: %s"), *PlayerSayClean)
				: FString::Printf(TEXT("我：%s"), *PlayerSayClean);
			Txt_FollowupMsg->SetText(FText::FromString(ReplyLine));
			Txt_FollowupMsg->SetColorAndOpacity(FSlateColor(
				bShifted ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_FollowupMsg,
				ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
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
	if (Txt_WindowTitle && bUrgentMode && bHasPendingResultReply && !bBossInterjectMode)
	{
		Txt_WindowTitle->SetText(FText::FromString(bPlayerReplyRevealed
			? ShiftLoc::Pick(TEXT("REPLY SENT"), TEXT("回复已送达"))
			: ShiftLoc::Pick(TEXT("SENDING..."), TEXT("发送中..."))));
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
		Txt_DropBadge->SetText(FText::FromString(ShiftLoc::Pick(TEXT("DROP TO PLAY!"), TEXT("松手打出 ▲"))));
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

	const bool bAlertChrome = bMismatchAngryMode || bBossInterjectMode;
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
			bAlertChrome ? FLinearColor(1.24f, 0.46f, 0.52f, 1.0f) : FLinearColor::White,
			1.0f);
	}
	else
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_IMWindow,
			FallbackFrameTex,
			ShiftSliceMargins::DialogFrame,
			bAlertChrome ? ShiftPixelStyle::FromHex(TEXT("#5A0D1C")) : ShiftPixelStyle::PanelBg(),
			bAlertChrome ? FLinearColor(1.24f, 0.46f, 0.52f, 1.0f) : FLinearColor::White,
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
				: (ShiftLoc::IsEN()
					? FString::Printf(TEXT("%s - %s"), *CleanName, *CleanRole)
					: FString::Printf(TEXT("%s · %s"), *CleanName, *CleanRole));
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
			bSpeakerStressedOrAngry = bPlayerHighBlame || bMismatchAngryMode || bBossInterjectMode || bConfrontation;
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
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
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
