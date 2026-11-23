#include "UI/ShiftSpeechBubbleWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftTypes.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Layout/Geometry.h"
#include "Styling/SlateColor.h"

void UShiftSpeechBubbleWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyBubbleChrome();
	ApplyTypography();
	ApplyTailDirection(bTailPointsLeft);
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
	bTailPointsLeft = bPointTailLeft;
	bLastPhaseResolved = Subsystem->IsPhaseResolved();
	bLastReactionBad = Subsystem->IsEventReactionBad();

	const FShiftEventDefinition& CurrentEvent = Subsystem->GetCurrentEvent();

	// 1. V3.1 精简：隐藏事件类型标签胶囊（稳步推进/翻车倒后/飞来横事）
	if (Border_EventTypeTag)
	{
		Border_EventTypeTag->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_EventType)
	{
		Txt_EventType->SetVisibility(ESlateVisibility::Collapsed);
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
				: FString::Printf(TEXT("%s · %s"), *CleanSpeakerName, *CleanSpeakerRole);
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
			Txt_SpeakerRole->SetText(FText::FromString(FString::Printf(TEXT("· %s"), *CleanSpeakerRole)));
		}
	}

	// 3. 主台词正文
	if (Txt_DialogueBody)
	{
		Txt_DialogueBody->SetText(FText::FromString(
			ShiftPixelWidgetUtils::SanitizePixelString(CurrentEvent.DialogueText.ToString())));
	}

	// 4. V3.2 独立拆出：不匹配反问由 UShiftMainWidget::Border_MismatchPopup 单独弹出，气泡内保持整洁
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
			? (Inter.bChoseShiftFace ? FString(TEXT("当场变脸!")) : FString(TEXT("顺着演")))
			: FString(TEXT("二段交锋"));
		Txt_EventType->SetText(FText::FromString(TagLabel));
		Txt_EventType->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EventType,
			ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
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
			Txt_SpeakerRole->SetText(FText::FromString(FString::Printf(TEXT("· %s"), *CleanSpeakerRole)));
		}
	}

	// 3. 同事反驳 / 追问正文
	if (Txt_DialogueBody)
	{
		Txt_DialogueBody->SetText(FText::FromString(
			ShiftPixelWidgetUtils::SanitizePixelString(Inter.CurrentBranch.ReplyText.ToString())));
	}

	// 4. 玩家揭晓台词由下方 WBP_ChoiceDeckBar 集中展示，气泡内折叠反应行防重复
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
		Txt_DropBadge->SetText(FText::FromString(TEXT("松手打出 ▲")));
	}

	if (!Border_BubbleFrame)
	{
		return;
	}

	if (bDropHighlighted)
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

	// 三态保持一致内边距，使用无尾巴 9-Slice 气泡框后底部无需预留旧内置尾巴高度
	Border_BubbleFrame->SetPadding(FMargin(12.0f, 10.0f, 12.0f, 10.0f));
}

void UShiftSpeechBubbleWidget::ApplyTailDirection(bool bPointTailLeft)
{
	bTailPointsLeft = bPointTailLeft;

	// 尖角贴图底色为纯白 #FFFFFF + 灰斜边 + 纯黑描边，通过 TintColor 与当前气泡底色严丝合缝匹配
	FLinearColor TailTint = ShiftPixelStyle::BubbleFrontBg();
	if (bDropHighlighted)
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
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;
	// 拖拽金框（内底 #222B45）与二段交锋（暗紫 #3B1533）均为深底；常态事件（暖米 #FFFDF7）为浅底
	const bool bDarkSurface = bDropHighlighted || bInteractionVisualMode;
	const FVector2D BodyShadow = bDarkSurface ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector;
	const FVector2D TitleShadow = bDarkSurface ? FVector2D(2.0f, 2.0f) : FVector2D::ZeroVector;

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SpeakerName, FontAsset, ShiftPixelStyle::FontSizeMD, TitleShadow);
	if (Txt_SpeakerName)
	{
		Txt_SpeakerName->SetColorAndOpacity(FSlateColor(
			bDarkSurface ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::InkDark()));
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SpeakerRole, FontAsset, ShiftPixelStyle::FontSizeXS, BodyShadow);
	if (Txt_SpeakerRole)
	{
		Txt_SpeakerRole->SetColorAndOpacity(FSlateColor(
			bDarkSurface ? ShiftPixelStyle::SteelHighlight() : ShiftPixelStyle::Dim()));
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DialogueBody, FontAsset, ShiftPixelStyle::FontSizeMD, BodyShadow);
	if (Txt_DialogueBody)
	{
		const FLinearColor BodyColor = bDropHighlighted
			? ShiftPixelStyle::PaperCream()
			: (bInteractionVisualMode ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk());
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
}
