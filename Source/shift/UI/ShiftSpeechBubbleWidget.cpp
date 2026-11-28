#include "UI/ShiftSpeechBubbleWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Core/ShiftTypes.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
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

void UShiftSpeechBubbleWidget::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureRichDialogueWidgets();
	ApplyBubbleChrome();
	ApplyTypography();
	ApplyTailDirection(bTailPointsLeft);
}

void UShiftSpeechBubbleWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!IsVisible())
	{
		return;
	}

	UpdateExpandHintInteractiveVisual(InDeltaTime);
}

FReply UShiftSpeechBubbleWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && bHasExpandableFullText)
	{
		const bool bInsideBubble = Border_BubbleFrame
			? Border_BubbleFrame->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition())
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
			RefreshDialogueRichText(/*bAnimateTransition=*/true);
			ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UShiftSpeechBubbleWidget::EnsureRichDialogueWidgets()
{
	if (Size_DialogueBodyClip && Overlay_DialogueBody && Rich_DialogueBody && Rich_OutgoingBody && Txt_ExpandToggleHint)
	{
		return;
	}
	if (!WidgetTree)
	{
		return;
	}

	UPanelWidget* ContainerPanel = nullptr;
	if (Txt_DialogueBody)
	{
		ContainerPanel = Txt_DialogueBody->GetParent();
	}
	if (!ContainerPanel && Border_BubbleFrame)
	{
		ContainerPanel = Cast<UPanelWidget>(Border_BubbleFrame->GetContent());
	}
	if (!ContainerPanel)
	{
		return;
	}

	Size_DialogueBodyClip = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_DialogueBodyClip"));
	Overlay_DialogueBody = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Overlay_DialogueBody"));
	Rich_OutgoingBody = WidgetTree->ConstructWidget<URichTextBlock>(URichTextBlock::StaticClass(), TEXT("Rich_OutgoingBody"));
	Rich_DialogueBody = WidgetTree->ConstructWidget<URichTextBlock>(URichTextBlock::StaticClass(), TEXT("Rich_DialogueBody"));
	Txt_ExpandToggleHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_ExpandToggleHint"));
	if (!Size_DialogueBodyClip || !Overlay_DialogueBody || !Rich_OutgoingBody || !Rich_DialogueBody || !Txt_ExpandToggleHint)
	{
		return;
	}

	Rich_OutgoingBody->SetAutoWrapText(true);
	Rich_OutgoingBody->SetLineHeightPercentage(1.32f);
	Rich_OutgoingBody->SetVisibility(ESlateVisibility::Collapsed);

	Rich_DialogueBody->SetAutoWrapText(true);
	Rich_DialogueBody->SetLineHeightPercentage(1.32f);
	Rich_DialogueBody->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (UOverlaySlot* OutSlot = Overlay_DialogueBody->AddChildToOverlay(Rich_OutgoingBody))
	{
		OutSlot->SetHorizontalAlignment(HAlign_Fill);
		OutSlot->SetVerticalAlignment(VAlign_Top);
	}
	if (UOverlaySlot* ActiveSlot = Overlay_DialogueBody->AddChildToOverlay(Rich_DialogueBody))
	{
		ActiveSlot->SetHorizontalAlignment(HAlign_Fill);
		ActiveSlot->SetVerticalAlignment(VAlign_Top);
	}
	Size_DialogueBodyClip->SetContent(Overlay_DialogueBody);
	Size_DialogueBodyClip->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	Txt_ExpandToggleHint->SetJustification(ETextJustify::Right);
	Txt_ExpandToggleHint->SetRenderTransformPivot(FVector2D(1.0f, 0.5f));
	Txt_ExpandToggleHint->SetVisibility(ESlateVisibility::Collapsed);

	if (UPanelSlot* RichSlot = ContainerPanel->AddChild(Size_DialogueBodyClip))
	{
		if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(RichSlot))
		{
			VSlot->SetHorizontalAlignment(HAlign_Fill);
			VSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		}
	}
	if (UPanelSlot* HintSlot = ContainerPanel->AddChild(Txt_ExpandToggleHint))
	{
		if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(HintSlot))
		{
			VSlot->SetHorizontalAlignment(HAlign_Right);
			VSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		}
	}
	if (Txt_DialogueBody)
	{
		Txt_DialogueBody->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftSpeechBubbleWidget::RefreshDialogueRichText(bool bAnimateTransition)
{
	EnsureRichDialogueWidgets();

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const bool bDarkSurface = bDropHighlighted || bInteractionVisualMode || bMismatchAngryMode;
	if (!CachedRichStyleTable ||
		CachedRichFontAsset.Get() != FontAsset ||
		bCachedRichDarkSurface != bDarkSurface ||
		bCachedRichDropHighlight != bDropHighlighted ||
		bCachedRichMismatchAngry != bMismatchAngryMode)
	{
		const FLinearColor BodyColor = bMismatchAngryMode
			? ShiftPixelStyle::BrassHighlight()
			: (bDropHighlighted
				? ShiftPixelStyle::PaperCream()
				: (bInteractionVisualMode ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
		const FVector2D BodyShadow = bDarkSurface ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector;
		CachedRichStyleTable = ShiftPixelWidgetUtils::CreatePixelRichTextStyleSet(
			this,
			FontAsset,
			ShiftPixelStyle::FontSizeMD,
			BodyColor,
			bDarkSurface,
			BodyShadow);
		CachedRichFontAsset = FontAsset;
		bCachedRichDarkSurface = bDarkSurface;
		bCachedRichDropHighlight = bDropHighlighted;
		bCachedRichMismatchAngry = bMismatchAngryMode;
		if (Rich_DialogueBody && CachedRichStyleTable)
		{
			Rich_DialogueBody->SetTextStyleSet(CachedRichStyleTable);
		}
		if (Rich_OutgoingBody && CachedRichStyleTable)
		{
			Rich_OutgoingBody->SetTextStyleSet(CachedRichStyleTable);
		}
	}

	const FString& DisplayRaw = (!bHasExpandableFullText || bExpandedFullText)
		? CachedFullDialogueText
		: CachedConciseDialogueText;
	const FString HighlightedMarkup = bMismatchAngryMode
		? ShiftPixelWidgetUtils::EscapeRichTextMarkup(DisplayRaw)
		: ShiftPixelWidgetUtils::FormatRichKeywords(DisplayRaw, 3);

	if (Rich_DialogueBody)
	{
		if (CachedRichStyleTable && Rich_DialogueBody->GetTextStyleSet() != CachedRichStyleTable)
		{
			Rich_DialogueBody->SetTextStyleSet(CachedRichStyleTable);
		}
		if (Rich_OutgoingBody && CachedRichStyleTable && Rich_OutgoingBody->GetTextStyleSet() != CachedRichStyleTable)
		{
			Rich_OutgoingBody->SetTextStyleSet(CachedRichStyleTable);
		}
		Rich_DialogueBody->SetLineHeightPercentage(1.32f);
		if (Rich_OutgoingBody)
		{
			Rich_OutgoingBody->SetLineHeightPercentage(1.32f);
		}

		if (bAnimateTransition && Size_DialogueBodyClip && LastRenderedRichMarkup != HighlightedMarkup)
		{
			ShiftPixelWidgetUtils::TriggerSmoothDialogueExpand(
				Size_DialogueBodyClip,
				Rich_DialogueBody,
				Rich_OutgoingBody,
				Border_BubbleFrame,
				LastRenderedRichMarkup,
				HighlightedMarkup,
				bExpandedFullText,
				FVector2D(0.5, 1.0));
		}
		else
		{
			if (LastRenderedRichMarkup != HighlightedMarkup)
			{
				ShiftPixelWidgetUtils::CancelSmoothDialogueExpand(
					Size_DialogueBodyClip,
					Rich_DialogueBody,
					Rich_OutgoingBody,
					Border_BubbleFrame);
			}
			Rich_DialogueBody->SetText(FText::FromString(HighlightedMarkup));
			Rich_DialogueBody->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		LastRenderedRichMarkup = HighlightedMarkup;
	}
	if (Txt_DialogueBody)
	{
		Txt_DialogueBody->SetText(FText::FromString(DisplayRaw));
		Txt_DialogueBody->SetVisibility(Rich_DialogueBody ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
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
				bDarkSurface ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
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

	if (Border_BubbleFrame)
	{
		Border_BubbleFrame->SetCursor(bHasExpandableFullText ? EMouseCursor::Hand : EMouseCursor::Default);
	}
}

void UShiftSpeechBubbleWidget::UpdateExpandHintInteractiveVisual(float InDeltaTime)
{
	if (!Txt_ExpandToggleHint || !bHasExpandableFullText || !Txt_ExpandToggleHint->IsVisible())
	{
		return;
	}

	const bool bDarkSurface = bDropHighlighted || bInteractionVisualMode || bMismatchAngryMode;
	const bool bHovered = Border_BubbleFrame && Border_BubbleFrame->IsHovered() && !bDropHighlighted;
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

	const FLinearColor BaseCol = bDarkSurface ? ShiftPixelStyle::SteelHighlight() : ShiftPixelStyle::SteelLight();
	const FLinearColor HoverCol = bDarkSurface ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::OceanBlue();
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

void UShiftSpeechBubbleWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	ApplyBubbleChrome();
	ApplyTypography();
	ApplyTailDirection(bTailPointsLeft);
}

void UShiftSpeechBubbleWidget::ShowEventDialogue(const UShiftGameSubsystem* Subsystem, bool bPointTailLeft)
{
	if (!Subsystem)
	{
		return;
	}

	bInteractionVisualMode = false;
	bMismatchAngryMode = Subsystem->IsMismatchBeatActive() && !Subsystem->GetEventReactionText().IsEmpty();
	bSoftGraceMismatchMode = bMismatchAngryMode && Subsystem->IsSoftGraceMismatchActive();
	if (bMismatchAngryMode && bDropHighlighted)
	{
		bDropHighlighted = false;
		BP_OnDropZoneHoverChanged(false);
	}
	bTailPointsLeft = bPointTailLeft;
	bLastPhaseResolved = Subsystem->IsPhaseResolved();
	bLastReactionBad = Subsystem->IsEventReactionBad();

	const FShiftEventDefinition& CurrentEvent = Subsystem->GetCurrentEvent();

	// 1. [V5 周一训练轮] 仅周一常态展示中性事件分类便签（推进 / 翻车 / 横事），周二起自然摘除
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
				FMargin(6.0f, 1.5f, 6.0f, 1.5f));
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

	// 2. 发话人姓名与职级（在座同事本人已在立牌上呈现，气泡内不放重复头像）
	const FString CleanSpeakerName = ShiftPixelWidgetUtils::SanitizePixelString(CurrentEvent.SpeakerName.ToString());
	const FString CleanSpeakerRole = ShiftPixelWidgetUtils::SanitizePixelString(CurrentEvent.SpeakerRole.ToString());

	if (Txt_SpeakerName)
	{
		if (Txt_SpeakerRole)
		{
			Txt_SpeakerName->SetText(FText::FromString(CleanSpeakerName));
		}
		else
		{
			const FString CombinedSpeaker = CleanSpeakerRole.IsEmpty()
				? CleanSpeakerName
				: (ShiftLoc::IsEN()
					? FString::Printf(TEXT("%s - %s"), *CleanSpeakerName, *CleanSpeakerRole)
					: FString::Printf(TEXT("%s · %s"), *CleanSpeakerName, *CleanSpeakerRole));
			Txt_SpeakerName->SetText(FText::FromString(CombinedSpeaker));
		}
	}

	if (Txt_SpeakerRole)
	{
		if (CleanSpeakerRole.IsEmpty())
		{
			Txt_SpeakerRole->SetText(FText::GetEmpty());
			Txt_SpeakerRole->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Txt_SpeakerRole->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Txt_SpeakerRole->SetText(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("- %s"), *CleanSpeakerRole)
				: FString::Printf(TEXT("· %s"), *CleanSpeakerRole)));
		}
	}

	// 3. [V4 B+D方案] 主台词正文：不切题 0.8s 顿挫期间就地替换为对方怒怼红框，常态展示 1 行精炼核心句 + 关键词高亮
	if (bMismatchAngryMode)
	{
		const FString AngryClean = ShiftPixelWidgetUtils::SanitizePixelString(Subsystem->GetEventReactionText().ToString());
		const FString AngryLine = ShiftLoc::IsEN()
			? FString::Printf(TEXT("\"%s\""), *AngryClean)
			: FString::Printf(TEXT("「%s」"), *AngryClean);
		CachedFullDialogueText = AngryLine;
		CachedConciseDialogueText = AngryLine;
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
		CachedFullDialogueText = FullClean;
		CachedConciseDialogueText = ConciseClean;
		bHasExpandableFullText = (!ConciseClean.IsEmpty() && ConciseClean != FullClean);
	}
	RefreshDialogueRichText(/*bAnimateTransition=*/false);

	// 4. V3.2 独立拆出：不匹配反问由 UShiftMainWidget::Border_MismatchPopup 单独弹出，气泡内保持整洁
	bHasPendingResultReply = false;
	bPlayerReplyRevealed = true;
	if (DynamicPlayerReplyBorder)
	{
		ShiftPixelWidgetUtils::TriggerSmoothReplyUnfold(WidgetTree, DynamicPlayerReplyBorder, false, false);
	}
	if (Txt_ReactionLine)
	{
		Txt_ReactionLine->SetText(FText::GetEmpty());
		Txt_ReactionLine->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 5. V3.2 精简：去除底部常驻操作提示（后续由新手教程承载）
	if (Txt_StatusHint)
	{
		Txt_StatusHint->SetText(FText::GetEmpty());
		Txt_StatusHint->SetVisibility(ESlateVisibility::Collapsed);
	}

	ApplyBubbleChrome();
	ApplyTypography();
	ApplyTailDirection(bPointTailLeft);

	BP_OnBubblePopped(false);
}

void UShiftSpeechBubbleWidget::ShowInteractionReply(const UShiftGameSubsystem* Subsystem, bool bPointTailLeft)
{
	if (!Subsystem)
	{
		return;
	}

	bInteractionVisualMode = true;
	bMismatchAngryMode = false;
	bSoftGraceMismatchMode = false;
	bTailPointsLeft = bPointTailLeft;
	bLastPhaseResolved = Subsystem->IsPhaseResolved();
	bLastReactionBad = false;

	// 二段交锋期间不处于拖拽出牌热区，自动复位金框角标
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

	const FText& EffectiveSpeaker = !Inter.CurrentBranch.ResponderName.IsEmpty()
		? Inter.CurrentBranch.ResponderName
		: CurrentEvent.SpeakerName;
	const FString CleanSpeakerName = ShiftPixelWidgetUtils::SanitizePixelString(EffectiveSpeaker.ToString());
	const bool bMatchesEventSpeaker = EffectiveSpeaker.EqualTo(CurrentEvent.SpeakerName);
	const FString CleanSpeakerRole = bMatchesEventSpeaker
		? ShiftPixelWidgetUtils::SanitizePixelString(CurrentEvent.SpeakerRole.ToString())
		: FString();

	// 1. 交锋状态标签胶囊
	if (Border_EventTypeTag)
	{
		const FLinearColor TagCol = bIsResult
			? (Inter.bChoseShiftFace ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::OceanBlue())
			: ShiftPixelStyle::CrimsonTag();
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_EventTypeTag,
			ThemeAsset.Get(),
			TagCol,
			FMargin(9.0f, 2.0f, 9.0f, 2.0f));
		Border_EventTypeTag->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (Txt_EventType)
	{
		const FString TagLabel = bIsResult
			? (Inter.bChoseShiftFace
				? ShiftLoc::Str(TEXT("SHIFT FACE!"), TEXT("当场变脸!"))
				: ShiftLoc::Str(TEXT("PLAY ALONG"), TEXT("顺着演")))
			: ShiftLoc::Str(TEXT("FOLLOW-UP"), TEXT("二段交锋"));
		Txt_EventType->SetText(FText::FromString(TagLabel));
		Txt_EventType->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EventType,
			ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
			ShiftPixelStyle::FontSizeXS,
			FVector2D(1.0f, 1.0f));
	}

	// 2. 回应人姓名与职级
	if (Txt_SpeakerName)
	{
		Txt_SpeakerName->SetText(FText::FromString(CleanSpeakerName));
	}

	if (Txt_SpeakerRole)
	{
		if (CleanSpeakerRole.IsEmpty())
		{
			Txt_SpeakerRole->SetText(FText::GetEmpty());
			Txt_SpeakerRole->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Txt_SpeakerRole->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Txt_SpeakerRole->SetText(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("- %s"), *CleanSpeakerRole)
				: FString::Printf(TEXT("· %s"), *CleanSpeakerRole)));
		}
	}

	// 3. 同事反驳 / 追问正文（完整展示全部线索 + 关键词高亮）
	const FString ReplyFullClean = ShiftPixelWidgetUtils::SanitizePixelString(Inter.CurrentBranch.ReplyText.ToString());
	CachedFullDialogueText = ReplyFullClean;
	CachedConciseDialogueText = ReplyFullClean;
	bHasExpandableFullText = false;
	bExpandedFullText = true;
	RefreshDialogueRichText();

	// 4. ShiftResult 状态下在同事气泡下方挂载与左窗同款的玩家回话气泡（飞达工位后显露，与远程职聊完全对称）
	const FString PlayerSayClean = bIsResult
		? ShiftPixelWidgetUtils::SanitizePixelString(Inter.ChosenResult.PlayerSay.ToString())
		: FString();
	bHasPendingResultReply = (bIsResult && !PlayerSayClean.IsEmpty());
	if (bHasPendingResultReply)
	{
		EnsureDynamicPlayerReplyWidgets();
		const bool bShifted = Inter.bChoseShiftFace;
		if (DynamicPlayerReplyBorder)
		{
			ShiftPixelWidgetUtils::TriggerSmoothReplyUnfold(WidgetTree, DynamicPlayerReplyBorder, bPlayerReplyRevealed, false);
			if (bShifted)
			{
				ShiftPixelWidgetUtils::ApplyNineSliceBorder(
					DynamicPlayerReplyBorder,
					ThemeAsset ? ThemeAsset->UI_BubbleBoxDark.Get() : nullptr,
					ShiftSliceMargins::BubbleBox,
					ShiftPixelStyle::FromHex(TEXT("#55122D")),
					FLinearColor::White,
					1.0f);
			}
			else
			{
				ShiftPixelWidgetUtils::ApplyNineSliceBorder(
					DynamicPlayerReplyBorder,
					ThemeAsset ? ThemeAsset->UI_BubbleBoxLight.Get() : nullptr,
					ShiftSliceMargins::BubbleBox,
					ShiftPixelStyle::SkyLight(),
					ShiftPixelStyle::SkyLight(),
					1.0f);
			}
			DynamicPlayerReplyBorder->SetPadding(FMargin(14.0f, 10.0f, 14.0f, 12.0f));
		}

		if (DynamicPlayerReplyText)
		{
			const FString ReplyLine = ShiftLoc::IsEN()
				? FString::Printf(TEXT("Me: %s"), *PlayerSayClean)
				: FString::Printf(TEXT("我：%s"), *PlayerSayClean);
			DynamicPlayerReplyText->SetText(FText::FromString(ReplyLine));
			DynamicPlayerReplyText->SetColorAndOpacity(FSlateColor(
				bShifted ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				DynamicPlayerReplyText,
				ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
				ShiftPixelStyle::FontSizeSM,
				bShifted ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
			DynamicPlayerReplyText->SetAutoWrapText(true);
			DynamicPlayerReplyText->SetLineHeightPercentage(1.30f);
		}
	}
	else if (DynamicPlayerReplyBorder)
	{
		ShiftPixelWidgetUtils::TriggerSmoothReplyUnfold(WidgetTree, DynamicPlayerReplyBorder, false, false);
	}

	if (Txt_ReactionLine)
	{
		Txt_ReactionLine->SetText(FText::GetEmpty());
		Txt_ReactionLine->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 5. V3.2 精简：去除底部操作提示
	if (Txt_StatusHint)
	{
		Txt_StatusHint->SetText(FText::GetEmpty());
		Txt_StatusHint->SetVisibility(ESlateVisibility::Collapsed);
	}

	ApplyBubbleChrome();
	ApplyTypography();
	ApplyTailDirection(bPointTailLeft);

	BP_OnBubblePopped(true);
}

void UShiftSpeechBubbleWidget::SetPlayerReplyRevealed(bool bRevealed)
{
	const bool bJustRevealing = (bRevealed && !bPlayerReplyRevealed && bHasPendingResultReply);
	bPlayerReplyRevealed = bRevealed;
	if (DynamicPlayerReplyBorder)
	{
		ShiftPixelWidgetUtils::TriggerSmoothReplyUnfold(
			WidgetTree,
			DynamicPlayerReplyBorder,
			bHasPendingResultReply && bPlayerReplyRevealed,
			bJustRevealing);
	}
}

void UShiftSpeechBubbleWidget::EnsureDynamicPlayerReplyWidgets()
{
	if (DynamicPlayerReplyBorder && DynamicPlayerReplyText)
	{
		return;
	}
	if (!WidgetTree)
	{
		return;
	}

	UPanelWidget* ContainerPanel = nullptr;
	if (Txt_ReactionLine)
	{
		ContainerPanel = Txt_ReactionLine->GetParent();
	}
	if (!ContainerPanel && Txt_DialogueBody)
	{
		ContainerPanel = Txt_DialogueBody->GetParent();
	}
	if (!ContainerPanel && Border_BubbleFrame)
	{
		ContainerPanel = Cast<UPanelWidget>(Border_BubbleFrame->GetContent());
	}
	if (!ContainerPanel)
	{
		return;
	}

	DynamicPlayerReplyBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	DynamicPlayerReplyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	if (!DynamicPlayerReplyBorder || !DynamicPlayerReplyText)
	{
		return;
	}

	DynamicPlayerReplyText->SetAutoWrapText(true);
	DynamicPlayerReplyBorder->SetContent(DynamicPlayerReplyText);
	DynamicPlayerReplyBorder->SetVisibility(ESlateVisibility::Collapsed);

	UPanelSlot* AddedSlot = ContainerPanel->AddChild(DynamicPlayerReplyBorder);
	if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(AddedSlot))
	{
		VSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
		VSlot->SetHorizontalAlignment(HAlign_Fill);
	}
}

void UShiftSpeechBubbleWidget::SetDropHighlight(bool bIsHovered)
{
	const bool bChanged = (bDropHighlighted != bIsHovered);
	bDropHighlighted = bIsHovered;

	ApplyBubbleChrome();
	ApplyTypography();
	ApplyTailDirection(bTailPointsLeft);

	if (bChanged)
	{
		BP_OnDropZoneHoverChanged(bDropHighlighted);
	}
}

bool UShiftSpeechBubbleWidget::IsScreenPositionInside(const FVector2D& ScreenSpacePos) const
{
	if (!IsVisible())
	{
		return false;
	}

	const UWidget* HitTarget = Border_BubbleFrame
		? static_cast<const UWidget*>(Border_BubbleFrame.Get())
		: static_cast<const UWidget*>(this);
	return HitTarget->GetCachedGeometry().IsUnderLocation(ScreenSpacePos);
}

void UShiftSpeechBubbleWidget::ApplyBubbleChrome()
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
	}

	if (!Border_BubbleFrame)
	{
		return;
	}

	if (bMismatchAngryMode)
	{
		FSlateBrush AngryBubbleBrush;
		AngryBubbleBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		AngryBubbleBrush.TintColor = FSlateColor(bSoftGraceMismatchMode
			? ShiftPixelStyle::FromHex(TEXT("#4A2B0A"))
			: ShiftPixelStyle::FromHex(TEXT("#5A0D1C")));
		AngryBubbleBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		AngryBubbleBrush.OutlineSettings.Color = FSlateColor(bSoftGraceMismatchMode
			? ShiftPixelStyle::BrassGold()
			: ShiftPixelStyle::Red());
		AngryBubbleBrush.OutlineSettings.Width = 4.0f;
		AngryBubbleBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		AngryBubbleBrush.OutlineSettings.bUseBrushTransparency = false;
		Border_BubbleFrame->SetBrush(AngryBubbleBrush);
		Border_BubbleFrame->SetBrushColor(FLinearColor::White);
	}
	else if (bDropHighlighted)
	{
		UTexture2D* DropTex = ThemeAsset ? ThemeAsset->UI_DialogFrame_Drop.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_BubbleFrame,
			DropTex,
			ShiftSliceMargins::DialogFrame,
			ShiftPixelStyle::PanelMid(),
			FLinearColor::White,
			1.0f);
	}
	else if (bInteractionVisualMode)
	{
		UTexture2D* DarkBubbleTex = ThemeAsset
			? (ThemeAsset->UI_BubbleBoxDark ? ThemeAsset->UI_BubbleBoxDark.Get() : ThemeAsset->UI_BubbleDark.Get())
			: nullptr;
		const FMargin DarkMargin = (ThemeAsset && ThemeAsset->UI_BubbleBoxDark)
			? ShiftSliceMargins::BubbleBox
			: ShiftSliceMargins::SpeechBubble;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_BubbleFrame,
			DarkBubbleTex,
			DarkMargin,
			ShiftPixelStyle::BubbleBackBg(),
			FLinearColor::White,
			1.0f);
	}
	else
	{
		UTexture2D* LightBubbleTex = ThemeAsset
			? (ThemeAsset->UI_BubbleBoxLight ? ThemeAsset->UI_BubbleBoxLight.Get() : ThemeAsset->UI_BubbleLight.Get())
			: nullptr;
		const FMargin LightMargin = (ThemeAsset && ThemeAsset->UI_BubbleBoxLight)
			? ShiftSliceMargins::BubbleBox
			: ShiftSliceMargins::SpeechBubble;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_BubbleFrame,
			LightBubbleTex,
			LightMargin,
			ShiftPixelStyle::BubbleFrontBg(),
			FLinearColor::White,
			1.0f);
	}

	// 常规/暗面留足 16/13 内边距避免文字紧贴气泡线；拖拽高亮使用 UI_DialogFrame_Drop 时避让四角金属角标
	Border_BubbleFrame->SetPadding(bDropHighlighted
		? FMargin(22.0f, 18.0f, 22.0f, 18.0f)
		: FMargin(16.0f, 13.0f, 16.0f, 13.0f));
}

void UShiftSpeechBubbleWidget::ApplyTailDirection(bool bPointTailLeft)
{
	bTailPointsLeft = bPointTailLeft;

	// 尖角贴图底色为纯白 #FFFFFF + 灰斜边 + 纯黑描边，通过 TintColor 与当前气泡底色严丝合缝匹配
	FLinearColor TailTint = ShiftPixelStyle::BubbleFrontBg();
	if (bMismatchAngryMode)
	{
		TailTint = bSoftGraceMismatchMode
			? ShiftPixelStyle::FromHex(TEXT("#4A2B0A"))
			: ShiftPixelStyle::FromHex(TEXT("#5A0D1C"));
	}
	else if (bDropHighlighted)
	{
		TailTint = ShiftPixelStyle::BrassGold();
	}
	else if (bInteractionVisualMode)
	{
		TailTint = ShiftPixelStyle::BubbleBackBg();
	}

	const FVector2D TailPixelSize(24.0f, 16.0f);

	if (Img_TailLeft)
	{
		if (bPointTailLeft)
		{
			ShiftPixelWidgetUtils::ApplyCrispImage(
				Img_TailLeft,
				ThemeAsset ? ThemeAsset->UI_BubbleTail_Left.Get() : nullptr,
				TailPixelSize,
				TailTint);
		}
		else
		{
			Img_TailLeft->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Img_TailRight)
	{
		if (!bPointTailLeft)
		{
			ShiftPixelWidgetUtils::ApplyCrispImage(
				Img_TailRight,
				ThemeAsset ? ThemeAsset->UI_BubbleTail_Right.Get() : nullptr,
				TailPixelSize,
				TailTint);
		}
		else
		{
			Img_TailRight->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UShiftSpeechBubbleWidget::ApplyTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	// 拖拽金框（内底 #222B45）、二段交锋（暗紫 #3B1533）与不切题怒怼（暗红 #5A0D1C）均为深底；常态事件为浅底
	const bool bDarkSurface = bDropHighlighted || bInteractionVisualMode || bMismatchAngryMode;
	const FVector2D BodyShadow = bDarkSurface ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector;
	const FVector2D TitleShadow = bDarkSurface ? FVector2D(2.0f, 2.0f) : FVector2D::ZeroVector;

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SpeakerName, FontAsset, ShiftPixelStyle::FontSizeMD, TitleShadow);
	if (Txt_SpeakerName)
	{
		Txt_SpeakerName->SetColorAndOpacity(FSlateColor(
			bMismatchAngryMode ? ShiftPixelStyle::OrangeLight()
			: (bDarkSurface ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::InkDark())));
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SpeakerRole, FontAsset, ShiftPixelStyle::FontSizeXS, BodyShadow);
	if (Txt_SpeakerRole)
	{
		Txt_SpeakerRole->SetColorAndOpacity(FSlateColor(
			bMismatchAngryMode ? ShiftPixelStyle::QuotePink()
			: (bDarkSurface ? ShiftPixelStyle::SteelHighlight() : ShiftPixelStyle::Dim())));
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DialogueBody, FontAsset, ShiftPixelStyle::FontSizeMD, BodyShadow);
	if (Txt_DialogueBody)
	{
		const FLinearColor BodyColor = bMismatchAngryMode
			? ShiftPixelStyle::BrassHighlight()
			: (bDropHighlighted
				? ShiftPixelStyle::PaperCream()
				: (bInteractionVisualMode ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
		Txt_DialogueBody->SetColorAndOpacity(FSlateColor(BodyColor));
		Txt_DialogueBody->SetLineHeightPercentage(1.30f);
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ReactionLine, FontAsset, ShiftPixelStyle::FontSizeSM, BodyShadow);
	if (Txt_ReactionLine)
	{
		const FLinearColor ReactionColor = bDarkSurface
			? (bLastReactionBad ? ShiftPixelStyle::OrangeLight() : ShiftPixelStyle::Lime())
			: (bLastReactionBad ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::GreenDark());
		Txt_ReactionLine->SetColorAndOpacity(FSlateColor(ReactionColor));
		Txt_ReactionLine->SetLineHeightPercentage(1.30f);
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_StatusHint, FontAsset, ShiftPixelStyle::FontSizeXS, BodyShadow);
	if (Txt_StatusHint)
	{
		FLinearColor HintColor = ShiftPixelStyle::BrassDark();
		if (bDarkSurface)
		{
			HintColor = (bInteractionVisualMode || !bLastPhaseResolved)
				? ShiftPixelStyle::BrassHighlight()
				: ShiftPixelStyle::Lime();
		}
		else
		{
			HintColor = bLastPhaseResolved ? ShiftPixelStyle::GreenDark() : ShiftPixelStyle::BrassDark();
		}
		Txt_StatusHint->SetColorAndOpacity(FSlateColor(HintColor));
	}

	if (Txt_DropBadge)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DropBadge, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D::ZeroVector);
		Txt_DropBadge->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}
	if (Rich_DialogueBody)
	{
		RefreshDialogueRichText();
	}
}
