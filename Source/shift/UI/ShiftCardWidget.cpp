#include "UI/ShiftCardWidget.h"
#include "UI/ShiftCardDragDropOp.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/TextLayout.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void UShiftCardWidget::InitTheme(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	RefreshHoverArrowAsset();
	RefreshCardFrameVisuals(!bIsDragVisual && bIsCardHovered && !bIsDraggingCard && CurrentInspectBlurAlpha <= 0.05f);
	RefreshCardAvatarVisual();
	if (bHasInitializedOnce)
	{
		if (Border_FitChip && CachedFitChipColor.A > 0.0f)
		{
			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_FitChip,
				ThemeAsset.Get(),
				CachedFitChipColor,
				FMargin(6.0f, 1.0f, 6.0f, 1.0f));
		}
		if (Border_SideChip)
		{
			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_SideChip,
				ThemeAsset.Get(),
				bIsFlipped ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::OceanBlue(),
				FMargin(6.0f, 1.0f, 6.0f, 1.0f));
		}
	}
	ApplyCardTypography();
	RefreshNewBadgeVisual();
}

void UShiftCardWidget::SetupCardView(
	int32 InHandIndex,
	int32 InTotalHandCount,
	const FShiftHandCardInstance& InInstance,
	const FShiftCardDefinition& InDef,
	bool bInCanPlay,
	bool bInIsRelevant,
	bool bInIsDragVisual)
{
	const bool bWasInitialized = bHasInitializedOnce;
	const bool bWasHovered = bIsCardHovered;
	const bool bWasTargetActive = bTargetHighlightActive;
	const EShiftColleagueId OldTargetColleague = ActiveTargetColleagueId;
	const bool bFlippedThisCall = (!bInIsDragVisual && bWasInitialized && (InInstance.bIsFlipped != bIsFlipped));

	HandIndex = InHandIndex;
	TotalHandCount = FMath::Max(1, InTotalHandCount);
	CardInstanceId = InInstance.InstanceId;
	CachedCardId = InInstance.CardId;
	bIsFlipped = InInstance.bIsFlipped;
	bCanPlay = bInCanPlay;
	bCardRelevant = bInIsRelevant;
	bIsDragVisual = bInIsDragVisual;

	const FShiftCardSide& Side = bIsFlipped ? InDef.BackSide : InDef.FrontSide;
	ActiveTargetColleagueId = Side.TargetColleagueId;

	// 解析目标同事短名并采集当前生效的同事怨念掩码（用于数值胶囊事前预览与悬停提醒）与周一分类便签状态
	FString TargetShortName;
	uint32 ActiveDebuffMask = 0u;
	bool bShowMondayCategoryTag = false;
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			bShowMondayCategoryTag = (Subsystem->GetDayIndex() == 0);
			for (const FShiftActiveColleagueDebuff& Debuff : Subsystem->GetActiveColleagueDebuffs())
			{
				switch (Debuff.DebuffType)
				{
				case EShiftColleagueDebuffType::Li_DoubleEnergyLoss: ActiveDebuffMask |= (1u << 0); break;
				case EShiftColleagueDebuffType::Zhang_ReduceKPIGain: ActiveDebuffMask |= (1u << 1); break;
				case EShiftColleagueDebuffType::Chen_ExtraBlameGain: ActiveDebuffMask |= (1u << 2); break;
				default: break;
				}
			}

			if (Side.TargetColleagueId != EShiftColleagueId::None)
			{
				if (const UShiftGameDataAsset* GameData = Subsystem->GetGameData())
				{
					FShiftColleagueDefinition ColDef;
					if (GameData->GetColleagueDefinition(Side.TargetColleagueId, ColDef) && !ColDef.ShortName.IsEmpty())
					{
						TargetShortName = ColDef.ShortName.ToString();
					}
				}
			}
		}
	}
	if (Side.TargetColleagueId != EShiftColleagueId::None && TargetShortName.IsEmpty())
	{
		TargetShortName = ShiftPixelWidgetUtils::GetColleagueFallbackShortName(Side.TargetColleagueId);
	}

	const FString EffectPreview = ShiftPixelWidgetUtils::FormatSideEffectPreview(Side, TargetShortName);

	// 1. 顶部深色标题带：剥离括号前缀并避开左侧黄铜竖条与右侧三颗窗口灯，垂直居中精确对齐 2x 标题带（y=4..28px，中轴 y=16px）
	if (Txt_CardTitle)
	{
		const FString DisplayTitle = ShiftPixelWidgetUtils::StripLeadingBracketPrefix(
			ShiftPixelWidgetUtils::SanitizePixelString(InDef.CardTitle.ToString()));
		Txt_CardTitle->SetText(FText::FromString(DisplayTitle));
		Txt_CardTitle->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::TitleCream()));
		Txt_CardTitle->SetClipping(EWidgetClipping::Inherit);
		Txt_CardTitle->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
		if (USizeBox* HeaderSizeBox = Cast<USizeBox>(Txt_CardTitle->GetParent()))
		{
			HeaderSizeBox->SetHeightOverride(24.0f);
			if (UVerticalBoxSlot* HeaderVSlot = Cast<UVerticalBoxSlot>(HeaderSizeBox->Slot))
			{
				HeaderVSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
			}
		}
		if (USizeBoxSlot* TitleSlot = Cast<USizeBoxSlot>(Txt_CardTitle->Slot))
		{
			TitleSlot->SetPadding(FMargin(10.0f, 2.0f, 24.0f, 0.0f));
			TitleSlot->SetHorizontalAlignment(HAlign_Fill);
			TitleSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	// 2. [V5 周一训练轮] 仅周一（DayIndex == 0）展示中性卡牌分类便签（通用 / 推进 / 翻车 / 横事），
	//    绝不剧透「不切题！」；周二起自动摘除便签，回归纯粹读台词潜台词体验
	if (Border_FitChip && Txt_FitTag)
	{
		if (bShowMondayCategoryTag)
		{
			FString CategoryLabel;
			FLinearColor PillColor = ShiftPixelStyle::FromHex(TEXT("#3E5A7A"));
			if (InDef.FitEventTypes.IsEmpty())
			{
				CategoryLabel = ShiftLoc::Str(TEXT("ANY"), TEXT("通用"));
				PillColor = ShiftPixelStyle::FromHex(TEXT("#2D7A5E"));
			}
			else
			{
				TArray<FString> Parts;
				for (EShiftEventType EvType : InDef.FitEventTypes)
				{
					Parts.AddUnique(ShiftPixelWidgetUtils::GetEventTypeCompactTag(EvType));
				}
				CategoryLabel = FString::Join(Parts, ShiftLoc::Pick(TEXT("/"), TEXT("·")));
				if (Parts.Num() == 1)
				{
					switch (InDef.FitEventTypes[0])
					{
					case EShiftEventType::TypeA: PillColor = ShiftPixelStyle::FromHex(TEXT("#2B6CB0")); break;
					case EShiftEventType::TypeB: PillColor = ShiftPixelStyle::FromHex(TEXT("#C05621")); break;
					case EShiftEventType::TypeC: PillColor = ShiftPixelStyle::FromHex(TEXT("#6B46C1")); break;
					default: break;
					}
				}
			}

			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_FitChip,
				ThemeAsset.Get(),
				PillColor,
				FMargin(6.0f, 1.0f, 6.0f, 1.0f));
			Border_FitChip->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

			Txt_FitTag->SetText(FText::FromString(CategoryLabel));
			Txt_FitTag->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_FitTag,
				ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
				ShiftPixelStyle::FontSizeXS,
				FVector2D(1.0f, 1.0f));
			Txt_FitTag->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Border_FitChip->SetVisibility(ESlateVisibility::Collapsed);
			Txt_FitTag->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	else
	{
		if (Border_FitChip) { Border_FitChip->SetVisibility(ESlateVisibility::Collapsed); }
		if (Txt_FitTag)     { Txt_FitTag->SetVisibility(ESlateVisibility::Collapsed); }
	}

	// 3. [V4 A方案 + 2A怨念预览] 卡面精炼台词（悬停/拖拽时展开并附带极短怨念提醒）+ 中央专属像素图标 + 实时修正数值胶囊
	EnsureCardIconWidget();
	if (Txt_Quote)
	{
		const FString CleanDesc = ShiftPixelWidgetUtils::SanitizePixelString(Side.CardDesc.ToString());
		const FString ConciseDesc = Side.ConciseDesc.IsEmpty()
			? CleanDesc
			: ShiftPixelWidgetUtils::SanitizePixelString(Side.ConciseDesc.ToString());

		const UShiftGameSubsystem* SubForHints = GetGameInstance()
			? GetGameInstance()->GetSubsystem<UShiftGameSubsystem>()
			: nullptr;
		TArray<FString> DebuffHints;
		auto AppendDebuffCardHint = [&DebuffHints, SubForHints](EShiftColleagueDebuffType Type)
		{
			if (SubForHints)
			{
				const FString Hint = ShiftPixelWidgetUtils::SanitizePixelString(
					SubForHints->ResolveColleagueDebuffCardHint(Type).ToString());
				if (!Hint.IsEmpty())
				{
					DebuffHints.Add(Hint);
				}
			}
		};
		if (((ActiveDebuffMask & (1u << 0)) != 0u) && Side.CardAttribute.Energy < 0)
		{
			AppendDebuffCardHint(EShiftColleagueDebuffType::Li_DoubleEnergyLoss);
		}
		if (((ActiveDebuffMask & (1u << 1)) != 0u) && Side.CardAttribute.KPI > 0)
		{
			AppendDebuffCardHint(EShiftColleagueDebuffType::Zhang_ReduceKPIGain);
		}
		if (((ActiveDebuffMask & (1u << 2)) != 0u) && Side.CardAttribute.Blame > 0)
		{
			AppendDebuffCardHint(EShiftColleagueDebuffType::Chen_ExtraBlameGain);
		}

		FString OpticalDesc = ConciseDesc;
		// Zpix 全角 ！/？/。 右侧带大段空白，居中多行排版会令带标点行左偏半格，统一改用紧凑半角标点并省去末尾句号保证绝对对称
		OpticalDesc.ReplaceInline(TEXT("！"), TEXT("!"), ESearchCase::CaseSensitive);
		OpticalDesc.ReplaceInline(TEXT("？"), TEXT("?"), ESearchCase::CaseSensitive);
		if (OpticalDesc.EndsWith(TEXT("。")))
		{
			OpticalDesc.LeftChopInline(1, EAllowShrinking::No);
		}
		FString QuoteWithAlert = OpticalDesc;
		if (!DebuffHints.IsEmpty())
		{
			QuoteWithAlert += TEXT("\n[!] ") + FString::Join(DebuffHints, TEXT(" / "));
		}
		const FString BalancedQuote = ShiftPixelWidgetUtils::FormatBalancedLines(QuoteWithAlert, 8.4f);
		const FString FinalQuoteText = Box_EffectChips
			? BalancedQuote
			: (ShiftLoc::IsEN()
				? FString::Printf(TEXT("\"%s\"\n[%s]"), *BalancedQuote, *EffectPreview)
				: FString::Printf(TEXT("「%s」\n[%s]"), *BalancedQuote, *EffectPreview));
		const FLinearColor QuoteColor = bIsFlipped ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk();

		Txt_Quote->SetText(FText::FromString(FinalQuoteText));
		Txt_Quote->SetColorAndOpacity(FSlateColor(QuoteColor));

		// [V5] UE5 DefaultDragVisual 在顶层拖拽装饰窗中渲染多行 AutoWrap + Center 文本时存在 DPI 排版偏移与行距放大缺陷；
		// 拖拽虚影改用单行无折行 UTextBlock 逐行居中堆叠，彻底消除右偏与行距爆炸盖住数值胶囊的问题
		if (bIsDragVisual && WidgetTree)
		{
			UVerticalBox* DragQuoteBox = WidgetTree->FindWidget<UVerticalBox>(TEXT("VBox_DragQuoteLines"));
			if (!DragQuoteBox)
			{
				if (UPanelWidget* BubbleInner = Txt_Quote->GetParent())
				{
					DragQuoteBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VBox_DragQuoteLines"));
					if (DragQuoteBox)
					{
						UPanelSlot* DragSlot = BubbleInner->AddChild(DragQuoteBox);
						if (UVerticalBoxSlot* DragVSlot = Cast<UVerticalBoxSlot>(DragSlot))
						{
							DragVSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
							DragVSlot->SetHorizontalAlignment(HAlign_Fill);
							DragVSlot->SetVerticalAlignment(VAlign_Center);
							DragVSlot->SetPadding(FMargin(2.0f, 2.0f, 2.0f, 4.0f));
						}
						// Live SVerticalBox 的 OnSlotAdded 总是追加到末尾：把 Box_EffectChips 重新挂到末尾，确保芯片条严丝合缝贴在气泡底边
						if (Box_EffectChips && Box_EffectChips->GetParent() == BubbleInner)
						{
							Box_EffectChips->RemoveFromParent();
							if (UVerticalBoxSlot* ChipsVSlot = Cast<UVerticalBoxSlot>(BubbleInner->AddChild(Box_EffectChips)))
							{
								ChipsVSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
								ChipsVSlot->SetHorizontalAlignment(HAlign_Center);
								ChipsVSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 3.0f));
							}
						}
					}
				}
			}

			if (DragQuoteBox)
			{
				ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, DragQuoteBox);
				TArray<FString> QuoteLines;
				FinalQuoteText.ParseIntoArray(QuoteLines, TEXT("\n"), true);

				const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
				const FVector2D BodyShadow = bIsFlipped ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector;
				const FLinearColor ShadowCol(0.0f, 0.0f, 0.0f, 0.88f);
				const float HalfLineGap = (QuoteLines.Num() >= 4) ? 1.0f : 2.0f;

				for (const FString& RawLine : QuoteLines)
				{
					const FString LineStr = RawLine.TrimStartAndEnd();
					if (LineStr.IsEmpty())
					{
						continue;
					}
					UTextBlock* LineTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
					if (!LineTxt)
					{
						continue;
					}
					LineTxt->SetText(FText::FromString(LineStr));
					LineTxt->SetColorAndOpacity(FSlateColor(QuoteColor));
					LineTxt->SetAutoWrapText(false);
					LineTxt->SetJustification(ETextJustify::Left);
					LineTxt->SetVisibility(ESlateVisibility::HitTestInvisible);
					ShiftPixelWidgetUtils::ApplyPixelTextStyle(LineTxt, FontAsset, ShiftPixelStyle::FontSizeSM, BodyShadow, ShadowCol);
					if (UVerticalBoxSlot* LineSlot = DragQuoteBox->AddChildToVerticalBox(LineTxt))
					{
						LineSlot->SetHorizontalAlignment(HAlign_Center);
						LineSlot->SetVerticalAlignment(VAlign_Center);
						LineSlot->SetPadding(FMargin(0.0f, HalfLineGap, 0.0f, HalfLineGap));
					}
				}
				DragQuoteBox->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
		}
	}
	RefreshCardIconVisual();

	if (Box_EffectChips)
	{
		const bool bNeedRebuildChips =
			!bEffectChipsBuilt ||
			(CachedChipsCardId != InInstance.CardId) ||
			(bCachedChipsFlipped != bIsFlipped) ||
			(CachedChipsTheme.Get() != ThemeAsset.Get()) ||
			(CachedChipsDebuffMask != ActiveDebuffMask);
		if (bNeedRebuildChips)
		{
			RebuildEffectChipPills(Side, TargetShortName, ActiveDebuffMask);
			bEffectChipsBuilt = true;
			CachedChipsCardId = InInstance.CardId;
			bCachedChipsFlipped = bIsFlipped;
			CachedChipsDebuffMask = ActiveDebuffMask;
			CachedChipsTheme = ThemeAsset.Get();
		}
		Box_EffectChips->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	// 4. V3.1 精简：隐藏左下角态度标签胶囊（认怂/甩锅/自扛），保留卡面配色与头像直观区隔
	if (Border_SideChip)
	{
		Border_SideChip->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_SideTag)
	{
		Txt_SideTag->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 5. 目标同事离场警告（或无数值胶囊时的目标提示）
	if (Txt_TargetWarning)
	{
		if (Side.TargetColleagueId != EShiftColleagueId::None && !TargetShortName.IsEmpty())
		{
			if (!bCanPlay)
			{
				Txt_TargetWarning->SetText(FText::FromString(ShiftLoc::IsEN()
					? FString::Printf(TEXT("@%s - GONE"), *TargetShortName)
					: FString::Printf(TEXT("@%s·离场"), *TargetShortName)));
				Txt_TargetWarning->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Red()));
				Txt_TargetWarning->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			else if (!Box_EffectChips)
			{
				const FString Suffix = Side.ColleagueBlame != 0
					? (ShiftLoc::IsEN()
						? FString::Printf(TEXT(" Blame%+d"), Side.ColleagueBlame)
						: FString::Printf(TEXT(" 锅%+d"), Side.ColleagueBlame))
					: TEXT("");
				Txt_TargetWarning->SetText(FText::FromString(FString::Printf(TEXT("@%s%s"), *TargetShortName, *Suffix)));
				Txt_TargetWarning->SetColorAndOpacity(FSlateColor(
					bIsFlipped ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::TitleNavy()));
				Txt_TargetWarning->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			else
			{
				Txt_TargetWarning->SetText(FText::GetEmpty());
				Txt_TargetWarning->SetVisibility(ESlateVisibility::Collapsed);
			}
			Txt_TargetWarning->SetClipping(EWidgetClipping::ClipToBounds);
		}
		else
		{
			Txt_TargetWarning->SetText(FText::GetEmpty());
			Txt_TargetWarning->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 6. 单层 9-Slice 边框、头像、悬停箭头与 Zpix 字体
	RefreshHoverArrowAsset();
	RefreshCardAvatarVisual();
	ApplyCardTypography();

	// 7. 姿态、透明度与悬停/翻面状态同步
	SetRenderTransformPivot(FVector2D(0.5f, 0.85f));
	if (bIsDragVisual)
	{
		SetNewBadgeVisible(false);
		ApplyHoverVisuals(false);
	}
	else
	{
		// V3.2 精简：去除悬停默认教学提示框，后续由独立新手教程承接
		SetToolTipText(FText::GetEmpty());

		if (!bWasInitialized)
		{
			RestoreFromDrag();
		}
		else
		{
			// 原地差量刷新：若当前已无激活拖拽（如软容错无损退回原牌），自动解除残留拖拽半透明态
			if (bIsDraggingCard && (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsDragDropping()))
			{
				bIsDraggingCard = false;
			}

			// 保留当前悬停与真实拖拽态，不因翻面或重排强行打断鼠标交互
			bIsCardHovered = bWasHovered && (CurrentInspectBlurAlpha <= 0.05f);
			if (!bIsDraggingCard)
			{
				const float BaseOpacity = bCanPlay ? 1.0f : 0.45f;
				SetRenderOpacity(FMath::Lerp(BaseOpacity, 0.16f, CurrentInspectBlurAlpha));
			}

			if (bFlippedThisCall)
			{
				bIsFlipAnimating = true;
				FlipElapsed = 0.0f;
				bColorFlashToDark = bIsFlipped;
				ColorFlashRemaining = ColorFlashDuration;
			}

			ApplyHoverVisuals(bIsCardHovered && !bIsDraggingCard && CurrentInspectBlurAlpha <= 0.05f);

			if (bWasTargetActive && (bIsCardHovered || bIsDraggingCard) && OldTargetColleague != ActiveTargetColleagueId)
			{
				if (OldTargetColleague != EShiftColleagueId::None)
				{
					OnCardHoverTargetChanged.Broadcast(OldTargetColleague, false);
				}
				if (ActiveTargetColleagueId != EShiftColleagueId::None)
				{
					OnCardHoverTargetChanged.Broadcast(ActiveTargetColleagueId, true);
				}
			}
		}

		bHasInitializedOnce = true;
	}

	BP_OnCardRefreshed(bIsFlipped, bCanPlay, bCardRelevant);

	if (bFlippedThisCall)
	{
		BP_OnCardFlipped(bIsFlipped);
	}
}

void UShiftCardWidget::RestoreFromDrag()
{
	bIsDraggingCard = false;
	bIsCardHovered = false;
	const float BaseOpacity = bCanPlay ? 1.0f : 0.45f;
	SetRenderOpacity(FMath::Lerp(BaseOpacity, 0.16f, CurrentInspectBlurAlpha));
	ApplyHoverVisuals(false);
	SetTargetHighlightActive(false);
}

void UShiftCardWidget::SetInspectBlurAlpha(float InAlpha)
{
	if (bIsDragVisual)
	{
		return;
	}

	const float ClampedAlpha = FMath::Clamp(InAlpha, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(CurrentInspectBlurAlpha, ClampedAlpha, 0.002f))
	{
		return;
	}

	CurrentInspectBlurAlpha = ClampedAlpha;

	if (CurrentInspectBlurAlpha > 0.05f && bIsCardHovered)
	{
		bIsCardHovered = false;
		SetTargetHighlightActive(false);
	}

	if (!bIsDraggingCard)
	{
		const float BaseOpacity = bCanPlay ? 1.0f : 0.45f;
		SetRenderOpacity(FMath::Lerp(BaseOpacity, 0.16f, CurrentInspectBlurAlpha));
	}

	ApplyHoverVisuals(bIsCardHovered && !bIsDraggingCard && CurrentInspectBlurAlpha <= 0.05f);
}

void UShiftCardWidget::ApplyWaveFlipDelay(float InDelaySeconds)
{
	if (bIsDragVisual)
	{
		return;
	}
	FlipDelayRemaining = FMath::Max(0.0f, InDelaySeconds);
	bIsFlipAnimating = true;
	FlipElapsed = 0.0f;
	bColorFlashToDark = bIsFlipped;
	ColorFlashRemaining = ColorFlashDuration + FlipDelayRemaining;
	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::PlayDealEntrance(
	float InDelaySeconds,
	const FVector2D& InStartOffset,
	float InStartAngleDeg,
	bool bInShowNewBadge)
{
	if (bIsDragVisual)
	{
		return;
	}
	bIsShuffleOutAnimating = false;
	ShuffleOutElapsed = 0.0f;

	bIsDealAnimating = true;
	DealDelayRemaining = FMath::Max(0.0f, InDelaySeconds);
	DealElapsed = 0.0f;
	DealDuration = 0.28f;
	DealStartOffset = InStartOffset;
	DealStartAngle = InStartAngleDeg;
	DealGlintRemaining = 0.0f;
	SlotSlideOffsetX = 0.0f;

	SetNewBadgeVisible(bInShowNewBadge);
	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::TriggerSlotSlideFromDeltaX(float InDeltaX)
{
	if (bIsDragVisual || FMath::IsNearlyZero(InDeltaX, 1.0f))
	{
		return;
	}
	SlotSlideOffsetX = FMath::Clamp(SlotSlideOffsetX + InDeltaX, -640.0f, 640.0f);
	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::PlayShuffleOut(float InDuration)
{
	if (bIsDragVisual)
	{
		return;
	}
	bIsDealAnimating = false;
	DealDelayRemaining = 0.0f;
	DealGlintRemaining = 0.0f;
	bIsCardHovered = false;
	SetTargetHighlightActive(false);
	SetNewBadgeVisible(false);
	RefreshRmbHintVisual(false);

	bIsShuffleOutAnimating = true;
	ShuffleOutElapsed = 0.0f;
	ShuffleOutDuration = FMath::Max(0.06f, InDuration);
	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::SetHiddenForBounceReturn(bool bHidden)
{
	bHiddenForBounceReturn = bHidden;
	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::PlayBounceLandingPop()
{
	bHiddenForBounceReturn = false;
	bIsDealAnimating = true;
	DealDelayRemaining = 0.0f;
	DealElapsed = 0.0f;
	DealDuration = 0.22f;
	DealStartOffset = FVector2D(0.0, -18.0);
	DealStartAngle = -4.0f;
	DealGlintRemaining = DealGlintDuration;
	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::SetNewBadgeVisible(bool bVisible)
{
	const bool bTarget = bVisible && !bIsDragVisual;
	if (bNewBadgeActive == bTarget && (!bTarget || Border_NewBadge != nullptr))
	{
		if (Border_NewBadge)
		{
			Border_NewBadge->SetVisibility(bTarget ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		return;
	}

	bNewBadgeActive = bTarget;
	if (bNewBadgeActive)
	{
		NewBadgePulseTime = 0.0f;
		EnsureNewBadgeWidget();
		RefreshNewBadgeVisual();
	}
	if (Border_NewBadge)
	{
		Border_NewBadge->SetVisibility(bNewBadgeActive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UShiftCardWidget::SettleDealEntranceForInteraction()
{
	if (!bIsDealAnimating)
	{
		return;
	}
	bIsDealAnimating = false;
	DealDelayRemaining = 0.0f;
	DealElapsed = 0.0f;
	SlotSlideOffsetX = 0.0f;
	if (!bIsDraggingCard)
	{
		const float BaseOpacity = bCanPlay ? 1.0f : 0.45f;
		SetRenderOpacity(FMath::Lerp(BaseOpacity, 0.16f, CurrentInspectBlurAlpha));
	}
	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::NativeDestruct()
{
	bIsDraggingCard = false;
	bIsCardHovered = false;
	SetTargetHighlightActive(false);

	Super::NativeDestruct();
}

void UShiftCardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bIsDragVisual)
	{
		return;
	}

	// 兜底自愈：若拖拽流程已结束但本卡仍停留在拖拽半透明态，立刻恢复满透明度
	if (bIsDraggingCard && (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsDragDropping()))
	{
		RestoreFromDrag();
	}

	bool bVisualDirty = false;

	// 1. 平滑悬停上浮 / 回落插值
	const float TargetHover = (bIsCardHovered && !bIsDraggingCard && CurrentInspectBlurAlpha <= 0.05f) ? 1.0f : 0.0f;
	if (!FMath::IsNearlyEqual(CurrentHoverAlpha, TargetHover, 0.002f))
	{
		const float HoverSpeed = (TargetHover > CurrentHoverAlpha) ? 16.0f : 12.0f;
		CurrentHoverAlpha = FMath::FInterpTo(CurrentHoverAlpha, TargetHover, InDeltaTime, HoverSpeed);
		if (FMath::Abs(CurrentHoverAlpha - TargetHover) < 0.004f)
		{
			CurrentHoverAlpha = TargetHover;
		}
		bVisualDirty = true;
	}

	if (CurrentHoverAlpha > 0.02f)
	{
		HoverArrowBobTime += InDeltaTime;
		bVisualDirty = true;
	}

	// 2. 2D 原地翻面展开弹跳动效（支持全局 SHIFT 错峰波浪翻牌）
	if (bIsFlipAnimating)
	{
		bVisualDirty = true;
		if (FlipDelayRemaining > 0.0f)
		{
			FlipDelayRemaining = FMath::Max(0.0f, FlipDelayRemaining - InDeltaTime);
		}
		else
		{
			FlipElapsed += InDeltaTime;
			if (FlipElapsed >= FMath::Max(0.08f, FlipDuration))
			{
				bIsFlipAnimating = false;
				FlipElapsed = 0.0f;
			}
		}
	}

	// 3. 翻面流光衰减
	if (ColorFlashRemaining > 0.0f)
	{
		ColorFlashRemaining = FMath::Max(0.0f, ColorFlashRemaining - InDeltaTime);
		bVisualDirty = true;
	}

	// 4. [V4.2] 留存牌平滑横向滑位补间
	if (!FMath::IsNearlyZero(SlotSlideOffsetX, 0.35f))
	{
		SlotSlideOffsetX = FMath::FInterpTo(SlotSlideOffsetX, 0.0f, InDeltaTime, 15.0f);
		if (FMath::Abs(SlotSlideOffsetX) < 0.4f)
		{
			SlotSlideOffsetX = 0.0f;
		}
		bVisualDirty = true;
	}

	// 5. [V4.2] 新牌弧线弹入 + 落位瞬间扫光
	if (bIsDealAnimating)
	{
		bVisualDirty = true;
		if (DealDelayRemaining > 0.0f)
		{
			DealDelayRemaining = FMath::Max(0.0f, DealDelayRemaining - InDeltaTime);
		}
		else
		{
			const float PrevT = DealElapsed / FMath::Max(0.06f, DealDuration);
			DealElapsed += InDeltaTime;
			const float NewT = DealElapsed / FMath::Max(0.06f, DealDuration);
			if (PrevT < 0.72f && NewT >= 0.72f && DealGlintRemaining <= 0.0f)
			{
				DealGlintRemaining = DealGlintDuration;
			}
			if (DealElapsed >= FMath::Max(0.06f, DealDuration))
			{
				bIsDealAnimating = false;
				DealElapsed = 0.0f;
				if (DealGlintRemaining <= 0.0f)
				{
					DealGlintRemaining = DealGlintDuration;
				}
			}
		}
	}

	if (DealGlintRemaining > 0.0f)
	{
		DealGlintRemaining = FMath::Max(0.0f, DealGlintRemaining - InDeltaTime);
		bVisualDirty = true;
	}

	// 6. [V4.2] 整手重洗旧牌快速向下收走淡出
	if (bIsShuffleOutAnimating)
	{
		bVisualDirty = true;
		ShuffleOutElapsed = FMath::Min(ShuffleOutDuration, ShuffleOutElapsed + InDeltaTime);
	}

	// 7. [V4.2] NEW 角标柔和呼吸微光
	if (bNewBadgeActive && !bIsShuffleOutAnimating)
	{
		NewBadgePulseTime += InDeltaTime;
		bVisualDirty = true;
	}

	if (bVisualDirty)
	{
		UpdateAnimatedTransformAndTint();
	}
}

void UShiftCardWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	if (bIsDragVisual || bIsShuffleOutAnimating || CurrentInspectBlurAlpha > 0.08f)
	{
		return;
	}

	// [V4.2] 发牌落位动画不锁交互：悬停即顺滑接管并自动收起 NEW 角标
	SettleDealEntranceForInteraction();
	if (bNewBadgeActive)
	{
		SetNewBadgeVisible(false);
	}

	const bool bWasHovered = bIsCardHovered;
	bIsCardHovered = true;
	if (!bIsDraggingCard)
	{
		ApplyHoverVisuals(true);
		if (!bWasHovered && ThemeAsset)
		{
			ThemeAsset->PlaySoundSlot2D(this, ThemeAsset->SFX_CardHover, 0.72f, FMath::FRandRange(0.95f, 1.08f));
		}
	}
	SetTargetHighlightActive(true);
}

void UShiftCardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	if (bIsDragVisual)
	{
		return;
	}

	bIsCardHovered = false;
	ApplyHoverVisuals(false);
	if (!bIsDraggingCard)
	{
		SetTargetHighlightActive(false);
	}
}

FReply UShiftCardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragVisual)
	{
		return FReply::Unhandled();
	}

	if (CurrentInspectBlurAlpha > 0.20f)
	{
		OnBlurredCardClicked.Broadcast();
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return FReply::Handled();
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady || Subsystem->IsMismatchBeatActive() || bIsShuffleOutAnimating)
	{
		return FReply::Unhandled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		SettleDealEntranceForInteraction();
		SetNewBadgeVisible(false);
		const bool bWasFlipped = Subsystem->GetHandCards().IsValidIndex(HandIndex)
			? Subsystem->GetHandCards()[HandIndex].bIsFlipped
			: bIsFlipped;
		Subsystem->FlipSingleHandCard(HandIndex);
		const bool bNowFlipped = Subsystem->GetHandCards().IsValidIndex(HandIndex)
			? Subsystem->GetHandCards()[HandIndex].bIsFlipped
			: bWasFlipped;
		if (ThemeAsset && bNowFlipped != bWasFlipped)
		{
			ThemeAsset->PlaySoundSlot2D(this, ThemeAsset->SFX_CardFlipSingle, 0.85f, bNowFlipped ? 0.92f : 1.06f);
		}
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return FReply::Handled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		SettleDealEntranceForInteraction();
		SetNewBadgeVisible(false);
		return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UShiftCardWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragVisual)
	{
		return FReply::Unhandled();
	}

	if (CurrentInspectBlurAlpha > 0.20f)
	{
		OnBlurredCardClicked.Broadcast();
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return FReply::Handled();
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady || Subsystem->IsMismatchBeatActive() || bIsShuffleOutAnimating)
	{
		return FReply::Unhandled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton ||
		InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		SettleDealEntranceForInteraction();
		SetNewBadgeVisible(false);
		const bool bWasFlipped = Subsystem->GetHandCards().IsValidIndex(HandIndex)
			? Subsystem->GetHandCards()[HandIndex].bIsFlipped
			: bIsFlipped;
		Subsystem->FlipSingleHandCard(HandIndex);
		const bool bNowFlipped = Subsystem->GetHandCards().IsValidIndex(HandIndex)
			? Subsystem->GetHandCards()[HandIndex].bIsFlipped
			: bWasFlipped;
		if (ThemeAsset && bNowFlipped != bWasFlipped)
		{
			ThemeAsset->PlaySoundSlot2D(this, ThemeAsset->SFX_CardFlipSingle, 0.85f, bNowFlipped ? 0.92f : 1.06f);
		}
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}

void UShiftCardWidget::NativeOnDragDetected(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent,
	UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

	if (bIsDragVisual || bIsShuffleOutAnimating || CurrentInspectBlurAlpha > 0.20f)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady || Subsystem->IsMismatchBeatActive())
	{
		return;
	}

	SettleDealEntranceForInteraction();
	SetNewBadgeVisible(false);
	RefreshRmbHintVisual(false);

	const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	if (!GameData || !HandCards.IsValidIndex(HandIndex))
	{
		return;
	}

	const FShiftHandCardInstance& Instance = HandCards[HandIndex];
	FShiftCardDefinition CardDef;
	if (!GameData->GetCardDefinition(Instance.CardId, CardDef))
	{
		return;
	}

	UShiftCardDragDropOp* DragOp = NewObject<UShiftCardDragDropOp>(this);
	DragOp->HandIndex = HandIndex;
	DragOp->CardInstanceId = CardInstanceId;
	DragOp->SourceCardWidget = this;
	DragOp->Pivot = EDragPivot::MouseDown;

	APlayerController* PC = GetOwningPlayer();
	UShiftCardWidget* DragVisual = PC
		? CreateWidget<UShiftCardWidget>(PC, GetClass())
		: CreateWidget<UShiftCardWidget>(GetWorld(), GetClass());
	if (DragVisual)
	{
		DragVisual->InitTheme(ThemeAsset.Get());
		DragVisual->SetupCardView(HandIndex, TotalHandCount, Instance, CardDef, bCanPlay, bCardRelevant, true);
		DragVisual->SetVisibility(ESlateVisibility::HitTestInvisible);
		DragVisual->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		DragVisual->SetRenderOpacity(0.95f);
		DragOp->DefaultDragVisual = DragVisual;
		DragOp->DragVisualWidget = DragVisual;
	}

	bIsDraggingCard = true;
	ApplyHoverVisuals(false);
	SetTargetHighlightActive(true);
	SetRenderOpacity(0.25f);
	if (ThemeAsset)
	{
		ThemeAsset->PlaySoundSlot2D(this, ThemeAsset->SFX_CardPickup, 0.82f, FMath::FRandRange(0.96f, 1.05f));
	}
	OutOperation = DragOp;
}

void UShiftCardWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
	RestoreFromDrag();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftCardWidget::RefreshCardFrameVisuals(bool bShowHoverVisual)
{
	if (Size_CardFooter)
	{
		Size_CardFooter->SetHeightOverride(42.0f);
	}

	const bool bHighlightFace = bIsDragVisual || bShowHoverVisual;

	// 1. 单层 9-Slice 卡面外壳（T_UI_CardFront / _Hover / T_UI_CardBack / _Hover）
	if (Border_CardFace)
	{
		UTexture2D* BaseCardTex = ThemeAsset
			? (bIsFlipped ? ThemeAsset->UI_CardBack.Get() : ThemeAsset->UI_CardFront.Get())
			: nullptr;
		UTexture2D* HoverCardTex = ThemeAsset
			? (bIsFlipped ? ThemeAsset->UI_CardBack_Hover.Get() : ThemeAsset->UI_CardFront_Hover.Get())
			: nullptr;
		UTexture2D* ActiveCardTex = (bHighlightFace && HoverCardTex) ? HoverCardTex : BaseCardTex;
		const FLinearColor FallbackCardCol = bIsFlipped ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::CardFrontBg();

		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_CardFace,
			ActiveCardTex,
			ShiftSliceMargins::CardFrame,
			FallbackCardCol,
			FLinearColor::White,
			1.0f);
		Border_CardFace->SetPadding(ActiveCardTex
			? FMargin(8.0f, 4.0f, 12.0f, 10.0f)
			: FMargin(8.0f, 6.0f, 8.0f, 8.0f));
	}

	// 2. 单层 9-Slice 漫画对白气泡（T_UI_BubbleLight / T_UI_BubbleDark）
	if (Border_Bubble)
	{
		UTexture2D* ActiveBubbleTex = ThemeAsset
			? (bIsFlipped ? ThemeAsset->UI_BubbleDark.Get() : ThemeAsset->UI_BubbleLight.Get())
			: nullptr;
		const FLinearColor FallbackBubbleCol = bIsFlipped ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::BubbleFrontBg();

		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_Bubble,
			ActiveBubbleTex,
			ShiftSliceMargins::SpeechBubble,
			FallbackBubbleCol,
			FLinearColor::White,
			1.0f);
		Border_Bubble->SetPadding(ActiveBubbleTex
			? FMargin(8.0f, 6.0f, 8.0f, 16.0f)
			: FMargin(6.0f, 5.0f, 6.0f, 6.0f));
	}

	// 3. 单层 9-Slice 右下角头像凹槽框（V4 减薄为 4px 精致细框 + 32x32 头像 = 40px 严丝合缝）
	if (Border_AvatarFrame)
	{
		UTexture2D* ActivePortraitTex = ThemeAsset
			? (bIsFlipped ? ThemeAsset->UI_PortraitBox_Dark.Get() : ThemeAsset->UI_PortraitBox_Normal.Get())
			: nullptr;

		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_AvatarFrame,
			ActivePortraitTex,
			ShiftSliceMargins::PortraitBox,
			ShiftPixelStyle::SlotDarkBg(),
			FLinearColor::White,
			1.0f);
		Border_AvatarFrame->SetPadding(ActivePortraitTex ? FMargin(4.0f, 4.0f, 4.0f, 3.0f) : FMargin(3.0f));
		Border_AvatarFrame->SetClipping(EWidgetClipping::ClipToBounds);
	}
}

void UShiftCardWidget::RefreshCardAvatarVisual()
{
	if (!Img_CardAvatar)
	{
		return;
	}

	const UShiftGameSubsystem* Subsystem = nullptr;
	if (const UGameInstance* GI = GetGameInstance())
	{
		Subsystem = GI->GetSubsystem<UShiftGameSubsystem>();
	}

	UTexture2D* AvatarTex = nullptr;
	if (ThemeAsset)
	{
		if (ActiveTargetColleagueId != EShiftColleagueId::None)
		{
			bool bColleagueHigh = false;
			if (Subsystem)
			{
				const FShiftColleagueRunTime ColState = Subsystem->GetColleagueState(ActiveTargetColleagueId);
				bColleagueHigh = UShiftUIThemeDataAsset::IsColleagueHighBlame(ColState.CurrentBlame, ColState.bIsLeaves);
			}
			AvatarTex = ThemeAsset->GetColleagueAvatar(ActiveTargetColleagueId, bColleagueHigh);
		}
		if (!AvatarTex)
		{
			const bool bPlayerHigh = Subsystem && UShiftUIThemeDataAsset::IsPlayerHighBlame(Subsystem->GetBlame());
			AvatarTex = ThemeAsset->GetPlayerAvatar(bIsFlipped, bPlayerHigh);
		}
	}

	const FLinearColor AvatarTint = bCanPlay
		? FLinearColor::White
		: FLinearColor(0.45f, 0.45f, 0.48f, 0.85f);
	ShiftPixelWidgetUtils::ApplyCrispImage(Img_CardAvatar, AvatarTex, FVector2D(32.0f, 32.0f), AvatarTint);
}

void UShiftCardWidget::RefreshHoverArrowAsset()
{
	if (!Img_HoverArrow)
	{
		return;
	}

	UTexture2D* CursorTex = ThemeAsset ? ThemeAsset->Icon_CursorDown.Get() : nullptr;
	if (CursorTex)
	{
		ShiftPixelWidgetUtils::ApplyCrispImage(Img_HoverArrow, CursorTex, FVector2D(28.0f, 24.0f));
	}
	if (bIsDragVisual || CurrentHoverAlpha <= 0.04f || !CursorTex)
	{
		Img_HoverArrow->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftCardWidget::RebuildEffectChipPills(
	const FShiftCardSide& Side,
	const FString& TargetShortName,
	uint32 ActiveDebuffMask)
{
	if (!WidgetTree || !Box_EffectChips)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_EffectChips);

	const bool bHasColleagueChip = (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame != 0 && !TargetShortName.IsEmpty());
	const int32 TotalChips =
		(Side.CardAttribute.KPI != 0 ? 1 : 0) +
		(Side.CardAttribute.Energy != 0 ? 1 : 0) +
		(Side.CardAttribute.Blame != 0 ? 1 : 0) +
		(bHasColleagueChip ? 1 : 0);

	// 3 枚及以上胶囊自动切换紧凑样式（9pt + 14px 图标 + 同事锅纯紫标去重图标），确保 148px 气泡内单行绝不破框
	const bool bCompactRow = (TotalChips >= 3);
	const FMargin ChipPad = bCompactRow ? FMargin(4.0f, 2.0f, 4.0f, 2.0f) : FMargin(5.0f, 2.0f, 6.0f, 2.0f);
	const float BaseGap = bCompactRow ? 2.0f : 4.0f;
	const FVector2D ChipIconSize = bCompactRow ? FVector2D(14.0f, 14.0f) : FVector2D(16.0f, 16.0f);
	const float ChipFontSize = bCompactRow ? ShiftPixelStyle::FontSizeXS : ShiftPixelStyle::FontSizeSM;

	UTexture2D* KPIIcon = ThemeAsset ? ThemeAsset->GetChipIconKPI() : nullptr;
	UTexture2D* EnergyIcon = ThemeAsset ? ThemeAsset->GetChipIconSan() : nullptr;
	UTexture2D* BlameIcon = ThemeAsset ? ThemeAsset->GetChipIconBlame() : nullptr;
	const bool bHasLiDebuff = (ActiveDebuffMask & (1u << 0)) != 0u;
	const bool bHasZhangDebuff = (ActiveDebuffMask & (1u << 1)) != 0u;
	const bool bHasChenDebuff = (ActiveDebuffMask & (1u << 2)) != 0u;
	int32 Count = 0;

	if (Side.CardAttribute.KPI != 0)
	{
		const bool bDebuffed = bHasZhangDebuff && (Side.CardAttribute.KPI > 0);
		const int32 PreviewKPI = bDebuffed
			? FMath::Max(0, Side.CardAttribute.KPI - 1)
			: Side.CardAttribute.KPI;
		const FString KPIText = bDebuffed
			? FString::Printf(TEXT("+%d!"), PreviewKPI)
			: FString::Printf(TEXT("%+d"), PreviewKPI);
		const float GapAfter = (Count + 1 < TotalChips) ? BaseGap : 0.0f;
		ShiftPixelWidgetUtils::AppendPixelIconChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			KPIIcon,
			ChipIconSize,
			KPIText,
			bDebuffed ? ShiftPixelStyle::CrimsonTag() : (PreviewKPI > 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed()),
			ChipPad,
			GapAfter,
			ChipFontSize,
			bDebuffed ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PureWhite());
		++Count;
	}
	if (Side.CardAttribute.Energy != 0)
	{
		const bool bDebuffed = bHasLiDebuff && (Side.CardAttribute.Energy < 0);
		const int32 PreviewEnergy = bDebuffed
			? (Side.CardAttribute.Energy * 2)
			: Side.CardAttribute.Energy;
		const FString EnergyText = bDebuffed
			? FString::Printf(TEXT("%+d!"), PreviewEnergy)
			: FString::Printf(TEXT("%+d"), PreviewEnergy);
		const float GapAfter = (Count + 1 < TotalChips) ? BaseGap : 0.0f;
		ShiftPixelWidgetUtils::AppendPixelIconChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			EnergyIcon,
			ChipIconSize,
			EnergyText,
			bDebuffed ? ShiftPixelStyle::CrimsonTag() : (PreviewEnergy > 0 ? ShiftPixelStyle::PillSky() : ShiftPixelStyle::PillOrange()),
			ChipPad,
			GapAfter,
			ChipFontSize,
			bDebuffed ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PureWhite());
		++Count;
	}
	if (Side.CardAttribute.Blame != 0)
	{
		const bool bDebuffed = bHasChenDebuff && (Side.CardAttribute.Blame > 0);
		const int32 PreviewBlame = bDebuffed
			? (Side.CardAttribute.Blame + 1)
			: Side.CardAttribute.Blame;
		const FString BlameText = bDebuffed
			? FString::Printf(TEXT("%+d!"), PreviewBlame)
			: FString::Printf(TEXT("%+d"), PreviewBlame);
		const float GapAfter = (Count + 1 < TotalChips) ? BaseGap : 0.0f;
		ShiftPixelWidgetUtils::AppendPixelIconChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			BlameIcon,
			ChipIconSize,
			BlameText,
			bDebuffed ? ShiftPixelStyle::CrimsonTag() : (PreviewBlame < 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed()),
			ChipPad,
			GapAfter,
			ChipFontSize,
			bDebuffed ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PureWhite());
		++Count;
	}
	if (bHasColleagueChip)
	{
		// 同事头像已在右下角展示，紫底胶囊直接标「姓名+锅数」省去重复小黑锅图标，避免 3 枚并排撑破气泡
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("%s%+d"), *TargetShortName, Side.ColleagueBlame),
			ShiftPixelStyle::PillPurple(),
			FMargin(5.0f, 2.0f, 5.0f, 2.0f),
			0.0f,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++Count;
	}
	if (Count == 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			ShiftLoc::Str(TEXT("CALM"), TEXT("平稳")),
			ShiftPixelStyle::PillSlate(),
			ChipPad,
			0.0f,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
	}
}

void UShiftCardWidget::ApplyHoverVisuals(bool bShowHoverVisual)
{
	RefreshCardFrameVisuals(bShowHoverVisual);
	RefreshQuoteReveal(bShowHoverVisual);
	RefreshRmbHintVisual(bShowHoverVisual);

	if (bIsDragVisual)
	{
		SetRenderTransformAngle(0.0f);
		SetRenderTranslation(FVector2D::ZeroVector);
		SetRenderScale(FVector2D(1.0f, 1.0f));
		SetColorAndOpacity(FLinearColor::White);
		if (Img_HoverArrow)
		{
			Img_HoverArrow->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::UpdateAnimatedTransformAndTint()
{
	if (bIsDragVisual)
	{
		return;
	}

	const FVector2D FanPose = ShiftPixelWidgetUtils::ComputeCardFanPose(HandIndex, FMath::Max(1, TotalHandCount));
	const float InspectSinkY = CurrentInspectBlurAlpha * 30.0f;
	const float RestY = static_cast<float>(FanPose.Y) + InspectSinkY;
	const float HoverTargetY = -22.0f;

	const float HoverEase = 1.0f - FMath::Pow(1.0f - FMath::Clamp(CurrentHoverAlpha, 0.0f, 1.0f), 2.2f);
	float FinalX = SlotSlideOffsetX;
	float FinalY = FMath::Lerp(RestY, HoverTargetY, HoverEase);
	float FinalAngle = 0.0f;

	// 原地翻面快速展开 + 轻微腾空（支持全局 SHIFT 从左到右错峰波浪翻牌）
	float ScaleX = 1.0f;
	float ScaleY = 1.0f;
	float FlipPopY = 0.0f;
	float FlipTintAlpha = 0.0f;
	if (bIsFlipAnimating && FlipDelayRemaining <= 0.0f)
	{
		const float NormT = FMath::Clamp(FlipElapsed / FMath::Max(0.08f, FlipDuration), 0.0f, 1.0f);
		const float EaseOut = 1.0f - FMath::Pow(1.0f - NormT, 3.0f);
		ScaleX = FMath::Lerp(0.10f, 1.0f, EaseOut);
		FlipPopY = -12.0f * FMath::Sin(NormT * PI);
		FlipTintAlpha = (1.0f - EaseOut) * 0.88f;
	}
	FinalY += FlipPopY;

	// [V4.2] 新牌弧线弹入动效（错峰等待 -> 弧线飞入微弹落定）
	float OpacityMult = 1.0f;
	if (bIsDealAnimating)
	{
		if (DealDelayRemaining > 0.0f)
		{
			FinalX += static_cast<float>(DealStartOffset.X);
			FinalY += static_cast<float>(DealStartOffset.Y);
			FinalAngle += DealStartAngle;
			ScaleX *= 0.80f;
			ScaleY *= 0.80f;
			OpacityMult = 0.0f;
		}
		else
		{
			const float NormT = FMath::Clamp(DealElapsed / FMath::Max(0.06f, DealDuration), 0.0f, 1.0f);
			const float EasePos = 1.0f - FMath::Pow(1.0f - NormT, 3.0f);
			const float BounceY = -11.0f * FMath::Sin(NormT * PI) * (1.0f - NormT * 0.42f);
			FinalX += FMath::Lerp(static_cast<float>(DealStartOffset.X), 0.0f, EasePos);
			FinalY += FMath::Lerp(static_cast<float>(DealStartOffset.Y), 0.0f, EasePos) + BounceY;
			FinalAngle += FMath::Lerp(DealStartAngle, 0.0f, EasePos);

			const float DealScale = (NormT < 0.72f)
				? FMath::Lerp(0.80f, 1.045f, NormT / 0.72f)
				: FMath::Lerp(1.045f, 1.0f, (NormT - 0.72f) / 0.28f);
			ScaleX *= DealScale;
			ScaleY *= DealScale;
			OpacityMult = FMath::Clamp(NormT / 0.24f, 0.0f, 1.0f);
		}
	}

	// [V4.2] 整手重洗前旧牌快速向下收走淡出
	if (bIsShuffleOutAnimating)
	{
		const float NormT = FMath::Clamp(ShuffleOutElapsed / FMath::Max(0.05f, ShuffleOutDuration), 0.0f, 1.0f);
		const float EaseIn = NormT * NormT;
		FinalY += EaseIn * 96.0f;
		FinalAngle += EaseIn * 4.5f;
		const float Shrink = FMath::Lerp(1.0f, 0.90f, EaseIn);
		ScaleX *= Shrink;
		ScaleY *= Shrink;
		OpacityMult *= (1.0f - EaseIn);
	}

	const bool bAtRestEndpoint =
		!bIsFlipAnimating &&
		!bIsDealAnimating &&
		!bIsShuffleOutAnimating &&
		FMath::IsNearlyZero(SlotSlideOffsetX, 0.4f) &&
		(CurrentHoverAlpha <= 0.005f || CurrentHoverAlpha >= 0.995f);
	if (bAtRestEndpoint)
	{
		FinalX = 0.0f;
		FinalY = FMath::RoundToFloat(FinalY);
		FinalAngle = 0.0f;
		ScaleX = 1.0f;
		ScaleY = 1.0f;
	}

	SetRenderTransformAngle(FinalAngle);
	SetRenderTranslation(FVector2D(FinalX, FinalY));
	SetRenderScale(FVector2D(ScaleX, ScaleY));

	if (!bIsDraggingCard)
	{
		const float BaseOpacity = bHiddenForBounceReturn ? 0.0f : (bCanPlay ? 1.0f : 0.45f);
		const float TargetOpacity = FMath::Lerp(BaseOpacity, 0.16f, CurrentInspectBlurAlpha) * OpacityMult;
		SetRenderOpacity(TargetOpacity);
	}

	const float TrailAlpha = (ColorFlashDuration > KINDA_SMALL_NUMBER)
		? FMath::Clamp(ColorFlashRemaining / ColorFlashDuration, 0.0f, 1.0f)
		: 0.0f;
	const float ActiveFlashAlpha = FMath::Max(FlipTintAlpha, TrailAlpha * TrailAlpha);
	const float GlintNorm = (DealGlintDuration > KINDA_SMALL_NUMBER)
		? FMath::Clamp(DealGlintRemaining / DealGlintDuration, 0.0f, 1.0f)
		: 0.0f;
	const float GlintAlpha = GlintNorm * GlintNorm;
	const float NewPulse = (bNewBadgeActive && !bIsShuffleOutAnimating && !bIsDealAnimating)
		? (0.5f + 0.5f * FMath::Sin(NewBadgePulseTime * 4.6f))
		: 0.0f;

	const FLinearColor HoverTint = FMath::Lerp(
		FLinearColor::White,
		FLinearColor(1.05f, 1.04f, 1.01f, 1.0f),
		CurrentHoverAlpha);

	FLinearColor FinalTint = HoverTint;
	if (ActiveFlashAlpha > 0.005f)
	{
		const FLinearColor FlashPeakColor = bColorFlashToDark
			? FLinearColor(1.52f, 0.62f, 0.86f, 1.0f)
			: FLinearColor(1.30f, 1.24f, 1.02f, 1.0f);
		FinalTint = FMath::Lerp(HoverTint, FlashPeakColor, ActiveFlashAlpha);
	}
	if (GlintAlpha > 0.005f)
	{
		// 新牌落位瞬间暖金 / 亮青扫光高光
		const FLinearColor GlintColor = bIsFlipped
			? FLinearColor(1.42f, 0.96f, 1.32f, 1.0f)
			: FLinearColor(1.34f, 1.26f, 0.96f, 1.0f);
		FinalTint = FMath::Lerp(FinalTint, GlintColor, GlintAlpha * 0.78f);
	}
	else if (NewPulse > 0.01f)
	{
		// 新补牌轻柔暖金呼吸微光（悬停即清除）
		FinalTint = FMath::Lerp(FinalTint, FLinearColor(1.08f, 1.06f, 0.96f, 1.0f), NewPulse * 0.55f);
	}
	FinalTint.A = 1.0f;
	SetColorAndOpacity(FinalTint);

	if (Border_NewBadge)
	{
		const bool bShowBadgeNow = bNewBadgeActive && !bIsShuffleOutAnimating && !bIsDragVisual && !(bIsDealAnimating && DealDelayRemaining > 0.0f);
		Border_NewBadge->SetVisibility(bShowBadgeNow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bShowBadgeNow)
		{
			const float BadgeBobY = FMath::Sin(NewBadgePulseTime * 4.6f) * 1.6f;
			const float BadgeScale = FMath::Lerp(0.98f, 1.05f, 0.5f + 0.5f * FMath::Sin(NewBadgePulseTime * 4.6f));
			Border_NewBadge->SetRenderTranslation(FVector2D(0.0f, BadgeBobY));
			Border_NewBadge->SetRenderScale(FVector2D(BadgeScale, BadgeScale));
		}
	}

	if (Img_HoverArrow)
	{
		const bool bHasCursorTex = (ThemeAsset && ThemeAsset->Icon_CursorDown != nullptr);
		const bool bArrowVisible = (bHasCursorTex && CurrentHoverAlpha > 0.04f);
		Img_HoverArrow->SetVisibility(bArrowVisible
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
		if (bArrowVisible)
		{
			const float ArrowBobY = FMath::Sin(HoverArrowBobTime * 6.0f) * 2.5f;
			Img_HoverArrow->SetRenderOpacity(CurrentHoverAlpha);
			Img_HoverArrow->SetRenderTranslation(FVector2D(0.0f, ArrowBobY));
		}
	}
}

void UShiftCardWidget::SetTargetHighlightActive(bool bActive)
{
	if (bIsDragVisual || bTargetHighlightActive == bActive)
	{
		return;
	}

	bTargetHighlightActive = bActive;
	OnCardHoverTargetChanged.Broadcast(ActiveTargetColleagueId, bActive);
}

void UShiftCardWidget::ApplyCardTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const FVector2D SmShadow(1.0f, 1.0f);
	const FLinearColor ShadowCol(0.0f, 0.0f, 0.0f, 0.88f);
	const FVector2D BodyShadow = bIsFlipped ? SmShadow : FVector2D::ZeroVector;

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_CardTitle, FontAsset, ShiftPixelStyle::FontSizeMD, SmShadow, ShadowCol);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Quote, FontAsset, ShiftPixelStyle::FontSizeSM, BodyShadow, ShadowCol);
	if (Txt_Quote)
	{
		Txt_Quote->SetJustification(ETextJustify::Center);
		Txt_Quote->SetAutoWrapText(true);
		Txt_Quote->SetLineHeightPercentage(1.22f);
		if (UVerticalBoxSlot* QuoteVSlot = Cast<UVerticalBoxSlot>(Txt_Quote->Slot))
		{
			// 悬停展开台词时隐藏大图标，台词直接弹性居中填满气泡主区域
			QuoteVSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			QuoteVSlot->SetHorizontalAlignment(HAlign_Fill);
			QuoteVSlot->SetVerticalAlignment(VAlign_Center);
			QuoteVSlot->SetPadding(FMargin(2.0f, 2.0f, 2.0f, 4.0f));
		}
	}
	if (Box_EffectChips)
	{
		if (UVerticalBoxSlot* ChipsVSlot = Cast<UVerticalBoxSlot>(Box_EffectChips->Slot))
		{
			ChipsVSlot->SetHorizontalAlignment(HAlign_Center);
			ChipsVSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 3.0f));
		}
	}
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_TargetWarning, FontAsset, ShiftPixelStyle::FontSizeXS, BodyShadow, ShadowCol);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SideTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow, ShadowCol);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_FitTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow, ShadowCol);
	RefreshNewBadgeVisual();
}

void UShiftCardWidget::EnsureNewBadgeWidget()
{
	if (Border_NewBadge || !WidgetTree || !Border_CardFace)
	{
		return;
	}

	UOverlay* RootOverlay = Cast<UOverlay>(Border_CardFace->GetParent());
	if (!RootOverlay)
	{
		return;
	}

	Border_NewBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_NewBadge"));
	Txt_NewBadge = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_NewBadge"));
	if (!Border_NewBadge || !Txt_NewBadge)
	{
		return;
	}

	Txt_NewBadge->SetText(FText::FromString(TEXT("NEW")));
	Txt_NewBadge->SetJustification(ETextJustify::Center);
	Border_NewBadge->SetContent(Txt_NewBadge);
	Border_NewBadge->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Border_NewBadge->SetVisibility(ESlateVisibility::Collapsed);

	if (UOverlaySlot* BadgeSlot = RootOverlay->AddChildToOverlay(Border_NewBadge))
	{
		BadgeSlot->SetHorizontalAlignment(HAlign_Right);
		BadgeSlot->SetVerticalAlignment(VAlign_Top);
		// 落在 Border_CardFace 顶部 24px 留白与卡面右上角交界处（像文具索引标签），不挡卡名也不影响悬停居中箭头
		BadgeSlot->SetPadding(FMargin(0.0f, 4.0f, 2.0f, 0.0f));
	}
}

void UShiftCardWidget::RefreshNewBadgeVisual()
{
	if (!Border_NewBadge || !Txt_NewBadge)
	{
		return;
	}

	FSlateBrush BadgeBrush;
	BadgeBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	BadgeBrush.TintColor = FSlateColor(ShiftPixelStyle::BrassGold());
	BadgeBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
	BadgeBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::BgDark());
	BadgeBrush.OutlineSettings.Width = 2.0f;
	BadgeBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	BadgeBrush.OutlineSettings.bUseBrushTransparency = false;

	Border_NewBadge->SetBrush(BadgeBrush);
	Border_NewBadge->SetBrushColor(FLinearColor::White);
	Border_NewBadge->SetPadding(FMargin(7.0f, 2.0f, 7.0f, 2.0f));

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_NewBadge,
		FontAsset,
		ShiftPixelStyle::FontSizeSM,
		FVector2D::ZeroVector);
	Txt_NewBadge->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
}

void UShiftCardWidget::EnsureRmbHintWidget()
{
	if (Border_RmbHint || !WidgetTree || !Border_CardFace)
	{
		return;
	}

	UOverlay* RootOverlay = Cast<UOverlay>(Border_CardFace->GetParent());
	if (!RootOverlay)
	{
		return;
	}

	Border_RmbHint = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_RmbHint"));
	Txt_RmbHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_RmbHint"));
	if (!Border_RmbHint || !Txt_RmbHint)
	{
		return;
	}

	Txt_RmbHint->SetText(FText::FromString(ShiftLoc::Pick(TEXT("RMB FLIP"), TEXT("右键单翻"))));
	Txt_RmbHint->SetJustification(ETextJustify::Center);
	Border_RmbHint->SetContent(Txt_RmbHint);
	Border_RmbHint->SetVisibility(ESlateVisibility::Collapsed);

	if (UOverlaySlot* HintSlot = RootOverlay->AddChildToOverlay(Border_RmbHint))
	{
		HintSlot->SetHorizontalAlignment(HAlign_Right);
		HintSlot->SetVerticalAlignment(VAlign_Top);
		// 复用顶部 24px 留白右侧角标位（悬停时 NEW 已自动消退，零重叠、不挡卡名与居中箭头）
		HintSlot->SetPadding(FMargin(0.0f, 5.0f, 3.0f, 0.0f));
	}
}

void UShiftCardWidget::RefreshRmbHintVisual(bool bShowHoverVisual)
{
	bool bCanShow = bShowHoverVisual && !bIsDraggingCard && !bIsDragVisual && !bNewBadgeActive && !bIsShuffleOutAnimating && CurrentInspectBlurAlpha <= 0.05f;
	if (bCanShow)
	{
		if (const UGameInstance* GI = GetGameInstance())
		{
			if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
			{
				const EShiftTutorialStep TutStep = Subsystem->GetTutorialStep();
				const bool bFlipBlockedByTut =
					TutStep == EShiftTutorialStep::P1_DragCard ||
					TutStep == EShiftTutorialStep::P2_FlipDark ||
					TutStep == EShiftTutorialStep::P2_DragBlameCard ||
					TutStep == EShiftTutorialStep::P3_TryMismatch;
				bCanShow = (Subsystem->GetFlowState() == EShiftFlowState::HandReady)
					&& !Subsystem->IsMismatchBeatActive()
					&& !Subsystem->IsTutorialCognitiveBeatActive()
					&& !bFlipBlockedByTut;
			}
		}
	}

	if (!bCanShow)
	{
		if (Border_RmbHint)
		{
			Border_RmbHint->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	EnsureRmbHintWidget();
	if (!Border_RmbHint || !Txt_RmbHint)
	{
		return;
	}

	ShiftPixelWidgetUtils::ApplyChipPill(
		Border_RmbHint,
		ThemeAsset.Get(),
		bIsFlipped ? ShiftPixelStyle::PillPurple() : ShiftPixelStyle::PillSlate(),
		FMargin(6.0f, 1.5f, 6.0f, 1.5f));
	Txt_RmbHint->SetText(FText::FromString(ShiftLoc::Pick(TEXT("RMB FLIP"), TEXT("右键单翻"))));
	Txt_RmbHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_RmbHint,
		ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
		ShiftPixelStyle::FontSizeXS,
		FVector2D(1.0f, 1.0f));
	Border_RmbHint->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UShiftCardWidget::EnsureCardIconWidget()
{
	if (Img_CardIcon || !WidgetTree || !Txt_Quote)
	{
		return;
	}

	UPanelWidget* BubbleInner = Txt_Quote->GetParent();
	if (!BubbleInner)
	{
		return;
	}

	Img_CardIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_CardIcon"));
	if (!Img_CardIcon)
	{
		return;
	}
	Img_CardIcon->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (UPanelSlot* IconSlot = BubbleInner->InsertChildAt(0, Img_CardIcon))
	{
		if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(IconSlot))
		{
			VSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			VSlot->SetHorizontalAlignment(HAlign_Center);
			VSlot->SetVerticalAlignment(VAlign_Center);
			VSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 2.0f));
		}
	}
}

void UShiftCardWidget::RefreshCardIconVisual()
{
	if (!Img_CardIcon)
	{
		return;
	}

	UTexture2D* IconTex = ThemeAsset ? ThemeAsset->ResolveCardIcon(CachedCardId, bIsFlipped) : nullptr;
	const FLinearColor IconTint = bCanPlay
		? FLinearColor::White
		: FLinearColor(0.55f, 0.55f, 0.58f, 0.85f);
	// [V5] 64x64 原生像素表/里双面图标 1:1 清晰显示
	ShiftPixelWidgetUtils::ApplyCrispImage(Img_CardIcon, IconTex, FVector2D(64.0f, 64.0f), IconTint);
	if (IconTex)
	{
		Img_CardIcon->SetVisibility(bQuoteRevealed ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UShiftCardWidget::RefreshQuoteReveal(bool bShowHoverVisual)
{
	if (!Txt_Quote)
	{
		return;
	}

	if (bIsDragVisual)
	{
		bQuoteRevealed = true;
		Txt_Quote->SetVisibility(ESlateVisibility::Collapsed);
		if (Img_CardIcon)
		{
			Img_CardIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	const bool bHasIconAsset = (Img_CardIcon != nullptr && ThemeAsset != nullptr && ThemeAsset->ResolveCardIcon(CachedCardId, bIsFlipped) != nullptr);
	const bool bReveal = !bHasIconAsset || bAlwaysShowCardQuote || bIsDragVisual || bShowHoverVisual;
	const bool bCurrentlyVisible = (Txt_Quote->GetVisibility() != ESlateVisibility::Collapsed);
	const bool bDesiredIconVisible = (bHasIconAsset && !bReveal);
	const bool bCurrentIconVisible = (Img_CardIcon && Img_CardIcon->GetVisibility() != ESlateVisibility::Collapsed);
	if (bReveal == bQuoteRevealed && bCurrentlyVisible == bReveal && bCurrentIconVisible == bDesiredIconVisible)
	{
		return;
	}
	bQuoteRevealed = bReveal;
	Txt_Quote->SetVisibility(bReveal ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Img_CardIcon)
	{
		// 悬停/拖拽展开台词时自动隐藏大图标，彻底杜绝图标被多行台词挤压变形
		Img_CardIcon->SetVisibility(bDesiredIconVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
