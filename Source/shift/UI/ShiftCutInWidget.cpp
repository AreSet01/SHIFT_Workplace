#include "UI/ShiftCutInWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftLocalization.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateColor.h"

namespace ShiftCutInAnimInternal
{
	struct FCutInFlavorState
	{
		bool bKeepBackfire = false;
		bool bKeepBigSuccess = false;
		bool bMismatchFullStamp = false;
		bool bMismatchSoftGrace = false;
		float ChargeAlpha = 0.0f;
	};

	static TMap<TWeakObjectPtr<const UShiftCutInWidget>, FCutInFlavorState> GCutInFlavorMap;

	static FCutInFlavorState& GetFlavorState(const UShiftCutInWidget* Widget)
	{
		for (auto It = GCutInFlavorMap.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
		return GCutInFlavorMap.FindOrAdd(Widget);
	}
}

void UShiftCutInWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Collapsed);
	ApplyStaticVisuals();
	StopImmediate();
}

void UShiftCutInWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	ApplyStaticVisuals();
}

void UShiftCutInWidget::PlayCue(const FShiftFeedbackCueData& CueData)
{
	switch (CueData.Cue)
	{
	case EShiftFeedbackCue::CardPlaySnap:
		// 若正在播放高潮印章或同事爆煲，不打断主演出；否则触发干脆的切题命中闪帧 + 轻快外圈集中线
		if ((ActiveCue == EShiftFeedbackCue::ConfrontationShift ||
			ActiveCue == EShiftFeedbackCue::KeepReplyCommit ||
			ActiveCue == EShiftFeedbackCue::ColleagueBoom) && ElapsedTime < TotalDuration)
		{
			return;
		}
		ActiveCue = EShiftFeedbackCue::CardPlaySnap;
		ElapsedTime = 0.0f;
		TotalDuration = 0.28f;
		bActiveDarkFlip = CueData.bIsDarkTarget;
		SetVisibility(ESlateVisibility::HitTestInvisible);
		if (Overlay_StampRoot) { Overlay_StampRoot->SetVisibility(ESlateVisibility::Collapsed); }
		SwapImpactLinesFrame(
			false,
			bActiveDarkFlip
				? FLinearColor(1.0f, 0.72f, 0.88f, 1.0f)
				: FLinearColor(0.70f, 1.15f, 1.28f, 1.0f));
		if (Border_ImpactFlash)
		{
			Border_ImpactFlash->SetVisibility(ESlateVisibility::HitTestInvisible);
			Border_ImpactFlash->SetBrushColor(bActiveDarkFlip ? ShiftPixelStyle::VioletHi() : ShiftPixelStyle::SkyLight());
			Border_ImpactFlash->SetRenderOpacity(0.28f);
		}
		if (Img_ImpactLines)
		{
			Img_ImpactLines->SetVisibility(ESlateVisibility::HitTestInvisible);
			Img_ImpactLines->SetRenderOpacity(0.46f);
			Img_ImpactLines->SetRenderScale(FVector2D(1.02, 1.02));
		}
		BP_OnCutInStarted(CueData.Cue, CueData.StampLabel);
		break;

	case EShiftFeedbackCue::KeepReplyCommit:
	{
		ShiftCutInAnimInternal::FCutInFlavorState& Flavor = ShiftCutInAnimInternal::GetFlavorState(this);
		Flavor.bKeepBackfire = CueData.bIsBackfire;
		Flavor.bKeepBigSuccess = (!CueData.bIsBackfire && CueData.bIsDarkTarget);

		ActiveCue = EShiftFeedbackCue::KeepReplyCommit;
		ElapsedTime = 0.0f;
		TotalDuration = Flavor.bKeepBackfire ? 0.72f : (Flavor.bKeepBigSuccess ? 1.02f : 0.86f);
		LinesFrameTimer = 0.0f;
		bShowingLinesFrameB = false;

		ApplyStaticVisuals();
		if (Txt_StampLabel)
		{
			const FString LabelClean = ShiftPixelWidgetUtils::SanitizePixelString(CueData.StampLabel.ToString());
			const FString DefaultLabel = Flavor.bKeepBackfire
				? ShiftLoc::Str(TEXT("BACKFIRED!"), TEXT("当场背锅！"))
				: ShiftLoc::Str(TEXT("NAILED IT!"), TEXT("稳健得分！"));
			Txt_StampLabel->SetText(FText::FromString(LabelClean.IsEmpty() ? DefaultLabel : LabelClean));

			FSlateFontInfo FontInfo = Txt_StampLabel->GetFont();
			FontInfo.Size = Flavor.bKeepBigSuccess ? 33.0f : 30.0f;
			FontInfo.OutlineSettings.OutlineSize = 3;
			FontInfo.OutlineSettings.OutlineColor = ShiftPixelStyle::BgDark();
			Txt_StampLabel->SetFont(FontInfo);
			Txt_StampLabel->SetColorAndOpacity(FSlateColor(
				Flavor.bKeepBackfire ? ShiftPixelStyle::Red() : ShiftPixelStyle::Green()));
		}
		if (Img_StampBurst)
		{
			const FVector2D BurstSize = Flavor.bKeepBigSuccess ? FVector2D(396.0f, 194.0f) : FVector2D(360.0f, 176.0f);
			const FLinearColor BurstTint = Flavor.bKeepBackfire
				? FLinearColor(0.95f, 0.66f, 0.72f, 1.0f)
				: FLinearColor(1.02f, 1.18f, 0.84f, 1.0f);
			ShiftPixelWidgetUtils::ApplyCrispImage(
				Img_StampBurst,
				ThemeAsset ? ThemeAsset->VFX_ShiftStampBurst.Get() : nullptr,
				BurstSize,
				BurstTint);
		}

		const FLinearColor LineTint = Flavor.bKeepBackfire
			? ShiftPixelStyle::Red()
			: FLinearColor(1.08f, 1.18f, 0.72f, 1.0f);
		SwapImpactLinesFrame(false, LineTint);

		SetVisibility(ESlateVisibility::HitTestInvisible);
		UpdateConfrontationShiftFrame(0.0f);
		BP_OnCutInStarted(CueData.Cue, CueData.StampLabel);
		break;
	}

	case EShiftFeedbackCue::ConfrontationShift:
	{
		ShiftCutInAnimInternal::FCutInFlavorState& Flavor = ShiftCutInAnimInternal::GetFlavorState(this);
		Flavor.bKeepBackfire = CueData.bIsBackfire;
		Flavor.bKeepBigSuccess = false;
		Flavor.bMismatchFullStamp = false;
		Flavor.bMismatchSoftGrace = false;
		Flavor.ChargeAlpha = FMath::Clamp(CueData.ChargeAlpha, 0.0f, 1.0f);

		ActiveCue = EShiftFeedbackCue::ConfrontationShift;
		ElapsedTime = 0.0f;
		TotalDuration = 0.88f + 0.12f * Flavor.ChargeAlpha;
		LinesFrameTimer = 0.0f;
		bShowingLinesFrameB = false;

		ApplyStaticVisuals();
		if (Txt_StampLabel)
		{
			const FString LabelClean = ShiftPixelWidgetUtils::SanitizePixelString(CueData.StampLabel.ToString());
			Txt_StampLabel->SetText(FText::FromString(LabelClean.IsEmpty() ? ShiftLoc::Str(TEXT("SHIFT FACE!"), TEXT("当场变脸！")) : LabelClean));
			FSlateFontInfo FontInfo = Txt_StampLabel->GetFont();
			FontInfo.Size = 30.0f + 6.0f * Flavor.ChargeAlpha;
			FontInfo.OutlineSettings.OutlineSize = 3;
			FontInfo.OutlineSettings.OutlineColor = ShiftPixelStyle::BgDark();
			Txt_StampLabel->SetFont(FontInfo);
			Txt_StampLabel->SetColorAndOpacity(FSlateColor(
				Flavor.ChargeAlpha > 0.65f ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::Red()));
		}
		if (Img_StampBurst)
		{
			const float BurstScale = 1.0f + 0.18f * Flavor.ChargeAlpha;
			ShiftPixelWidgetUtils::ApplyCrispImage(
				Img_StampBurst,
				ThemeAsset ? ThemeAsset->VFX_ShiftStampBurst.Get() : nullptr,
				FVector2D(360.0f * BurstScale, 176.0f * BurstScale),
				Flavor.ChargeAlpha > 0.65f ? FLinearColor(1.18f, 0.96f, 0.92f, 1.0f) : FLinearColor::White);
		}
		SwapImpactLinesFrame(false, FLinearColor::White);

		SetVisibility(ESlateVisibility::HitTestInvisible);
		UpdateConfrontationShiftFrame(0.0f);
		BP_OnCutInStarted(CueData.Cue, CueData.StampLabel);
		break;
	}

	case EShiftFeedbackCue::MismatchReject:
	{
		// 若正在播放高潮逆转印章或成功印章，不打断高潮演出
		if ((ActiveCue == EShiftFeedbackCue::ConfrontationShift || ActiveCue == EShiftFeedbackCue::KeepReplyCommit) &&
			ElapsedTime < TotalDuration)
		{
			return;
		}
		ShiftCutInAnimInternal::FCutInFlavorState& Flavor = ShiftCutInAnimInternal::GetFlavorState(this);
		Flavor.bKeepBackfire = false;
		Flavor.bKeepBigSuccess = false;
		Flavor.bMismatchFullStamp = CueData.bIsBackfire || CueData.bIsDarkTarget;
		Flavor.bMismatchSoftGrace = (!CueData.bIsBackfire && CueData.bIsDarkTarget);
		Flavor.ChargeAlpha = 0.0f;

		ActiveCue = EShiftFeedbackCue::MismatchReject;
		ElapsedTime = 0.0f;
		SetVisibility(ESlateVisibility::HitTestInvisible);

		if (Flavor.bMismatchFullStamp)
		{
			// [V4.2 / V5] 正式不切题：深红「答非所问！」爆发印章；周一/首错软容错：暖琥珀金「答非所问！」无损退牌印章
			TotalDuration = Flavor.bMismatchSoftGrace ? 0.66f : 0.70f;
			LinesFrameTimer = 0.0f;
			bShowingLinesFrameB = false;

			ApplyStaticVisuals();
			if (Txt_StampLabel)
			{
				const FString LabelClean = ShiftPixelWidgetUtils::SanitizePixelString(CueData.StampLabel.ToString());
				Txt_StampLabel->SetText(FText::FromString(LabelClean.IsEmpty() ? ShiftLoc::Str(TEXT("OFF-TOPIC!"), TEXT("答非所问！")) : LabelClean));
				FSlateFontInfo FontInfo = Txt_StampLabel->GetFont();
				FontInfo.Size = Flavor.bMismatchSoftGrace ? 30.0f : 32.0f;
				FontInfo.OutlineSettings.OutlineSize = 3;
				FontInfo.OutlineSettings.OutlineColor = ShiftPixelStyle::BgDark();
				Txt_StampLabel->SetFont(FontInfo);
				Txt_StampLabel->SetColorAndOpacity(FSlateColor(
					Flavor.bMismatchSoftGrace ? ShiftPixelStyle::PureWhite() : ShiftPixelStyle::BrassHighlight()));
			}
			if (Img_StampBurst)
			{
				ShiftPixelWidgetUtils::ApplyCrispImage(
					Img_StampBurst,
					ThemeAsset ? ThemeAsset->VFX_ShiftStampBurst.Get() : nullptr,
					Flavor.bMismatchSoftGrace ? FVector2D(352.0f, 172.0f) : FVector2D(376.0f, 184.0f),
					Flavor.bMismatchSoftGrace
						? FLinearColor(0.96f, 0.72f, 0.24f, 1.0f)
						: FLinearColor(0.92f, 0.24f, 0.32f, 1.0f));
			}
			SwapImpactLinesFrame(false, Flavor.bMismatchSoftGrace ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::Red());
			UpdateConfrontationShiftFrame(0.0f);
		}
		else
		{
			// 轻拦截（如目标同事已离场）：短红闪提示，不砸大印章
			TotalDuration = 0.22f;
			if (Overlay_StampRoot) { Overlay_StampRoot->SetVisibility(ESlateVisibility::Collapsed); }
			if (Img_ImpactLines)   { Img_ImpactLines->SetVisibility(ESlateVisibility::Collapsed); }
			UpdateMismatchFlashFrame(0.0f);
		}
		BP_OnCutInStarted(CueData.Cue, CueData.StampLabel);
		break;
	}

	case EShiftFeedbackCue::ColleagueBoom:
		ActiveCue = EShiftFeedbackCue::ColleagueBoom;
		ElapsedTime = 0.0f;
		TotalDuration = 0.42f;
		LinesFrameTimer = 0.0f;
		bShowingLinesFrameB = false;
		SetVisibility(ESlateVisibility::HitTestInvisible);
		if (Overlay_StampRoot) { Overlay_StampRoot->SetVisibility(ESlateVisibility::Collapsed); }
		SwapImpactLinesFrame(false, ShiftPixelStyle::Red());
		UpdateColleagueBoomFrame(0.0f);
		BP_OnCutInStarted(CueData.Cue, CueData.StampLabel);
		break;

	case EShiftFeedbackCue::GlobalFaceFlip:
		if (ActiveCue == EShiftFeedbackCue::ConfrontationShift ||
			ActiveCue == EShiftFeedbackCue::KeepReplyCommit ||
			ActiveCue == EShiftFeedbackCue::ColleagueBoom)
		{
			return;
		}
		ActiveCue = EShiftFeedbackCue::GlobalFaceFlip;
		ElapsedTime = 0.0f;
		TotalDuration = 0.16f;
		bActiveDarkFlip = CueData.bIsDarkTarget;
		SetVisibility(ESlateVisibility::HitTestInvisible);
		if (Overlay_StampRoot) { Overlay_StampRoot->SetVisibility(ESlateVisibility::Collapsed); }
		if (Img_ImpactLines)   { Img_ImpactLines->SetVisibility(ESlateVisibility::Collapsed); }
		UpdateGlobalFlipFlashFrame(0.0f);
		BP_OnCutInStarted(CueData.Cue, CueData.StampLabel);
		break;

	default:
		break;
	}
}

void UShiftCutInWidget::StopImmediate()
{
	ActiveCue = EShiftFeedbackCue::None;
	ElapsedTime = 0.0f;
	TotalDuration = 0.0f;

	if (Border_ImpactFlash)
	{
		Border_ImpactFlash->SetVisibility(ESlateVisibility::Collapsed);
		Border_ImpactFlash->SetRenderOpacity(0.0f);
	}
	if (Img_ImpactLines)
	{
		Img_ImpactLines->SetVisibility(ESlateVisibility::Collapsed);
		Img_ImpactLines->SetRenderOpacity(0.0f);
	}
	if (Overlay_StampRoot)
	{
		Overlay_StampRoot->SetVisibility(ESlateVisibility::Collapsed);
		Overlay_StampRoot->SetRenderOpacity(0.0f);
		Overlay_StampRoot->SetRenderScale(FVector2D(1.0, 1.0));
		Overlay_StampRoot->SetRenderTranslation(FVector2D::ZeroVector);
		Overlay_StampRoot->SetRenderTransformAngle(0.0f);
	}

	SetVisibility(ESlateVisibility::Collapsed);
}

void UShiftCutInWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (ActiveCue == EShiftFeedbackCue::None || TotalDuration <= 0.0f)
	{
		return;
	}

	ElapsedTime += InDeltaTime;
	if (ElapsedTime >= TotalDuration)
	{
		StopImmediate();
		return;
	}

	switch (ActiveCue)
	{
	case EShiftFeedbackCue::CardPlaySnap:
	{
		const float Alpha = FMath::Clamp(1.0f - ElapsedTime / FMath::Max(0.01f, TotalDuration), 0.0f, 1.0f);
		if (Border_ImpactFlash)
		{
			Border_ImpactFlash->SetVisibility(ESlateVisibility::HitTestInvisible);
			Border_ImpactFlash->SetBrushColor(bActiveDarkFlip ? ShiftPixelStyle::VioletHi() : ShiftPixelStyle::SkyLight());
			Border_ImpactFlash->SetRenderOpacity(0.28f * Alpha * Alpha);
		}
		if (Img_ImpactLines)
		{
			Img_ImpactLines->SetVisibility(ESlateVisibility::HitTestInvisible);
			Img_ImpactLines->SetRenderOpacity(0.46f * Alpha);
			const float Scale = FMath::Lerp(1.04f, 1.0f, 1.0f - Alpha);
			Img_ImpactLines->SetRenderScale(FVector2D(Scale, Scale));
		}
		break;
	}

	case EShiftFeedbackCue::KeepReplyCommit:
	{
		const ShiftCutInAnimInternal::FCutInFlavorState& Flavor = ShiftCutInAnimInternal::GetFlavorState(this);
		LinesFrameTimer += InDeltaTime;
		if (LinesFrameTimer >= 0.044f)
		{
			LinesFrameTimer -= 0.044f;
			bShowingLinesFrameB = !bShowingLinesFrameB;
			const FLinearColor LineTint = Flavor.bKeepBackfire
				? ShiftPixelStyle::Red()
				: (bShowingLinesFrameB
					? FLinearColor(0.86f, 1.28f, 0.90f, 1.0f)
					: FLinearColor(1.08f, 1.18f, 0.72f, 1.0f));
			SwapImpactLinesFrame(bShowingLinesFrameB, LineTint);
		}
		UpdateConfrontationShiftFrame(ElapsedTime);
		break;
	}

	case EShiftFeedbackCue::ConfrontationShift:
		LinesFrameTimer += InDeltaTime;
		if (LinesFrameTimer >= 0.042f)
		{
			LinesFrameTimer -= 0.042f;
			bShowingLinesFrameB = !bShowingLinesFrameB;
			SwapImpactLinesFrame(bShowingLinesFrameB, FLinearColor::White);
		}
		UpdateConfrontationShiftFrame(ElapsedTime);
		break;

	case EShiftFeedbackCue::MismatchReject:
	{
		const ShiftCutInAnimInternal::FCutInFlavorState& Flavor = ShiftCutInAnimInternal::GetFlavorState(this);
		if (Flavor.bMismatchFullStamp)
		{
			LinesFrameTimer += InDeltaTime;
			if (LinesFrameTimer >= 0.044f)
			{
				LinesFrameTimer -= 0.044f;
				bShowingLinesFrameB = !bShowingLinesFrameB;
				SwapImpactLinesFrame(bShowingLinesFrameB, Flavor.bMismatchSoftGrace ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::Red());
			}
			UpdateConfrontationShiftFrame(ElapsedTime);
		}
		else
		{
			UpdateMismatchFlashFrame(ElapsedTime);
		}
		break;
	}

	case EShiftFeedbackCue::ColleagueBoom:
		LinesFrameTimer += InDeltaTime;
		if (LinesFrameTimer >= 0.045f)
		{
			LinesFrameTimer -= 0.045f;
			bShowingLinesFrameB = !bShowingLinesFrameB;
			SwapImpactLinesFrame(bShowingLinesFrameB, ShiftPixelStyle::Red());
		}
		UpdateColleagueBoomFrame(ElapsedTime);
		break;

	case EShiftFeedbackCue::GlobalFaceFlip:
		UpdateGlobalFlipFlashFrame(ElapsedTime);
		break;

	default:
		StopImmediate();
		break;
	}
}

void UShiftCutInWidget::ApplyStaticVisuals()
{
	if (Border_ImpactFlash)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_ImpactFlash,
			nullptr,
			FMargin(0.0f),
			FLinearColor::White);
	}

	if (Overlay_StampRoot)
	{
		Overlay_StampRoot->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	}
	if (Img_ImpactLines)
	{
		Img_ImpactLines->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	}

	if (Txt_StampLabel)
	{
		const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_StampLabel,
			FontAsset,
			30.0f,
			FVector2D(3.0f, 3.0f),
			FLinearColor(0.04f, 0.05f, 0.10f, 0.96f));
		FSlateFontInfo FontInfo = Txt_StampLabel->GetFont();
		FontInfo.OutlineSettings.OutlineSize = 3;
		FontInfo.OutlineSettings.OutlineColor = ShiftPixelStyle::BgDark();
		Txt_StampLabel->SetFont(FontInfo);
		Txt_StampLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Red()));
		Txt_StampLabel->SetJustification(ETextJustify::Center);
	}
}

void UShiftCutInWidget::UpdateConfrontationShiftFrame(float T)
{
	const bool bIsKeepCommit = (ActiveCue == EShiftFeedbackCue::KeepReplyCommit);
	const bool bIsMismatchStamp = (ActiveCue == EShiftFeedbackCue::MismatchReject);
	const ShiftCutInAnimInternal::FCutInFlavorState& Flavor = ShiftCutInAnimInternal::GetFlavorState(this);
	const bool bKeepSuccess = bIsKeepCommit && !Flavor.bKeepBackfire;
	const bool bKeepBackfire = (bIsKeepCommit && Flavor.bKeepBackfire) || bIsMismatchStamp;
	const float EffectiveDuration = FMath::Max(0.40f, TotalDuration);
	const float ExitDuration = 0.16f;
	const float ExitStart = EffectiveDuration - ExitDuration;

	// 第 1 拍 (0.00 ~ 0.13s)：高对比白/暖金闪 -> 翠绿暖金(成功) 或 暖琥珀(无损退牌) 或 绯红(逆转/踩坑/正式不切题)闪帧余晖
	if (Border_ImpactFlash)
	{
		const bool bSoftGraceAmber = bIsMismatchStamp && Flavor.bMismatchSoftGrace;
		if (T < 0.036f)
		{
			Border_ImpactFlash->SetVisibility(ESlateVisibility::HitTestInvisible);
			Border_ImpactFlash->SetBrushColor(bSoftGraceAmber
				? ShiftPixelStyle::BrassGold()
				: (bIsMismatchStamp ? ShiftPixelStyle::Red() : (bKeepSuccess ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PureWhite())));
			Border_ImpactFlash->SetRenderOpacity(bSoftGraceAmber ? 0.36f : (bIsMismatchStamp ? 0.50f : (bKeepSuccess ? 0.56f : 0.68f)));
		}
		else if (T < 0.135f)
		{
			const float Alpha = 1.0f - (T - 0.036f) / 0.099f;
			Border_ImpactFlash->SetVisibility(ESlateVisibility::HitTestInvisible);
			Border_ImpactFlash->SetBrushColor(bSoftGraceAmber
				? ShiftPixelStyle::Orange()
				: (bKeepSuccess ? ShiftPixelStyle::Lime() : ShiftPixelStyle::Red()));
			Border_ImpactFlash->SetRenderOpacity((bSoftGraceAmber ? 0.30f : (bIsMismatchStamp ? 0.46f : (bKeepSuccess ? 0.38f : 0.44f))) * FMath::Clamp(Alpha, 0.0f, 1.0f));
		}
		else
		{
			Border_ImpactFlash->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 外圈像素集中线 (0.015 ~ EffectiveDuration)：双帧高速脉动 + 尾段流畅淡出
	if (Img_ImpactLines)
	{
		if (T < 0.015f)
		{
			Img_ImpactLines->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Img_ImpactLines->SetVisibility(ESlateVisibility::HitTestInvisible);
			const float BaseLineOpacity = bIsMismatchStamp ? 0.84f : (bKeepBackfire ? 0.62f : (bKeepSuccess ? 0.88f : 0.94f));
			float LineOpacity = BaseLineOpacity;
			if (T > ExitStart)
			{
				LineOpacity = BaseLineOpacity * FMath::Clamp(1.0f - (T - ExitStart) / ExitDuration, 0.0f, 1.0f);
			}
			const float PulseScale = bShowingLinesFrameB ? 1.032f : 1.0f;
			Img_ImpactLines->SetRenderOpacity(LineOpacity);
			Img_ImpactLines->SetRenderScale(FVector2D(PulseScale, PulseScale));
		}
	}

	// 第 2~3 拍 (0.02 ~ EffectiveDuration)：锯齿漫画爆发印章猛砸 -> 弹性回震 -> 饱满定格 -> 利落斩收
	if (Overlay_StampRoot)
	{
		if (T < 0.02f)
		{
			Overlay_StampRoot->SetVisibility(ESlateVisibility::Collapsed);
			return;
		}

		Overlay_StampRoot->SetVisibility(ESlateVisibility::HitTestInvisible);

		const float RestAngle = bKeepSuccess ? 3.5f : (bKeepBackfire ? -2.0f : -4.0f);
		const float EntryAngle = bKeepSuccess ? 8.5f : -8.0f;
		float ScaleX = 1.0f;
		float ScaleY = 1.0f;
		float AngleDeg = RestAngle;
		float Opacity = 1.0f;
		FVector2D JitterOffset = FVector2D::ZeroVector;

		if (T < 0.095f)
		{
			// 75ms 爆发猛砸（2.35x -> 0.89x）
			const float P = FMath::Clamp((T - 0.02f) / 0.075f, 0.0f, 1.0f);
			const float Ease = P * P;
			const float S = FMath::Lerp(2.30f, 0.89f, Ease);
			ScaleX = S;
			ScaleY = S;
			AngleDeg = FMath::Lerp(EntryAngle, RestAngle * 0.85f, Ease);
			Opacity = FMath::Clamp(P * 2.4f, 0.0f, 1.0f);
		}
		else if (T < 0.160f)
		{
			// 65ms 砸中弹性回弹（0.89x -> 1.09x -> 1.00x）
			const float P = FMath::Clamp((T - 0.095f) / 0.065f, 0.0f, 1.0f);
			const float Peak = bKeepSuccess ? 1.10f : 1.06f;
			const float S = (P < 0.55f)
				? FMath::Lerp(0.89f, Peak, P / 0.55f)
				: FMath::Lerp(Peak, 1.00f, (P - 0.55f) / 0.45f);
			ScaleX = S;
			ScaleY = S;
			AngleDeg = RestAngle;
		}
		else if (T < ExitStart)
		{
			// 饱满定格阅读期（持续蓄力微膨 1.00 -> 1.08，让玩家看清每一句高光印章）
			const float HoldDur = FMath::Max(0.05f, ExitStart - 0.160f);
			const float P = FMath::Clamp((T - 0.160f) / HoldDur, 0.0f, 1.0f);
			const float S = FMath::Lerp(1.00f, 1.08f, P);
			ScaleX = S;
			ScaleY = S;
			AngleDeg = RestAngle;
		}
		else
		{
			// 160ms 利落压扁斩收退场
			const float P = FMath::Clamp((T - ExitStart) / ExitDuration, 0.0f, 1.0f);
			const float Ease = P * P;
			ScaleX = FMath::Lerp(1.08f, 1.26f, Ease);
			ScaleY = FMath::Lerp(1.08f, 0.02f, Ease);
			Opacity = 1.0f - Ease;
			AngleDeg = FMath::Lerp(RestAngle, RestAngle * 0.35f, Ease);
		}

		// 砸屏后 170ms 内高频阻尼震颤，强化钢印拍桌 / 喜庆欢呼力度
		if (T >= 0.090f && T < 0.260f)
		{
			const float Decay = 1.0f - (T - 0.090f) / 0.170f;
			const float Phase = (T - 0.090f) * 90.0f;
			if (bKeepBackfire)
			{
				JitterOffset = FVector2D(FMath::Sin(Phase * 1.15f) * 11.0f * Decay, 0.0f);
			}
			else
			{
				JitterOffset = FVector2D(
					FMath::Sin(Phase) * (bKeepSuccess ? 6.5f : 9.0f) * Decay,
					FMath::Cos(Phase * 1.3f) * (bKeepSuccess ? 6.5f : 5.0f) * Decay);
			}
		}

		Overlay_StampRoot->SetRenderScale(FVector2D(ScaleX, ScaleY));
		Overlay_StampRoot->SetRenderTransformAngle(AngleDeg);
		Overlay_StampRoot->SetRenderTranslation(JitterOffset);
		Overlay_StampRoot->SetRenderOpacity(Opacity);
	}
}

void UShiftCutInWidget::UpdateMismatchFlashFrame(float T)
{
	if (!Border_ImpactFlash)
	{
		return;
	}
	const float Alpha = FMath::Clamp(1.0f - T / FMath::Max(0.01f, TotalDuration), 0.0f, 1.0f);
	Border_ImpactFlash->SetVisibility(ESlateVisibility::HitTestInvisible);
	Border_ImpactFlash->SetBrushColor(ShiftPixelStyle::Red());
	Border_ImpactFlash->SetRenderOpacity(0.24f * Alpha * Alpha);
}

void UShiftCutInWidget::UpdateColleagueBoomFrame(float T)
{
	if (Border_ImpactFlash)
	{
		// 双脉冲危机红闪
		const float Pulse = (T < 0.14f)
			? (1.0f - T / 0.14f) * 0.42f
			: ((T < 0.28f) ? (1.0f - (T - 0.14f) / 0.14f) * 0.30f : 0.0f);
		Border_ImpactFlash->SetVisibility(Pulse > 0.01f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		Border_ImpactFlash->SetBrushColor(ShiftPixelStyle::Red());
		Border_ImpactFlash->SetRenderOpacity(Pulse);
	}

	if (Img_ImpactLines)
	{
		const float Alpha = FMath::Clamp(1.0f - T / FMath::Max(0.01f, TotalDuration), 0.0f, 1.0f);
		Img_ImpactLines->SetVisibility(ESlateVisibility::HitTestInvisible);
		Img_ImpactLines->SetRenderOpacity(0.82f * Alpha);
		const float Scale = bShowingLinesFrameB ? 1.03f : 1.0f;
		Img_ImpactLines->SetRenderScale(FVector2D(Scale, Scale));
	}
}

void UShiftCutInWidget::UpdateGlobalFlipFlashFrame(float T)
{
	if (!Border_ImpactFlash)
	{
		return;
	}
	const float Alpha = FMath::Clamp(1.0f - T / FMath::Max(0.01f, TotalDuration), 0.0f, 1.0f);
	Border_ImpactFlash->SetVisibility(ESlateVisibility::HitTestInvisible);
	Border_ImpactFlash->SetBrushColor(bActiveDarkFlip ? ShiftPixelStyle::Red() : ShiftPixelStyle::SkyLight());
	Border_ImpactFlash->SetRenderOpacity(0.14f * Alpha);
}

void UShiftCutInWidget::SwapImpactLinesFrame(bool bUseFrameB, const FLinearColor& Tint)
{
	if (!Img_ImpactLines)
	{
		return;
	}
	UTexture2D* Tex = ThemeAsset
		? (bUseFrameB
			? (ThemeAsset->VFX_ImpactLines_B ? ThemeAsset->VFX_ImpactLines_B.Get() : ThemeAsset->VFX_ImpactLines_A.Get())
			: ThemeAsset->VFX_ImpactLines_A.Get())
		: nullptr;
	if (!Tex)
	{
		Img_ImpactLines->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	Img_ImpactLines->SetBrushFromTexture(Tex, false);
	Img_ImpactLines->SetColorAndOpacity(Tint);
}

namespace ShiftCutInInternal
{
	template<typename TWidget>
	static TWidget* FindOrConstructWidget(UWidgetTree* TargetTree, const TCHAR* WidgetName)
	{
		if (UWidget* Existing = TargetTree->FindWidget(FName(WidgetName)))
		{
			if (TWidget* Typed = Cast<TWidget>(Existing))
			{
				Typed->bIsVariable = true;
				return Typed;
			}
			TargetTree->RemoveWidget(Existing);
		}
		TWidget* Created = TargetTree->ConstructWidget<TWidget>(TWidget::StaticClass(), FName(WidgetName));
		if (Created)
		{
			Created->bIsVariable = true;
		}
		return Created;
	}
}

bool UShiftCutInWidget::BuildCutInWidgetTree(UWidgetTree* TargetTree, UTexture2D* StampBurstTex, UTexture2D* ImpactLinesTex)
{
	if (!TargetTree)
	{
		return false;
	}

	auto StretchCanvasSlot = [](UCanvasPanelSlot* CanvasSlot, int32 ZOrder)
	{
		if (!CanvasSlot) { return; }
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CanvasSlot->SetOffsets(FMargin(0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0, 0.0));
		CanvasSlot->SetAutoSize(false);
		CanvasSlot->SetZOrder(ZOrder);
	};

	UCanvasPanel* RootCanvas = ShiftCutInInternal::FindOrConstructWidget<UCanvasPanel>(TargetTree, TEXT("Canvas_CutInRoot"));
	if (!RootCanvas)
	{
		return false;
	}
	RootCanvas->ClearChildren();
	RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	TargetTree->RootWidget = RootCanvas;

	UBorder* FlashBorder = ShiftCutInInternal::FindOrConstructWidget<UBorder>(TargetTree, TEXT("Border_ImpactFlash"));
	if (FlashBorder)
	{
		FlashBorder->SetVisibility(ESlateVisibility::Collapsed);
		StretchCanvasSlot(RootCanvas->AddChildToCanvas(FlashBorder), 0);
	}

	UImage* LinesImage = ShiftCutInInternal::FindOrConstructWidget<UImage>(TargetTree, TEXT("Img_ImpactLines"));
	if (LinesImage)
	{
		LinesImage->SetVisibility(ESlateVisibility::Collapsed);
		if (ImpactLinesTex)
		{
			LinesImage->SetBrushFromTexture(ImpactLinesTex, false);
		}
		StretchCanvasSlot(RootCanvas->AddChildToCanvas(LinesImage), 1);
	}

	UOverlay* StampOverlay = ShiftCutInInternal::FindOrConstructWidget<UOverlay>(TargetTree, TEXT("Overlay_StampRoot"));
	if (StampOverlay)
	{
		StampOverlay->ClearChildren();
		StampOverlay->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* StampSlot = RootCanvas->AddChildToCanvas(StampOverlay))
		{
			StampSlot->SetAnchors(FAnchors(0.5f, 0.36f, 0.5f, 0.36f));
			StampSlot->SetAlignment(FVector2D(0.5, 0.5));
			StampSlot->SetAutoSize(true);
			StampSlot->SetPosition(FVector2D::ZeroVector);
			StampSlot->SetZOrder(2);
		}

		UImage* BurstImage = ShiftCutInInternal::FindOrConstructWidget<UImage>(TargetTree, TEXT("Img_StampBurst"));
		if (BurstImage)
		{
			if (StampBurstTex)
			{
				BurstImage->SetBrushFromTexture(StampBurstTex, false);
			}
			BurstImage->SetDesiredSizeOverride(FVector2D(360.0, 176.0));
			if (UOverlaySlot* BurstSlot = StampOverlay->AddChildToOverlay(BurstImage))
			{
				BurstSlot->SetHorizontalAlignment(HAlign_Fill);
				BurstSlot->SetVerticalAlignment(VAlign_Fill);
			}
		}

		UTextBlock* StampText = ShiftCutInInternal::FindOrConstructWidget<UTextBlock>(TargetTree, TEXT("Txt_StampLabel"));
		if (StampText)
		{
			StampText->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SHIFT FACE!"), TEXT("当场变脸！"))));
			StampText->SetJustification(ETextJustify::Center);
			if (UOverlaySlot* TxtSlot = StampOverlay->AddChildToOverlay(StampText))
			{
				TxtSlot->SetHorizontalAlignment(HAlign_Center);
				TxtSlot->SetVerticalAlignment(VAlign_Center);
				TxtSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
			}
		}
	}

	return true;
}

bool UShiftCutInWidget::MountCutInOnMainCanvas(UWidgetTree* MainWidgetTree, TSubclassOf<UShiftCutInWidget> CutInClass)
{
	if (!MainWidgetTree || !CutInClass)
	{
		return false;
	}

	UCanvasPanel* RootCanvas = Cast<UCanvasPanel>(MainWidgetTree->RootWidget);
	if (!RootCanvas)
	{
		return false;
	}

	UShiftCutInWidget* PanelCutIn = Cast<UShiftCutInWidget>(MainWidgetTree->FindWidget(FName(TEXT("Panel_CutIn"))));
	if (PanelCutIn)
	{
		if (PanelCutIn->GetClass() != CutInClass.Get())
		{
			PanelCutIn->RemoveFromParent();
			MainWidgetTree->RemoveWidget(PanelCutIn);
			PanelCutIn = nullptr;
		}
		else if (PanelCutIn->GetParent())
		{
			PanelCutIn->RemoveFromParent();
		}
	}

	if (!PanelCutIn)
	{
		PanelCutIn = MainWidgetTree->ConstructWidget<UShiftCutInWidget>(CutInClass, FName(TEXT("Panel_CutIn")));
	}
	if (!PanelCutIn)
	{
		return false;
	}

	PanelCutIn->bIsVariable = true;
	PanelCutIn->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* CutInSlot = RootCanvas->AddChildToCanvas(PanelCutIn))
	{
		CutInSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CutInSlot->SetOffsets(FMargin(0.0f));
		CutInSlot->SetAlignment(FVector2D(0.0, 0.0));
		CutInSlot->SetAutoSize(false);
		CutInSlot->SetZOrder(40);
	}
	return true;
}
