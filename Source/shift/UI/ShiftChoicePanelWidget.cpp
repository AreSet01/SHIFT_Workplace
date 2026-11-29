#include "UI/ShiftChoicePanelWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Text/TextLayout.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"

namespace ShiftChoicePanelInternal
{
	struct FChoiceRevealAnimState
	{
		float Elapsed = 0.0f;
		float Duration = 0.0f;
		bool bSuccess = false;
		bool bWasInResult = false;
	};

	static TMap<TWeakObjectPtr<const UShiftChoicePanelWidget>, FChoiceRevealAnimState> GChoiceRevealAnimMap;

	static FChoiceRevealAnimState& GetRevealAnimState(const UShiftChoicePanelWidget* Widget)
	{
		for (auto It = GChoiceRevealAnimMap.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
		return GChoiceRevealAnimMap.FindOrAdd(Widget);
	}

	static FLinearColor ScaleRGBPreserveAlpha(const FLinearColor& Color, float Factor)
	{
		return FLinearColor(Color.R * Factor, Color.G * Factor, Color.B * Factor, Color.A);
	}

	static FString BuildResultReactionQuote(
		const FShiftReplyChoice& Chosen,
		bool bShifted)
	{
		const FShiftStateAttribute& Delta = Chosen.ChoiceAttribute;
		const bool bBlamedColleague = (Chosen.ColleagueId != EShiftColleagueId::None && Chosen.ColleagueBlameChange > 0);
		const bool bSoothedColleague = (Chosen.ColleagueId != EShiftColleagueId::None && Chosen.ColleagueBlameChange < 0);
		const bool bPlayerBackfired = (Delta.Blame > 0) || (Delta.KPI < 0);
		const bool bPlayerGained = (Delta.KPI > 0) || (Delta.Blame < 0) || (Delta.Energy > 0);
		const bool bEnergyDrainOnly = !bPlayerBackfired && !bPlayerGained && (Delta.Energy < 0);

		const TCHAR* ReactionQuote = ShiftLoc::Pick(TEXT("Clean clear!"), TEXT("平稳过关！"));
		if (bShifted)
		{
			if (bPlayerBackfired)
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Oof -- that backfired right on the spot..."),
					TEXT("糟了，当场变脸撞枪口上了…"));
			}
			else if (bSoothedColleague)
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Nice save -- and cooled your teammate down!"),
					TEXT("险险圆了回来，顺手给同事消了火！"));
			}
			else if (bBlamedColleague)
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Clean blame pivot -- not a scratch on you!"),
					TEXT("完美反转甩锅，深藏功与名！"));
			}
			else if (bPlayerGained)
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Huge shift -- that paid off big time!"),
					TEXT("当场变脸大成功，这波血赚！"));
			}
			else
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Clutch bluff -- somehow they bought it!"),
					TEXT("极限变脸糊弄过去了！"));
			}
		}
		else
		{
			if (bPlayerBackfired && bBlamedColleague)
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Worst of both worlds -- things got messy..."),
					TEXT("两边不讨好，场面有点失控…"));
			}
			else if (bPlayerBackfired)
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Ouch -- ate the blame after all..."),
					TEXT("完蛋，还是吃亏背锅了…"));
			}
			else if (bEnergyDrainOnly)
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Tiring, sure, but kept it together!"),
					TEXT("累是累了点，好歹稳住了！"));
			}
			else if (bPlayerGained)
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Solid -- playing along paid off!"),
					TEXT("稳了，顺着演这波不亏！"));
			}
			else
			{
				ReactionQuote = ShiftLoc::Pick(
					TEXT("Smooth sailing -- got through cleanly!"),
					TEXT("波澜不惊，平安过关！"));
			}
		}

		return FString(ReactionQuote);
	}

	static FString BuildKeepActionChipText(const FString& RawChoiceLabel)
	{
		FString Clean = ShiftPixelWidgetUtils::SanitizePixelString(RawChoiceLabel);
		Clean.TrimStartAndEndInline();
		while (Clean.EndsWith(TEXT(">")))
		{
			Clean.LeftChopInline(1, EAllowShrinking::No);
			Clean.TrimEndInline();
		}
		if (Clean.IsEmpty())
		{
			return ShiftLoc::Str(TEXT("Play As Is [Space]"), TEXT("顺着发送 [Space]"));
		}
		if (!Clean.Contains(TEXT("Space"), ESearchCase::IgnoreCase))
		{
			Clean += TEXT(" [Space]");
		}
		return Clean;
	}
}

void UShiftChoicePanelWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_KeepOption)
	{
		Btn_KeepOption->OnClicked.AddUniqueDynamic(this, &UShiftChoicePanelWidget::OnKeepOptionClicked);
	}
	if (Btn_ShiftOption)
	{
		Btn_ShiftOption->OnClicked.AddUniqueDynamic(this, &UShiftChoicePanelWidget::OnShiftOptionClicked);
	}
	if (Btn_ConfirmResult)
	{
		Btn_ConfirmResult->OnClicked.AddUniqueDynamic(this, &UShiftChoicePanelWidget::OnConfirmResultClicked);
	}

	ApplyStaticChromeAndTypography();
}

void UShiftChoicePanelWidget::NativeDestruct()
{
	if (Btn_KeepOption)
	{
		Btn_KeepOption->OnClicked.RemoveDynamic(this, &UShiftChoicePanelWidget::OnKeepOptionClicked);
	}
	if (Btn_ShiftOption)
	{
		Btn_ShiftOption->OnClicked.RemoveDynamic(this, &UShiftChoicePanelWidget::OnShiftOptionClicked);
	}
	if (Btn_ConfirmResult)
	{
		Btn_ConfirmResult->OnClicked.RemoveDynamic(this, &UShiftChoicePanelWidget::OnConfirmResultClicked);
	}

	ShiftChoicePanelInternal::GChoiceRevealAnimMap.Remove(this);

	Super::NativeDestruct();
}

void UShiftChoicePanelWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	bool bDirty = false;

	const bool bKeepActive = Panel_ChoiceButtons && Panel_ChoiceButtons->IsVisible()
		&& Btn_KeepOption && Btn_KeepOption->IsVisible() && Btn_KeepOption->GetIsEnabled();
	const bool bShiftActive = Panel_ChoiceButtons && Panel_ChoiceButtons->IsVisible()
		&& Btn_ShiftOption && Btn_ShiftOption->IsVisible() && Btn_ShiftOption->GetIsEnabled();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_KeepOption, bKeepActive, 1.02f);
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ShiftOption, bShiftActive, 1.08f);
	const APlayerController* OwningPC = GetOwningPlayer();
	const bool bPhysSpaceDown = OwningPC &&
		(OwningPC->IsInputKeyDown(EKeys::SpaceBar) || OwningPC->IsInputKeyDown(EKeys::Enter));
	const bool bKeepPressed = bKeepActive && (Btn_KeepOption->IsPressed() || bPhysSpaceDown);
	const float TargetKeep = (bKeepActive && Btn_KeepOption->IsHovered() && !bKeepPressed) ? 1.0f : 0.0f;
	if (bKeepPressed != bLastKeepPressed)
	{
		bLastKeepPressed = bKeepPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(KeepBubbleHoverAlpha, TargetKeep, 0.002f))
	{
		const float Speed = (TargetKeep > KeepBubbleHoverAlpha) ? 18.0f : 13.0f;
		KeepBubbleHoverAlpha = FMath::FInterpTo(KeepBubbleHoverAlpha, TargetKeep, InDeltaTime, Speed);
		if (FMath::Abs(KeepBubbleHoverAlpha - TargetKeep) < 0.004f)
		{
			KeepBubbleHoverAlpha = TargetKeep;
		}
		bDirty = true;
	}

	const bool bConfirmActive = Panel_ResultReveal && Panel_ResultReveal->IsVisible()
		&& Btn_ConfirmResult && Btn_ConfirmResult->IsVisible() && Btn_ConfirmResult->GetIsEnabled();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ConfirmResult, bConfirmActive, 1.04f);
	const bool bConfirmPressed = bConfirmActive && (Btn_ConfirmResult->IsPressed() || bPhysSpaceDown);
	const float TargetConfirm = (bConfirmActive && Btn_ConfirmResult->IsHovered() && !bConfirmPressed) ? 1.0f : 0.0f;
	if (bConfirmPressed != bLastConfirmPressed)
	{
		bLastConfirmPressed = bConfirmPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(ConfirmBtnHoverAlpha, TargetConfirm, 0.002f))
	{
		const float Speed = (TargetConfirm > ConfirmBtnHoverAlpha) ? 18.0f : 13.0f;
		ConfirmBtnHoverAlpha = FMath::FInterpTo(ConfirmBtnHoverAlpha, TargetConfirm, InDeltaTime, Speed);
		if (FMath::Abs(ConfirmBtnHoverAlpha - TargetConfirm) < 0.004f)
		{
			ConfirmBtnHoverAlpha = TargetConfirm;
		}
		bDirty = true;
	}

	if (bKeepActive || bConfirmActive)
	{
		bDirty = true;
	}

	if (bDirty)
	{
		UpdateHoverVisuals();
	}

	ShiftChoicePanelInternal::FChoiceRevealAnimState& RevealAnim = ShiftChoicePanelInternal::GetRevealAnimState(this);
	if (RevealAnim.Duration > 0.0f && Panel_ResultReveal && Panel_ResultReveal->IsVisible())
	{
		RevealAnim.Elapsed += InDeltaTime;
		const bool bFinished = (RevealAnim.Elapsed >= RevealAnim.Duration);

		if (Border_PlayerAvatarFrame)
		{
			const float T = FMath::Clamp(RevealAnim.Elapsed / 0.46f, 0.0f, 1.0f);
			float AvatarScale = 1.0f;
			if (!bFinished && T < 1.0f)
			{
				AvatarScale = (T < 0.42f)
					? FMath::Lerp(0.76f, RevealAnim.bSuccess ? 1.18f : 1.06f, FMath::InterpEaseOut(0.0f, 1.0f, T / 0.42f, 2.2f))
					: FMath::Lerp(RevealAnim.bSuccess ? 1.18f : 1.06f, 1.0f, (T - 0.42f) / 0.58f);
			}
			Border_PlayerAvatarFrame->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			Border_PlayerAvatarFrame->SetRenderScale(FVector2D(AvatarScale, AvatarScale));
			if (RevealAnim.bSuccess && !bFinished)
			{
				const float Glow = FMath::Clamp(1.0f - RevealAnim.Elapsed / 0.95f, 0.0f, 1.0f);
				Border_PlayerAvatarFrame->SetContentColorAndOpacity(FMath::Lerp(
					FLinearColor::White,
					FLinearColor(1.26f, 1.34f, 0.94f, 1.0f),
					Glow * 0.80f));
			}
			else
			{
				Border_PlayerAvatarFrame->SetContentColorAndOpacity(FLinearColor::White);
			}
		}

		if (Box_ResultChips)
		{
			const int32 ChipCount = Box_ResultChips->GetChildrenCount();
			for (int32 i = 0; i < ChipCount; ++i)
			{
				UWidget* Chip = Box_ResultChips->GetChildAt(i);
				if (!Chip) { continue; }
				Chip->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
				if (bFinished)
				{
					Chip->SetRenderScale(FVector2D(1.0, 1.0));
					Chip->SetRenderTranslation(FVector2D::ZeroVector);
					continue;
				}
				const float LocalT = FMath::Clamp((RevealAnim.Elapsed - 0.085f * static_cast<float>(i)) / 0.36f, 0.0f, 1.0f);
				if (LocalT <= 0.0f)
				{
					Chip->SetRenderScale(FVector2D(0.45, 0.45));
					Chip->SetRenderTranslation(FVector2D(0.0, 6.0));
				}
				else if (LocalT < 0.52f)
				{
					const float K = FMath::InterpEaseOut(0.0f, 1.0f, LocalT / 0.52f, 2.2f);
					const float S = FMath::Lerp(0.45f, 1.34f, K);
					Chip->SetRenderScale(FVector2D(S, S));
					Chip->SetRenderTranslation(FVector2D(0.0, static_cast<double>(FMath::Lerp(6.0f, -4.0f, K))));
				}
				else
				{
					const float K = (LocalT - 0.52f) / 0.48f;
					const float S = FMath::Lerp(1.34f, 1.0f, K);
					Chip->SetRenderScale(FVector2D(S, S));
					Chip->SetRenderTranslation(FVector2D(0.0, static_cast<double>(FMath::Lerp(-4.0f, 0.0f, K))));
				}
			}
		}

		if (bFinished)
		{
			RevealAnim.Duration = 0.0f;
		}
	}
}

void UShiftChoicePanelWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	ApplyStaticChromeAndTypography();
}

void UShiftChoicePanelWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem, bool bPlayerSayAlreadyShownInIM)
{
	if (!Subsystem)
	{
		return;
	}

	ApplyStaticChromeAndTypography();

	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const FShiftChoiceTimeInteraction& Inter = Subsystem->GetActiveInteraction();
	const bool bIsChoosing = (FlowState == EShiftFlowState::ShiftChoosing);
	const bool bIsResult = (FlowState == EShiftFlowState::ShiftResult);

	// 保持外框透明，避免叠出额外边框
	if (Border_DeckFrame)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_DeckFrame,
			nullptr,
			FMargin(0.0f),
			FLinearColor::Transparent,
			FLinearColor::Transparent,
			1.0f);
		Border_DeckFrame->SetPadding(FMargin(0.0f));
	}

	if (Txt_ChoiceHint)
	{
		Txt_ChoiceHint->SetText(FText::GetEmpty());
		Txt_ChoiceHint->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Panel_ChoiceButtons)
	{
		Panel_ChoiceButtons->SetVisibility(bIsChoosing
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (Btn_ShiftOption)
	{
		// 反转回复已改由中央 SHIFT 键触发，隐藏旧右侧按钮
		Btn_ShiftOption->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (bIsChoosing)
	{
		const FShiftReplyChoice& KeepOpt = Inter.CurrentBranch.KeepOption;
		const FString KeepSayClean = ShiftPixelWidgetUtils::SanitizePixelString(KeepOpt.PlayerSay.ToString());
		const FString FallbackLabel = ShiftPixelWidgetUtils::SanitizePixelString(KeepOpt.ChoiceLabel.ToString());
		const FString ActionChipText = ShiftChoicePanelInternal::BuildKeepActionChipText(KeepOpt.ChoiceLabel.ToString());
		const bool bDarkPlannedBubble = Inter.bPlayedBackSide;

		const bool bHasKeyChip = (Border_KeepKeyChip != nullptr && Txt_KeepKeyTag != nullptr);
		if (Border_KeepKeyChip)
		{
			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_KeepKeyChip,
				ThemeAsset.Get(),
				bDarkPlannedBubble ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::PillSky(),
				FMargin(10.0f, 3.0f, 10.0f, 3.0f));
			if (UVerticalBoxSlot* ChipVSlot = Cast<UVerticalBoxSlot>(Border_KeepKeyChip->Slot))
			{
				ChipVSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 7.0f));
			}
			Border_KeepKeyChip->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		if (Txt_KeepKeyTag)
		{
			Txt_KeepKeyTag->SetText(FText::FromString(ActionChipText));
			Txt_KeepKeyTag->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
			Txt_KeepKeyTag->SetClipping(EWidgetClipping::ClipToBounds);
			Txt_KeepKeyTag->SetVisibility(ESlateVisibility::HitTestInvisible);
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_KeepKeyTag,
				ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
				ShiftPixelStyle::FontSizeXS,
				FVector2D(1.0f, 1.0f));
		}

		if (Btn_KeepOption)
		{
			Btn_KeepOption->SetVisibility(ESlateVisibility::Visible);
			UTexture2D* ChoiceBtnTex = ThemeAsset
				? (bDarkPlannedBubble ? ThemeAsset->UI_ChoiceShift.Get() : ThemeAsset->UI_ChoiceKeep.Get())
				: nullptr;
			const FLinearColor FallbackBase = bDarkPlannedBubble
				? ShiftPixelStyle::ShiftOptBg()
				: ShiftPixelStyle::KeepOptBg();
			const FLinearColor HoverTint = bDarkPlannedBubble
				? FLinearColor(1.42f, 1.18f, 1.24f, 1.0f)
				: FLinearColor(1.26f, 1.44f, 1.66f, 1.0f);
			const FLinearColor PressTint = bDarkPlannedBubble
				? FLinearColor(0.76f, 0.66f, 0.72f, 1.0f)
				: FLinearColor(0.74f, 0.80f, 0.88f, 1.0f);

			ShiftPixelWidgetUtils::ApplyNineSliceButton(
				Btn_KeepOption,
				ChoiceBtnTex,
				ShiftSliceMargins::ChoiceBtn,
				FallbackBase,
				ShiftChoicePanelInternal::ScaleRGBPreserveAlpha(FallbackBase, 1.28f),
				ShiftChoicePanelInternal::ScaleRGBPreserveAlpha(FallbackBase, 0.78f),
				1.0f);
			if (ChoiceBtnTex)
			{
				ShiftPixelWidgetUtils::OverrideButtonStateTints(
					Btn_KeepOption,
					FLinearColor::White,
					HoverTint,
					PressTint);
			}
			Btn_KeepOption->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			ShiftPixelWidgetUtils::SetButtonContentPadding(
				Btn_KeepOption,
				FMargin(24.0f, 16.0f, 24.0f, 20.0f),
				3.0f);
			if (UButtonSlot* KeepSlot = Cast<UButtonSlot>(Btn_KeepOption->GetContentSlot()))
			{
				KeepSlot->SetPadding(FMargin(0.0f));
				KeepSlot->SetHorizontalAlignment(HAlign_Center);
				KeepSlot->SetVerticalAlignment(VAlign_Center);
			}
			if (UHorizontalBoxSlot* KeepHSlot = Cast<UHorizontalBoxSlot>(Btn_KeepOption->Slot))
			{
				KeepHSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
				KeepHSlot->SetHorizontalAlignment(HAlign_Center);
				KeepHSlot->SetVerticalAlignment(VAlign_Center);
			}
		}

		if (Txt_KeepOptionSay)
		{
			FString KeepSayLine = !KeepSayClean.IsEmpty()
				? (ShiftLoc::IsEN()
					? FString::Printf(TEXT("\"%s\""), *KeepSayClean)
					: FString::Printf(TEXT("「%s」"), *KeepSayClean))
				: FallbackLabel;
			if (!bHasKeyChip)
			{
				KeepSayLine += FString::Printf(TEXT("\n[ %s ]"), *ActionChipText);
			}
			Txt_KeepOptionSay->SetText(FText::FromString(KeepSayLine));
			Txt_KeepOptionSay->SetColorAndOpacity(FSlateColor(
				bDarkPlannedBubble ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::PureWhite()));
			Txt_KeepOptionSay->SetJustification(ETextJustify::Center);
			Txt_KeepOptionSay->SetAutoWrapText(true);
			Txt_KeepOptionSay->SetLineHeightPercentage(ShiftLoc::IsEN() ? 1.24f : 1.32f);
			Txt_KeepOptionSay->SetVisibility(ESlateVisibility::HitTestInvisible);
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_KeepOptionSay,
				ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
				ShiftPixelStyle::FontSizeMD,
				FVector2D(1.0f, 1.0f));
		}
	}

	if (Panel_ResultReveal)
	{
		Panel_ResultReveal->SetVisibility(bIsResult
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (bIsResult)
	{
		const FShiftReplyChoice& Chosen = Inter.ChosenResult;
		const bool bShifted = Inter.bChoseShiftFace;

		if (Border_PlayerAvatarFrame)
		{
			if (UHorizontalBoxSlot* AvatarHSlot = Cast<UHorizontalBoxSlot>(Border_PlayerAvatarFrame->Slot))
			{
				AvatarHSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
				AvatarHSlot->SetHorizontalAlignment(HAlign_Left);
				AvatarHSlot->SetVerticalAlignment(VAlign_Center);
			}

			UTexture2D* PortraitBoxTex = ThemeAsset
				? (bShifted ? ThemeAsset->UI_PortraitBox_Dark.Get() : ThemeAsset->UI_PortraitBox_Normal.Get())
				: nullptr;
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				Border_PlayerAvatarFrame,
				PortraitBoxTex,
				ShiftSliceMargins::PortraitBox,
				bShifted ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::SlotDarkBg(),
				FLinearColor::White,
				1.0f);
			Border_PlayerAvatarFrame->SetPadding(FMargin(8.0f, 8.0f, 8.0f, 4.0f));
			Border_PlayerAvatarFrame->SetClipping(EWidgetClipping::ClipToBounds);
		}

		const bool bPlayerHighBlame = UShiftUIThemeDataAsset::IsPlayerHighBlame(Subsystem->GetBlame());
		ShiftPixelWidgetUtils::ApplyCrispImage(
			Img_PlayerAvatar,
			ThemeAsset ? ThemeAsset->GetPlayerAvatar(bShifted, bPlayerHighBlame) : nullptr,
			FVector2D(120.0f, 120.0f));
		if (Img_PlayerAvatar)
		{
			if (UBorderSlot* ImgBorderSlot = Cast<UBorderSlot>(Img_PlayerAvatar->Slot))
			{
				ImgBorderSlot->SetHorizontalAlignment(HAlign_Center);
				ImgBorderSlot->SetVerticalAlignment(VAlign_Bottom);
			}
		}

		UTexture2D* ResultBtnTex = ThemeAsset
			? (bShifted ? ThemeAsset->UI_ChoiceShift.Get() : ThemeAsset->UI_ChoiceKeep.Get())
			: nullptr;
		const FLinearColor FallbackResultBase = bShifted
			? ShiftPixelStyle::ShiftOptBg()
			: ShiftPixelStyle::KeepOptBg();
		const FLinearColor ResultHoverTint = bShifted
			? FLinearColor(1.42f, 1.18f, 1.24f, 1.0f)
			: FLinearColor(1.26f, 1.44f, 1.66f, 1.0f);
		const FLinearColor ResultPressTint = bShifted
			? FLinearColor(0.76f, 0.66f, 0.72f, 1.0f)
			: FLinearColor(0.74f, 0.80f, 0.88f, 1.0f);

		if (Btn_ConfirmResult)
		{
			ShiftPixelWidgetUtils::ApplyNineSliceButton(
				Btn_ConfirmResult,
				ResultBtnTex,
				ShiftSliceMargins::ChoiceBtn,
				FallbackResultBase,
				ShiftChoicePanelInternal::ScaleRGBPreserveAlpha(FallbackResultBase, 1.28f),
				ShiftChoicePanelInternal::ScaleRGBPreserveAlpha(FallbackResultBase, 0.78f),
				1.0f);
			if (ResultBtnTex)
			{
				ShiftPixelWidgetUtils::OverrideButtonStateTints(
					Btn_ConfirmResult,
					FLinearColor::White,
					ResultHoverTint,
					ResultPressTint);
			}
			Btn_ConfirmResult->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			ShiftPixelWidgetUtils::SetButtonContentPadding(
				Btn_ConfirmResult,
				FMargin(22.0f, 16.0f, 22.0f, 20.0f),
				3.0f);
			if (UButtonSlot* ConfirmSlot = Cast<UButtonSlot>(Btn_ConfirmResult->GetContentSlot()))
			{
				ConfirmSlot->SetPadding(FMargin(0.0f));
				ConfirmSlot->SetHorizontalAlignment(HAlign_Fill);
				ConfirmSlot->SetVerticalAlignment(VAlign_Center);
			}
			if (UHorizontalBoxSlot* ConfirmHSlot = Cast<UHorizontalBoxSlot>(Btn_ConfirmResult->Slot))
			{
				ConfirmHSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				ConfirmHSlot->SetHorizontalAlignment(HAlign_Fill);
				ConfirmHSlot->SetVerticalAlignment(VAlign_Center);
			}
		}

		// 透明化旧 Border_RevealBubble，避免遮挡外层按钮贴图
		if (Border_RevealBubble)
		{
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				Border_RevealBubble,
				nullptr,
				FMargin(0.0f),
				FLinearColor::Transparent,
				FLinearColor::Transparent,
				1.0f);
			Border_RevealBubble->SetPadding(FMargin(0.0f));
		}

		// 设为 HitTestInvisible，避免截获外层按钮的悬停与点击
		RebuildResultDeltaChips(Subsystem, Chosen);
		if (Box_ResultChips)
		{
			Box_ResultChips->SetVisibility(ESlateVisibility::HitTestInvisible);
			if (UVerticalBoxSlot* ChipsVSlot = Cast<UVerticalBoxSlot>(Box_ResultChips->Slot))
			{
				ChipsVSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
			}
		}
		RefreshCausalBreakdown(Subsystem);

		const FString ReactionQuote = ShiftChoicePanelInternal::BuildResultReactionQuote(Chosen, bShifted);

		if (Txt_ResultDetail)
		{
			Txt_ResultDetail->SetVisibility(ESlateVisibility::HitTestInvisible);
			Txt_ResultDetail->SetText(FText::FromString(ReactionQuote));
			Txt_ResultDetail->SetColorAndOpacity(FSlateColor(
				bShifted ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::PureWhite()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_ResultDetail,
				ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
				ShiftPixelStyle::FontSizeMD,
				FVector2D(1.0f, 1.0f));
			Txt_ResultDetail->SetLineHeightPercentage(1.32f);
		}

		if (Txt_ResultContinueHint)
		{
			Txt_ResultContinueHint->SetText(FText::GetEmpty());
			Txt_ResultContinueHint->SetVisibility(ESlateVisibility::Collapsed);
		}

		ShiftChoicePanelInternal::FChoiceRevealAnimState& RevealAnim = ShiftChoicePanelInternal::GetRevealAnimState(this);
		if (!RevealAnim.bWasInResult)
		{
			const bool bRevealBackfire = (Chosen.ChoiceAttribute.Blame > 0) || (Chosen.ChoiceAttribute.KPI < 0);
			RevealAnim.Elapsed = 0.0f;
			RevealAnim.Duration = 1.15f;
			RevealAnim.bSuccess = !bRevealBackfire;
			RevealAnim.bWasInResult = true;
		}
	}
	else
	{
		if (Border_CausalBreakdown)
		{
			Border_CausalBreakdown->SetVisibility(ESlateVisibility::Collapsed);
		}
		ShiftChoicePanelInternal::FChoiceRevealAnimState& RevealAnim = ShiftChoicePanelInternal::GetRevealAnimState(this);
		RevealAnim.Duration = 0.0f;
		RevealAnim.bWasInResult = false;
		if (Border_PlayerAvatarFrame)
		{
			Border_PlayerAvatarFrame->SetRenderScale(FVector2D(1.0, 1.0));
			Border_PlayerAvatarFrame->SetContentColorAndOpacity(FLinearColor::White);
		}
	}

	KeepBubbleHoverAlpha = 0.0f;
	ConfirmBtnHoverAlpha = 0.0f;
	bLastKeepPressed = false;
	bLastConfirmPressed = false;
	UpdateHoverVisuals();

	BP_OnChoicePhaseChanged(FlowState, Inter.bChoseShiftFace);
}

bool UShiftChoicePanelWidget::IsPointerHoveringControls() const
{
	return (Btn_KeepOption && Btn_KeepOption->IsHovered()) ||
		(Btn_ShiftOption && Btn_ShiftOption->IsHovered()) ||
		(Btn_ConfirmResult && Btn_ConfirmResult->IsHovered());
}

void UShiftChoicePanelWidget::OnKeepOptionClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ResolveDialogueChoice(false);
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftChoicePanelWidget::OnShiftOptionClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ResolveDialogueChoice(true);
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftChoicePanelWidget::OnConfirmResultClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.90f, 1.06f);
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ConfirmDialogueResult();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

UShiftGameSubsystem* UShiftChoicePanelWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}

void UShiftChoicePanelWidget::ApplyStaticChromeAndTypography()
{
	using namespace ShiftChoicePanelInternal;

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const FVector2D SmShadow(1.0f, 1.0f);

	if (Border_DeckFrame)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_DeckFrame,
			nullptr,
			FMargin(0.0f),
			FLinearColor::Transparent,
			FLinearColor::Transparent,
			1.0f);
		Border_DeckFrame->SetPadding(FMargin(0.0f));
	}

	if (Btn_KeepOption)
	{
		const FLinearColor KeepBase = ShiftPixelStyle::KeepOptBg();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_KeepOption,
			ThemeAsset ? ThemeAsset->UI_ChoiceKeep.Get() : nullptr,
			ShiftSliceMargins::ChoiceBtn,
			KeepBase,
			ScaleRGBPreserveAlpha(KeepBase, 1.18f),
			ScaleRGBPreserveAlpha(KeepBase, 0.85f),
			1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_KeepOption, FMargin(20.0f, 16.5f, 20.0f, 19.5f), 1.0f);
		if (UButtonSlot* KeepSlot = Cast<UButtonSlot>(Btn_KeepOption->GetContentSlot()))
		{
			KeepSlot->SetPadding(FMargin(0.0f));
			KeepSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	if (Btn_ShiftOption)
	{
		const FLinearColor ShiftBase = ShiftPixelStyle::ShiftOptBg();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_ShiftOption,
			ThemeAsset ? ThemeAsset->UI_ChoiceShift.Get() : nullptr,
			ShiftSliceMargins::ChoiceBtn,
			ShiftBase,
			ScaleRGBPreserveAlpha(ShiftBase, 1.18f),
			ScaleRGBPreserveAlpha(ShiftBase, 0.85f),
			1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ShiftOption, FMargin(20.0f, 16.5f, 20.0f, 19.5f), 1.0f);
		if (UButtonSlot* ShiftSlot = Cast<UButtonSlot>(Btn_ShiftOption->GetContentSlot()))
		{
			ShiftSlot->SetPadding(FMargin(0.0f));
			ShiftSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	if (Border_KeepKeyChip)
	{
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_KeepKeyChip,
			ThemeAsset.Get(),
			ShiftPixelStyle::OceanBlue(),
			FMargin(8.0f, 2.0f, 8.0f, 2.0f));
	}

	if (Border_ShiftKeyChip)
	{
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_ShiftKeyChip,
			ThemeAsset.Get(),
			ShiftPixelStyle::CrimsonTag(),
			FMargin(8.0f, 2.0f, 8.0f, 2.0f));
	}

	if (Btn_ConfirmResult)
	{
		UTexture2D* DefaultBtnTex = ThemeAsset ? ThemeAsset->UI_ChoiceKeep.Get() : nullptr;
		const FLinearColor DefaultBase = ShiftPixelStyle::KeepOptBg();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_ConfirmResult,
			DefaultBtnTex,
			ShiftSliceMargins::ChoiceBtn,
			DefaultBase,
			ScaleRGBPreserveAlpha(DefaultBase, 1.28f),
			ScaleRGBPreserveAlpha(DefaultBase, 0.78f),
			1.0f);
		if (DefaultBtnTex)
		{
			ShiftPixelWidgetUtils::OverrideButtonStateTints(
				Btn_ConfirmResult,
				FLinearColor::White,
				FLinearColor(1.26f, 1.44f, 1.66f, 1.0f),
				FLinearColor(0.74f, 0.80f, 0.88f, 1.0f));
		}
		Btn_ConfirmResult->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ConfirmResult, FMargin(20.0f, 12.0f, 20.0f, 15.0f), 3.0f);
		if (UButtonSlot* ConfirmSlot = Cast<UButtonSlot>(Btn_ConfirmResult->GetContentSlot()))
		{
			ConfirmSlot->SetPadding(FMargin(0.0f));
			ConfirmSlot->SetHorizontalAlignment(HAlign_Fill);
			ConfirmSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	if (Txt_ChoiceHint)
	{
		Txt_ChoiceHint->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Btn_ShiftOption)
	{
		Btn_ShiftOption->SetVisibility(ESlateVisibility::Collapsed);
	}
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ChoiceHint, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_KeepKeyTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_KeepOptionSay, FontAsset, ShiftPixelStyle::FontSizeMD, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ShiftKeyTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ShiftOptionSay, FontAsset, ShiftPixelStyle::FontSizeSM, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ResultDetail, FontAsset, ShiftPixelStyle::FontSizeMD, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ResultContinueHint, FontAsset, ShiftPixelStyle::FontSizeSM, SmShadow);

	if (Txt_KeepOptionSay)
	{
		Txt_KeepOptionSay->SetLineHeightPercentage(1.30f);
	}
	if (Txt_ShiftOptionSay)
	{
		Txt_ShiftOptionSay->SetLineHeightPercentage(1.30f);
	}
	if (Txt_ResultDetail)
	{
		Txt_ResultDetail->SetLineHeightPercentage(1.30f);
	}
	if (Txt_ResultContinueHint)
	{
		Txt_ResultContinueHint->SetJustification(ETextJustify::Center);
	}
}

void UShiftChoicePanelWidget::UpdateHoverVisuals()
{
	const double NowSec = GetWorld() ? GetWorld()->GetRealTimeSeconds() : FPlatformTime::Seconds();
	const float Pulse = 0.5f + 0.5f * FMath::Sin(static_cast<float>(NowSec) * 3.4f);
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	const bool bKeepDarkStyle = Subsystem && Subsystem->GetActiveInteraction().bPlayedBackSide;
	const bool bResultDarkStyle = Subsystem && Subsystem->GetActiveInteraction().bChoseShiftFace;

	auto ApplyInteractiveButtonMotion = [Pulse](UButton* Btn, float HoverAlpha, bool bPressed, bool bDarkStyle)
	{
		if (!Btn)
		{
			return;
		}
		if (bPressed)
		{
			Btn->SetRenderTranslation(FVector2D(0.0, 3.0));
			Btn->SetRenderScale(FVector2D(0.98, 0.98));
			Btn->SetBackgroundColor(FLinearColor::White);
			return;
		}

		const float HoverEase = 1.0f - FMath::Pow(1.0f - FMath::Clamp(HoverAlpha, 0.0f, 1.0f), 2.2f);
		const float IdleWeight = 1.0f - HoverEase;
		const float Scale = FMath::Lerp(1.0f, 1.045f, HoverEase);
		const float LiftY = (-6.0f * HoverEase) + (-1.5f * Pulse * IdleWeight);
		Btn->SetRenderTranslation(FVector2D(0.0, LiftY));
		Btn->SetRenderScale(FVector2D(Scale, Scale));

		const FLinearColor PulseTarget = bDarkStyle
			? FLinearColor(1.36f, 1.18f, 1.14f, 1.0f)
			: FLinearColor(1.18f, 1.34f, 1.46f, 1.0f);
		const float SheenStrength = (Pulse * 0.16f * IdleWeight) + (0.08f * HoverEase);
		Btn->SetBackgroundColor(FMath::Lerp(FLinearColor::White, PulseTarget, SheenStrength));
	};

	ApplyInteractiveButtonMotion(Btn_KeepOption, KeepBubbleHoverAlpha, bLastKeepPressed, bKeepDarkStyle);
	ApplyInteractiveButtonMotion(Btn_ConfirmResult, ConfirmBtnHoverAlpha, bLastConfirmPressed, bResultDarkStyle);

	const float CueOpacity = FMath::Lerp(0.84f, 1.0f, Pulse);
	if (Border_KeepKeyChip && Border_KeepKeyChip->IsVisible())
	{
		Border_KeepKeyChip->SetRenderOpacity(FMath::Lerp(CueOpacity, 1.0f, KeepBubbleHoverAlpha));
	}
	if (Txt_ResultContinueHint && Txt_ResultContinueHint->IsVisible())
	{
		Txt_ResultContinueHint->SetRenderOpacity(FMath::Lerp(CueOpacity, 1.0f, ConfirmBtnHoverAlpha));
	}
}

void UShiftChoicePanelWidget::RebuildResultDeltaChips(
	const UShiftGameSubsystem* Subsystem,
	const FShiftReplyChoice& Chosen)
{
	if (!Box_ResultChips || !WidgetTree)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_ResultChips);

	const FMargin ChipPadding(8.0f, 2.0f, 8.0f, 2.0f);
	constexpr float ChipGap = 6.0f;

	int32 BuiltCount = 0;
	const FShiftStateAttribute& Delta = Chosen.ChoiceAttribute;

	if (Delta.KPI != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("KPI%+d"), Delta.KPI),
			Delta.KPI > 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++BuiltCount;
	}

	if (Delta.Energy != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			ShiftLoc::IsEN()
				? FString::Printf(TEXT("SAN %+d"), Delta.Energy)
				: FString::Printf(TEXT("精力%+d"), Delta.Energy),
			Delta.Energy > 0 ? ShiftPixelStyle::PillSky() : ShiftPixelStyle::PillOrange(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++BuiltCount;
	}

	if (Delta.Blame != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			ShiftLoc::IsEN()
				? FString::Printf(TEXT("BLAME %+d"), Delta.Blame)
				: FString::Printf(TEXT("黑锅%+d"), Delta.Blame),
			Delta.Blame < 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++BuiltCount;
	}

	if (Chosen.ColleagueId != EShiftColleagueId::None && Chosen.ColleagueBlameChange != 0)
	{
		const UShiftGameDataAsset* GameData = Subsystem ? Subsystem->GetGameData() : nullptr;
		FShiftColleagueDefinition ColDef;
		FString ColName;
		if (GameData && GameData->GetColleagueDefinition(Chosen.ColleagueId, ColDef) && !ColDef.ShortName.IsEmpty())
		{
			ColName = ColDef.ShortName.ToString();
		}
		else
		{
			ColName = ShiftPixelWidgetUtils::GetColleagueFallbackShortName(Chosen.ColleagueId);
			if (ColName.IsEmpty())
			{
				ColName = ShiftLoc::Str(TEXT("Peer"), TEXT("同事"));
			}
		}

		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			ShiftLoc::IsEN()
				? FString::Printf(TEXT("%s %+d"), *ColName, Chosen.ColleagueBlameChange)
				: FString::Printf(TEXT("%s锅%+d"), *ColName, Chosen.ColleagueBlameChange),
			ShiftPixelStyle::PillPurple(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++BuiltCount;
	}

	if (BuiltCount == 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			ShiftLoc::Str(TEXT("NO CHANGE"), TEXT("平稳无损")),
			ShiftPixelStyle::Dim(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
	}
}

void UShiftChoicePanelWidget::EnsureCausalBreakdownWidget()
{
	if (Border_CausalBreakdown || !WidgetTree || !Box_ResultChips)
	{
		return;
	}

	UPanelWidget* ChipsParent = Box_ResultChips->GetParent();
	if (!ChipsParent)
	{
		return;
	}

	Border_CausalBreakdown = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_CausalBreakdown"));
	Txt_CausalBreakdown = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_CausalBreakdown"));
	if (!Border_CausalBreakdown || !Txt_CausalBreakdown)
	{
		Border_CausalBreakdown = nullptr;
		Txt_CausalBreakdown = nullptr;
		return;
	}

	Txt_CausalBreakdown->SetAutoWrapText(true);
	Txt_CausalBreakdown->SetLineHeightPercentage(1.22f);
	Txt_CausalBreakdown->SetVisibility(ESlateVisibility::HitTestInvisible);
	Border_CausalBreakdown->SetContent(Txt_CausalBreakdown);
	Border_CausalBreakdown->SetVisibility(ESlateVisibility::Collapsed);

	const int32 ChipsIndex = ChipsParent->GetChildIndex(Box_ResultChips);
	UPanelSlot* AddedSlot = (ChipsIndex != INDEX_NONE)
		? ChipsParent->InsertChildAt(ChipsIndex + 1, Border_CausalBreakdown)
		: ChipsParent->AddChild(Border_CausalBreakdown);
	if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(AddedSlot))
	{
		VSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 6.0f));
		VSlot->SetHorizontalAlignment(HAlign_Fill);
		VSlot->SetVerticalAlignment(VAlign_Center);
	}
}

void UShiftChoicePanelWidget::RefreshCausalBreakdown(const UShiftGameSubsystem* Subsystem)
{
	EnsureCausalBreakdownWidget();
	if (!Border_CausalBreakdown || !Txt_CausalBreakdown)
	{
		return;
	}

	const TArray<FString> EmptyNotes;
	const TArray<FString>& CausalNotes = Subsystem ? Subsystem->GetLastResolvedCausalNotes() : EmptyNotes;
	if (CausalNotes.IsEmpty())
	{
		Border_CausalBreakdown->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	TArray<FString> CleanNotes;
	CleanNotes.Reserve(CausalNotes.Num());
	bool bHasDebuffPenalty = false;
	bool bHasPositiveBonus = false;
	for (const FString& RawNote : CausalNotes)
	{
		FString Clean = ShiftPixelWidgetUtils::SanitizePixelString(RawNote);
		Clean.TrimStartAndEndInline();
		if (Clean.IsEmpty())
		{
			continue;
		}

		// 新附加负面已在底部负面栏展示，避免重复
		if (Clean.StartsWith(TEXT("附加")) || Clean.StartsWith(TEXT("Added"), ESearchCase::IgnoreCase))
		{
			continue;
		}

		if (Clean.Contains(TEXT("怨念")) || Clean.Contains(TEXT("摆烂")) || Clean.Contains(TEXT("小报告")) ||
			Clean.Contains(TEXT("Grudge"), ESearchCase::IgnoreCase) ||
			Clean.Contains(TEXT("Slacking"), ESearchCase::IgnoreCase) ||
			Clean.Contains(TEXT("Snitch"), ESearchCase::IgnoreCase))
		{
			const bool bCleared = Clean.Contains(TEXT("化解")) ||
				Clean.Contains(TEXT("Cleared"), ESearchCase::IgnoreCase) ||
				Clean.Contains(TEXT("Resolved"), ESearchCase::IgnoreCase) ||
				Clean.Contains(TEXT("Defused"), ESearchCase::IgnoreCase) ||
				Clean.Contains(TEXT("Soothed"), ESearchCase::IgnoreCase);
			if (!bCleared)
			{
				bHasDebuffPenalty = true;
			}
			else
			{
				bHasPositiveBonus = true;
			}
		}
		if (Clean.Contains(TEXT("KPI溢出")) || Clean.Contains(TEXT("KPI Overflow"), ESearchCase::IgnoreCase) ||
			Clean.Contains(TEXT("抵消")) || Clean.Contains(TEXT("Offset"), ESearchCase::IgnoreCase) ||
			Clean.Contains(TEXT("免耗")) || Clean.Contains(TEXT("Free"), ESearchCase::IgnoreCase) ||
			Clean.Contains(TEXT("KPI+"), ESearchCase::IgnoreCase) || Clean.Contains(TEXT("精力+")) ||
			Clean.Contains(TEXT("SAN+"), ESearchCase::IgnoreCase))
		{
			bHasPositiveBonus = true;
		}

		// 压缩因果句式，避免符号跨行断裂
		if (Clean.StartsWith(TEXT("【")) || Clean.StartsWith(TEXT("[")))
		{
			const TCHAR* CloseDelim = Clean.StartsWith(TEXT("【")) ? TEXT("】") : TEXT("]");
			const int32 CloseIdx = Clean.Find(CloseDelim);
			if (CloseIdx > 1)
			{
				const FString Tag = Clean.Mid(1, CloseIdx - 1);
				FString Body = Clean.Mid(CloseIdx + 1);
				Body.RemoveFromStart(TEXT("："));
				Body.RemoveFromStart(TEXT(":"));
				Body.TrimStartAndEndInline();
				if (!ShiftLoc::IsEN())
				{
					Body.ReplaceInline(TEXT("耗精翻倍("), TEXT("精力 "));
					Body.ReplaceInline(TEXT("得KPI-1("), TEXT("KPI "));
					Body.ReplaceInline(TEXT("背锅加码("), TEXT("黑锅 "));
					Body.ReplaceInline(TEXT("->"), TEXT(" 变 "));
					Body.RemoveFromEnd(TEXT(")"));
					Body.ReplaceInline(TEXT("转化自身黑锅"), TEXT("消锅 "));
					Body.ReplaceInline(TEXT("结转明日KPI"), TEXT("明日KPI "));
					Clean = FString::Printf(TEXT("%s：%s"), *Tag, *Body);
				}
				else
				{
					Clean = FString::Printf(TEXT("%s: %s"), *Tag, *Body);
				}
			}
		}

		CleanNotes.Add(Clean);
	}

	if (CleanNotes.IsEmpty())
	{
		Border_CausalBreakdown->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FLinearColor StripBg = (bHasDebuffPenalty && !bHasPositiveBonus)
		? FLinearColor(ShiftPixelStyle::FromHex(TEXT("#3A0A19")).R, ShiftPixelStyle::FromHex(TEXT("#3A0A19")).G, ShiftPixelStyle::FromHex(TEXT("#3A0A19")).B, 0.94f)
		: (bHasPositiveBonus && !bHasDebuffPenalty
			? FLinearColor(ShiftPixelStyle::FromHex(TEXT("#0D2920")).R, ShiftPixelStyle::FromHex(TEXT("#0D2920")).G, ShiftPixelStyle::FromHex(TEXT("#0D2920")).B, 0.94f)
			: FLinearColor(ShiftPixelStyle::FromHex(TEXT("#12182C")).R, ShiftPixelStyle::FromHex(TEXT("#12182C")).G, ShiftPixelStyle::FromHex(TEXT("#12182C")).B, 0.94f));
	const FLinearColor StripOutline = (bHasDebuffPenalty && !bHasPositiveBonus)
		? ShiftPixelStyle::Red()
		: ShiftPixelStyle::BrassGold();

	FSlateBrush StripBrush;
	StripBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	StripBrush.TintColor = FSlateColor(StripBg);
	StripBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
	StripBrush.OutlineSettings.Color = FSlateColor(StripOutline);
	StripBrush.OutlineSettings.Width = 1.5f;
	StripBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	StripBrush.OutlineSettings.bUseBrushTransparency = false;

	Border_CausalBreakdown->SetBrush(StripBrush);
	Border_CausalBreakdown->SetBrushColor(FLinearColor::White);
	Border_CausalBreakdown->SetPadding(FMargin(10.0f, 6.0f, 10.0f, 6.0f));
	Border_CausalBreakdown->SetVisibility(ESlateVisibility::HitTestInvisible);

	const FString DisplayLine = FString::Join(CleanNotes, TEXT("\n"));
	Txt_CausalBreakdown->SetText(FText::FromString(DisplayLine));
	Txt_CausalBreakdown->SetColorAndOpacity(FSlateColor(
		(bHasPositiveBonus && !bHasDebuffPenalty) ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight()));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_CausalBreakdown,
		ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
		ShiftPixelStyle::FontSizeSM,
		FVector2D(1.0f, 1.0f));
}
