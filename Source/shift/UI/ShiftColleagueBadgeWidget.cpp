#include "UI/ShiftColleagueBadgeWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

void UShiftColleagueBadgeWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	ApplyTypography();
	if (Border_StatusTag)
	{
		Border_StatusTag->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Border_StatusTag->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftColleagueBadgeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	bool bDirty = false;
	if (BlamePopRemaining > 0.0f)
	{
		BlamePopRemaining = FMath::Max(0.0f, BlamePopRemaining - InDeltaTime);
		bDirty = true;
	}
	if (BlameHighlightRemaining > 0.0f)
	{
		const float Prev = BlameHighlightRemaining;
		BlameHighlightRemaining = FMath::Max(0.0f, BlameHighlightRemaining - InDeltaTime);
		bDirty = true;
		// 高亮结束瞬间刷新回常规底板样式
		if (Prev > 0.0f && BlameHighlightRemaining <= 0.0f)
		{
			if (UGameInstance* GI = GetGameInstance())
			{
				if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
				{
					RefreshBadge(Subsystem, bLastTargeted);
					return;
				}
			}
		}
	}
	if (bLastHasActiveDebuff && Border_StatusTag && Border_StatusTag->IsVisible())
	{
		bDirty = true;
	}

	// [V4 B方案] 选卡聚光期间平滑隐现闲置铭牌（有锅/被瞄准/发话/巡视时立刻恢复全亮）
	const float TargetVisAlpha = ComputeDesiredBadgeOpacity();
	if (!FMath::IsNearlyEqual(CurrentSpotlightVisAlpha, TargetVisAlpha, 0.005f))
	{
		const float InterpSpeed = (TargetVisAlpha > CurrentSpotlightVisAlpha) ? 14.0f : 9.0f;
		CurrentSpotlightVisAlpha = FMath::FInterpTo(CurrentSpotlightVisAlpha, TargetVisAlpha, InDeltaTime, InterpSpeed);
		if (FMath::Abs(CurrentSpotlightVisAlpha - TargetVisAlpha) < 0.008f)
		{
			CurrentSpotlightVisAlpha = TargetVisAlpha;
		}
		SetRenderOpacity(CurrentSpotlightVisAlpha);
	}

	if (bDirty)
	{
		UpdateBlamePopTransform();
	}
}

void UShiftColleagueBadgeWidget::SetSpotlightContext(bool bInSpotlightActive, bool bInIsCurrentSpeaker)
{
	bSpotlightFocusActive = bInSpotlightActive;
	bIsCurrentSpeaker = bInIsCurrentSpeaker;
}

float UShiftColleagueBadgeWidget::ComputeDesiredBadgeOpacity() const
{
	if (bLastIsGone)
	{
		// 已离场同事在聚光态下默认隐藏，巡视或瞄准时轻量显现
		return (bSpotlightFocusActive && !bLastTargeted) ? 0.0f : 0.40f;
	}

	if (!bSpotlightFocusActive)
	{
		return 1.0f;
	}

	const bool bHasActiveInfo =
		bLastTargeted ||
		bIsCurrentSpeaker ||
		bLastHasActiveDebuff ||
		(LastCurrentBlame > 0) ||
		(BlameHighlightRemaining > 0.0f) ||
		(BlamePopRemaining > 0.0f);

	return bHasActiveInfo ? 1.0f : 0.0f;
}

void UShiftColleagueBadgeWidget::TriggerBlamePop()
{
	BlamePopRemaining = FMath::Max(BlamePopDuration, 0.52f);
	BlameHighlightRemaining = FMath::Max(BlameHighlightDuration, 3.6f);
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	if (UGameInstance* GI = GetGameInstance())
	{
		if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			RefreshBadge(Subsystem, bLastTargeted);
		}
	}
	UpdateBlamePopTransform();
}

void UShiftColleagueBadgeWidget::InitBadge(EShiftColleagueId InColleagueId, const UShiftUIThemeDataAsset* InTheme)
{
	ColleagueId = InColleagueId;
	ThemeAsset = InTheme;

	ApplyTypography();
	if (Border_BadgeBg)
	{
		UTexture2D* NormalTex = ThemeAsset ? ThemeAsset->UI_BadgeNormal.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_BadgeBg,
			NormalTex,
			ShiftSliceMargins::Badge,
			ShiftPixelStyle::SlotDarkBg(),
			FLinearColor::White,
			1.0f);
		Border_BadgeBg->SetPadding(NormalTex
			? FMargin(8.0f, 5.0f, 10.0f, 5.0f)
			: FMargin(8.0f, 5.0f, 8.0f, 5.0f));
		if (UOverlaySlot* BgOverlaySlot = Cast<UOverlaySlot>(Border_BadgeBg->Slot))
		{
			// 顶部预留 32px 给上方状态胶囊独立展示，杜绝「满锅危!/怨念」压住桌牌与姓名
			BgOverlaySlot->SetPadding(FMargin(0.0f, 32.0f, 0.0f, 0.0f));
			BgOverlaySlot->SetHorizontalAlignment(HAlign_Center);
			BgOverlaySlot->SetVerticalAlignment(VAlign_Bottom);
		}
	}
	if (Border_StatusTag)
	{
		if (UOverlaySlot* TagOverlaySlot = Cast<UOverlaySlot>(Border_StatusTag->Slot))
		{
			TagOverlaySlot->SetHorizontalAlignment(HAlign_Center);
			TagOverlaySlot->SetVerticalAlignment(VAlign_Top);
			TagOverlaySlot->SetPadding(FMargin(0.0f));
		}
		Border_StatusTag->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftColleagueBadgeWidget::RefreshBadge(const UShiftGameSubsystem* Subsystem, bool bInIsTargeted)
{
	if (!Subsystem)
	{
		return;
	}

	ApplyTypography();

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	FShiftColleagueDefinition ColDef;
	const bool bHasDef = GameData && GameData->GetColleagueDefinition(ColleagueId, ColDef);
	const FString ShortName = (bHasDef && !ColDef.ShortName.IsEmpty())
		? ShiftPixelWidgetUtils::SanitizePixelString(ColDef.ShortName.ToString())
		: ShiftPixelWidgetUtils::GetColleagueFallbackShortName(ColleagueId);
	const int32 MaxColBlame = FMath::Max(1, Subsystem->GetEffectiveMaxColleagueBlame());
	const int32 MinCoverBlame = bHasDef ? ColDef.CoverShiftMinBlame : 1;

	const FShiftColleagueRunTime State = Subsystem->GetColleagueState(ColleagueId);
	const bool bGone = State.bIsLeaves;
	const bool bTargeted = (!bGone && bInIsTargeted);
	const bool bHasActiveDebuff = Subsystem->HasColleagueDebuff(ColleagueId);
	const bool bDebuffJustActivated = bHasActiveDebuff && !bLastHasActiveDebuff;
	if (bDebuffJustActivated && !bGone && BlameHighlightRemaining <= 0.0f)
	{
		BlameHighlightRemaining = FMath::Max(BlameHighlightDuration, 3.6f);
	}
	const bool bJustBlamedHighlight = (!bGone && BlameHighlightRemaining > 0.0f);
	const bool bBoomWarn = (!bGone && State.CurrentBlame >= FMath::Max(1, MaxColBlame - 1));
	const bool bInCoverSafeZone = (!bGone && State.CurrentBlame >= MinCoverBlame && State.CurrentBlame < MaxColBlame);

	// 1. 整体透明度与被瞄准上浮微动（若正处于甩锅弹跳/高亮中则叠加动态表现）
	bLastTargeted = bTargeted;
	bLastHasActiveDebuff = bHasActiveDebuff;
	bLastIsGone = bGone;
	LastCurrentBlame = State.CurrentBlame;
	const float DesiredAlpha = ComputeDesiredBadgeOpacity();
	if (DesiredAlpha > CurrentSpotlightVisAlpha)
	{
		// 被瞄准/有锅/发言时即时响应不拖沓
		CurrentSpotlightVisAlpha = DesiredAlpha;
	}
	SetRenderOpacity(CurrentSpotlightVisAlpha);
	UpdateBlamePopTransform();

	// 2. 单层 9-Slice 工位铭牌底板（被甩锅高亮或被瞄准时切至高对比红框 UI_BadgeTarget）
	if (Border_BadgeBg)
	{
		const bool bUseTargetFrame = bTargeted || bJustBlamedHighlight;
		UTexture2D* ActiveBadgeTex = ThemeAsset
			? (bUseTargetFrame ? ThemeAsset->UI_BadgeTarget.Get() : ThemeAsset->UI_BadgeNormal.Get())
			: nullptr;
		const FLinearColor FallbackFill = bUseTargetFrame ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::SlotDarkBg();
		const FLinearColor BadgeTint = bJustBlamedHighlight
			? FLinearColor(1.28f, 0.96f, 0.88f, 1.0f)
			: ((!bTargeted && bBoomWarn)
				? FLinearColor(1.16f, 0.88f, 0.74f, 1.0f)
				: FLinearColor::White);

		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_BadgeBg,
			ActiveBadgeTex,
			ShiftSliceMargins::Badge,
			FallbackFill,
			BadgeTint,
			1.0f);
		Border_BadgeBg->SetPadding(ActiveBadgeTex
			? FMargin(8.0f, 5.0f, 10.0f, 5.0f)
			: FMargin(8.0f, 5.0f, 8.0f, 5.0f));
		if (UOverlaySlot* BgOverlaySlot = Cast<UOverlaySlot>(Border_BadgeBg->Slot))
		{
			BgOverlaySlot->SetPadding(FMargin(0.0f, 32.0f, 0.0f, 0.0f));
			BgOverlaySlot->SetHorizontalAlignment(HAlign_Center);
			BgOverlaySlot->SetVerticalAlignment(VAlign_Bottom);
		}
	}

	// 3. 姓名与顶班 / 离场状态文案
	if (Txt_Name)
	{
		if (bGone)
		{
			Txt_Name->SetText(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("%s - GONE"), *ShortName)
				: FString::Printf(TEXT("%s·离场"), *ShortName)));
			Txt_Name->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
		}
		else if (bInCoverSafeZone)
		{
			Txt_Name->SetText(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("%s - COVER"), *ShortName)
				: FString::Printf(TEXT("%s·顶班"), *ShortName)));
			Txt_Name->SetColorAndOpacity(FSlateColor(bBoomWarn ? ShiftPixelStyle::Orange() : ShiftPixelStyle::Lime()));
		}
		else
		{
			Txt_Name->SetText(FText::FromString(ShortName));
			Txt_Name->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
		}
	}

	// 4. 4 格 16x16 迷你黑锅像素图标列（缺贴图时回退离散纯色块）
	if (Box_Pots && WidgetTree)
	{
		UTexture2D* PotOnTex    = ThemeAsset ? ThemeAsset->UI_MiniPot_On.Get()    : nullptr;
		UTexture2D* PotWarnTex  = ThemeAsset ? ThemeAsset->UI_MiniPot_Warn.Get()  : nullptr;
		UTexture2D* PotEmptyTex = ThemeAsset ? ThemeAsset->UI_MiniPot_Empty.Get() : nullptr;

		if (PotOnTex && PotWarnTex && PotEmptyTex)
		{
			TArray<UTexture2D*> PotSprites;
			PotSprites.Reserve(MaxColBlame);
			for (int32 PotIdx = 0; PotIdx < MaxColBlame; ++PotIdx)
			{
				PotSprites.Add(PotIdx < State.CurrentBlame ? (bBoomWarn ? PotWarnTex : PotOnTex) : PotEmptyTex);
			}
			ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_Pots, PotSprites, FVector2D(16.0f, 16.0f), 2.0f);
		}
		else
		{
			const FLinearColor EmptyPotCol = ShiftPixelStyle::BgDark();
			const FLinearColor ActivePotCol = bBoomWarn ? ShiftPixelStyle::Red() : ShiftPixelStyle::Purple();
			TArray<FLinearColor> PotColors;
			PotColors.Reserve(MaxColBlame);
			for (int32 PotIdx = 0; PotIdx < MaxColBlame; ++PotIdx)
			{
				PotColors.Add(PotIdx < State.CurrentBlame ? ActivePotCol : EmptyPotCol);
			}
			ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, Box_Pots, PotColors, FVector2D(12.0f, 10.0f), 2.0f);
		}
	}

	// 5. 顶部背锅高亮 / 背锅目标 / 满锅危 / 怨念浮标胶囊与 16x16 准星/警告图标
	const bool bShowTag = (!bGone && (bJustBlamedHighlight || bTargeted || bBoomWarn || bHasActiveDebuff));

	if (Border_StatusTag)
	{
		if (bShowTag)
		{
			const FLinearColor PillColor = bJustBlamedHighlight
				? ShiftPixelStyle::Red()
				: (bTargeted
					? ShiftPixelStyle::CrimsonTag()
					: (bBoomWarn ? ShiftPixelStyle::Orange() : ShiftPixelStyle::PillPurple()));
			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_StatusTag,
				ThemeAsset.Get(),
				PillColor,
				FMargin(8.0f, 3.0f, 8.0f, 3.0f));
			if (UOverlaySlot* TagOverlaySlot = Cast<UOverlaySlot>(Border_StatusTag->Slot))
			{
				TagOverlaySlot->SetHorizontalAlignment(HAlign_Center);
				TagOverlaySlot->SetVerticalAlignment(VAlign_Top);
				TagOverlaySlot->SetPadding(FMargin(0.0f));
			}
			else if (UVerticalBoxSlot* TagVSlot = Cast<UVerticalBoxSlot>(Border_StatusTag->Slot))
			{
				TagVSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
			}
			Border_StatusTag->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Border_StatusTag->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Img_StatusIcon)
	{
		if (bShowTag)
		{
			UTexture2D* TagIconTex = ThemeAsset
				? ((bTargeted && !bJustBlamedHighlight) ? ThemeAsset->Icon_TargetCrosshair.Get() : ThemeAsset->Icon_BoomWarn.Get())
				: nullptr;
			ShiftPixelWidgetUtils::ApplyCrispImage(Img_StatusIcon, TagIconTex, FVector2D(16.0f, 16.0f));
		}
		else
		{
			Img_StatusIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_StatusTag)
	{
		if (bShowTag)
		{
			FString TagLabel;
			if (bJustBlamedHighlight)
			{
				TagLabel = GetCompactDebuffTagText(true);
			}
			else if (bTargeted)
			{
				TagLabel = ShiftLoc::Pick(TEXT("TARGET"), TEXT("背锅目标"));
			}
			else if (bBoomWarn)
			{
				TagLabel = ShiftLoc::Pick(TEXT("MAX!"), TEXT("满锅危!"));
			}
			else
			{
				TagLabel = GetCompactDebuffTagText(false);
			}
			Txt_StatusTag->SetText(FText::FromString(TagLabel));
			Txt_StatusTag->SetColorAndOpacity(FSlateColor(
				bJustBlamedHighlight ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PureWhite()));
			Txt_StatusTag->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Txt_StatusTag->SetText(FText::GetEmpty());
			Txt_StatusTag->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	BP_OnBadgeRefreshed(State.CurrentBlame, bGone, bTargeted, bBoomWarn);
}

void UShiftColleagueBadgeWidget::ApplyTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const FVector2D SmShadow(1.0f, 1.0f);

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Name, FontAsset, ShiftPixelStyle::FontSizeSM, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_StatusTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
}

void UShiftColleagueBadgeWidget::UpdateBlamePopTransform()
{
	// 1. 顶部怨念 debuff 胶囊专属「放大后缩小」弹入动效 + 常驻呼吸脉冲
	const float EffectiveHighlightDur = FMath::Max(BlameHighlightDuration, 3.6f);
	const float EffectivePopDur = FMath::Max(BlamePopDuration, 0.52f);
	if (Border_StatusTag)
	{
		Border_StatusTag->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		if (BlameHighlightRemaining > 0.0f)
		{
			const float PopElapsed = FMath::Max(0.0f, EffectiveHighlightDur - BlameHighlightRemaining);
			constexpr float PopUpDur = 0.24f;
			constexpr float PopHoldDur = 0.16f;
			constexpr float PopDownDur = 0.52f;
			float TagScale = 1.0f;
			float TagLiftY = 0.0f;

			if (PopElapsed < PopUpDur)
			{
				const float T = PopElapsed / PopUpDur;
				const float Ease = 1.0f - FMath::Pow(1.0f - T, 2.6f);
				TagScale = FMath::Lerp(0.55f, 1.58f, Ease);
				TagLiftY = -8.0f * Ease;
			}
			else if (PopElapsed < PopUpDur + PopHoldDur)
			{
				TagScale = 1.58f;
				TagLiftY = -8.0f;
			}
			else if (PopElapsed < PopUpDur + PopHoldDur + PopDownDur)
			{
				const float T = (PopElapsed - PopUpDur - PopHoldDur) / PopDownDur;
				const float Smooth = FMath::InterpEaseInOut(0.0f, 1.0f, T, 2.0f);
				// 1.58 -> 0.93 -> 1.00 弹性落位
				const float Undershoot = FMath::Sin(T * PI) * -0.07f;
				TagScale = FMath::Lerp(1.58f, 1.0f, Smooth) + Undershoot;
				TagLiftY = FMath::Lerp(-8.0f, 0.0f, Smooth);
			}
			else
			{
				const float Pulse = 0.5f + 0.5f * FMath::Sin(BlameHighlightRemaining * 10.0f);
				TagScale = FMath::Lerp(1.0f, 1.14f, Pulse);
				TagLiftY = -2.5f * Pulse;
			}

			Border_StatusTag->SetRenderScale(FVector2D(TagScale, TagScale));
			Border_StatusTag->SetRenderTranslation(FVector2D(0.0, TagLiftY));
		}
		else if (bLastHasActiveDebuff && Border_StatusTag->IsVisible())
		{
			const double NowSec = GetWorld() ? GetWorld()->GetRealTimeSeconds() : FPlatformTime::Seconds();
			const float Breath = 0.5f + 0.5f * FMath::Sin(static_cast<float>(NowSec) * 3.8f);
			const float TagScale = FMath::Lerp(0.98f, 1.10f, Breath);
			Border_StatusTag->SetRenderScale(FVector2D(TagScale, TagScale));
			Border_StatusTag->SetRenderTranslation(FVector2D(0.0, -1.5 * Breath));
		}
		else
		{
			Border_StatusTag->SetRenderScale(FVector2D(1.0, 1.0));
			Border_StatusTag->SetRenderTranslation(FVector2D::ZeroVector);
		}
	}

	// 2. 铭牌本体接锅受惊弹跳与 3.6s 饱满持续高亮（前 2.5s 满亮脉冲，后 1.1s 柔和淡出）
	const double BaseY = bLastTargeted ? -3.0 : 0.0;
	if (BlamePopRemaining <= 0.0f && BlameHighlightRemaining <= 0.0f)
	{
		SetRenderTranslation(FVector2D(0.0, BaseY));
		SetRenderScale(FVector2D(1.0, 1.0));
		SetColorAndOpacity(FLinearColor::White);
		return;
	}

	if (BlamePopRemaining > 0.0f)
	{
		const float P = 1.0f - FMath::Clamp(BlamePopRemaining / EffectivePopDur, 0.0f, 1.0f);
		const float Arch = FMath::Sin(P * PI);
		const float Scale = 1.0f + 0.24f * Arch;
		const float BounceY = -11.0f * Arch;
		const float ShakeX = FMath::Sin(P * PI * 4.0f) * 4.0f * (1.0f - P);

		SetRenderTranslation(FVector2D(ShakeX, BaseY + BounceY));
		SetRenderScale(FVector2D(Scale, Scale));
		SetColorAndOpacity(FMath::Lerp(FLinearColor::White, FLinearColor(1.48f, 0.88f, 0.84f, 1.0f), 0.55f + 0.45f * Arch));
		return;
	}

	// 持续高亮期（约 3.6s）：前 2.5s 保持饱满亮红金脉冲呼吸 + 轻微上浮放大，末尾 1.1s 平滑收回
	const float H = FMath::Clamp(BlameHighlightRemaining / 1.1f, 0.0f, 1.0f);
	const float Pulse = 0.68f + 0.32f * FMath::Sin(BlameHighlightRemaining * 13.0f);
	const float Scale = 1.0f + 0.08f * H * Pulse;
	const float FloatY = -4.5f * H;

	SetRenderTranslation(FVector2D(0.0, BaseY + FloatY));
	SetRenderScale(FVector2D(Scale, Scale));
	SetColorAndOpacity(FMath::Lerp(FLinearColor::White, FLinearColor(1.40f, 0.96f, 0.76f, 1.0f), H * Pulse));
}

FString UShiftColleagueBadgeWidget::GetCompactDebuffTagText(bool bJustBlamed) const
{
	switch (ColleagueId)
	{
	case EShiftColleagueId::Li:
		return bJustBlamed
			? ShiftLoc::Pick(TEXT("BLAME! 2x SAN"), TEXT("背锅! 耗精翻倍"))
			: ShiftLoc::Pick(TEXT("GRUDGE: 2x SAN"), TEXT("怨念:耗精翻倍"));
	case EShiftColleagueId::Zhang:
		return bJustBlamed
			? ShiftLoc::Pick(TEXT("BLAME! KPI-1"), TEXT("背锅! 得KPI-1"))
			: ShiftLoc::Pick(TEXT("SLACK: KPI-1"), TEXT("摆烂:得KPI-1"));
	case EShiftColleagueId::Chen:
		return bJustBlamed
			? ShiftLoc::Pick(TEXT("BLAME! +1 POT"), TEXT("背锅! 背锅+1"))
			: ShiftLoc::Pick(TEXT("SNITCH: +1 POT"), TEXT("报告:背锅+1"));
	default:
		return ShiftLoc::Pick(TEXT("BLAME HIT!"), TEXT("背锅命中!"));
	}
}
