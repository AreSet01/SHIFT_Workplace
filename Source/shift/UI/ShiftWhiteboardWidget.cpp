#include "UI/ShiftWhiteboardWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateBrush.h"

void UShiftWhiteboardWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyStaticChrome();
	ApplyTypography();
	ClearActionEcho();
}

void UShiftWhiteboardWidget::InitBoard(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	ApplyStaticChrome();
	ApplyTypography();
	RefreshDarkModeMagnet(false);
	ClearActionEcho();
}

void UShiftWhiteboardWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	ApplyStaticChrome();
	ApplyTypography();

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const int32 DayIndex = Subsystem->GetDayIndex();
	const int32 CurPhase = Subsystem->GetPhaseIndex();
	const int32 MaxPhases = FMath::Max(1, GameData ? GameData->MaxPhaseOneDay : 6);
	const int32 KPI = Subsystem->GetKPI();
	const int32 MaxKPI = FMath::Max(1, GameData ? GameData->MaxAttributes.KPI : 10);
	const bool bDarkNow = Subsystem->IsDarkFaceMode();

	// 1. 星期与打卡时段（深靛白板笔墨色，无重黑阴影）
	if (Txt_ShiftClock)
	{
		const FString ClockText = FString::Printf(
			TEXT("%s · %s"),
			*Subsystem->GetDayNameText().ToString(),
			*Subsystem->GetPhaseTimeText().ToString());
		Txt_ShiftClock->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(ClockText)));
		Txt_ShiftClock->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}

	// 2. 6 格班次阶段灯（8x6 严格 3x 整数倍率 = 24x18，3D 白板远观清晰无锯齿）
	if (Box_PhaseDots && WidgetTree)
	{
		UTexture2D* DotDone = ThemeAsset ? ThemeAsset->UI_PhaseDot_Done.Get() : nullptr;
		UTexture2D* DotNow  = ThemeAsset ? ThemeAsset->UI_PhaseDot_Now.Get()  : nullptr;
		UTexture2D* DotTodo = ThemeAsset ? ThemeAsset->UI_PhaseDot_Todo.Get() : nullptr;

		if (DotDone && DotNow && DotTodo)
		{
			TArray<UTexture2D*> DotSprites;
			DotSprites.Reserve(MaxPhases);
			for (int32 PhaseIdx = 0; PhaseIdx < MaxPhases; ++PhaseIdx)
			{
				DotSprites.Add(PhaseIdx < CurPhase ? DotDone : (PhaseIdx == CurPhase ? DotNow : DotTodo));
			}
			ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_PhaseDots, DotSprites, FVector2D(24.0f, 18.0f), 6.0f);
		}
		else
		{
			TArray<FLinearColor> DotColors;
			DotColors.Reserve(MaxPhases);
			for (int32 PhaseIdx = 0; PhaseIdx < MaxPhases; ++PhaseIdx)
			{
				DotColors.Add(PhaseIdx < CurPhase
					? ShiftPixelStyle::Green()
					: (PhaseIdx == CurPhase ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::Dim()));
			}
			ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, Box_PhaseDots, DotColors, FVector2D(20.0f, 14.0f), 6.0f);
		}
	}

	// 3. 当日 KPI 目标进度行（浅底深墨字，达标切深翠绿墨迹）
	if (Txt_KPIProgress)
	{
		Txt_KPIProgress->SetText(FText::FromString(FString::Printf(TEXT("今日 KPI %d/%d"), KPI, MaxKPI)));
		Txt_KPIProgress->SetColorAndOpacity(FSlateColor(
			KPI >= MaxKPI ? ShiftPixelStyle::GreenDark() : ShiftPixelStyle::InkDark()));
	}

	if (Box_KPIBar && WidgetTree)
	{
		UTexture2D* PipKPI   = ThemeAsset ? ThemeAsset->UI_Pip_KPI.Get()   : nullptr;
		UTexture2D* PipEmpty = ThemeAsset ? ThemeAsset->UI_Pip_Empty.Get() : nullptr;

		if (PipKPI && PipEmpty)
		{
			TArray<UTexture2D*> Pips;
			Pips.Reserve(MaxKPI);
			for (int32 i = 0; i < MaxKPI; ++i)
			{
				Pips.Add(i < KPI ? PipKPI : PipEmpty);
			}
			// 7x9 原生严格 3x = 21x27，贴合 520x300 3D 白板清晰可读
			ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_KPIBar, Pips, FVector2D(21.0f, 27.0f), 3.0f);
		}
		else
		{
			TArray<FLinearColor> KPIColors;
			KPIColors.Reserve(MaxKPI);
			for (int32 i = 0; i < MaxKPI; ++i)
			{
				KPIColors.Add(i < KPI ? ShiftPixelStyle::Green() : ShiftPixelStyle::BarTrackBg());
			}
			ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, Box_KPIBar, KPIColors, FVector2D(18.0f, 20.0f), 3.0f);
		}
	}

	// 4. 表 / 里态高对比磁贴胶囊
	RefreshDarkModeMagnet(bDarkNow);

	BP_OnWhiteboardUpdated(DayIndex, CurPhase, KPI, MaxKPI, bDarkNow);
}

void UShiftWhiteboardWidget::RefreshDarkModeMagnet(bool bIsDarkMode)
{
	// V3.1 精简：去除白板上的“表·老实认怂 / 里·腹黑甩锅”冗余磁贴（由中央 SHIFT 键帽与全室红光表达姿态）
	if (Border_AttitudeMagnet)
	{
		Border_AttitudeMagnet->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_AttitudeState)
	{
		Txt_AttitudeState->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftWhiteboardWidget::ShowActionEcho(const FText& EchoText, bool bIsWarning)
{
	const FString CleanStr = ShiftPixelWidgetUtils::SanitizePixelString(EchoText.ToString());
	if (CleanStr.IsEmpty())
	{
		ClearActionEcho();
		return;
	}

	if (Border_EchoBanner)
	{
		FSlateBrush BannerBrush;
		BannerBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		BannerBrush.TintColor = FSlateColor(bIsWarning
			? ShiftPixelStyle::FromHex(TEXT("#6E1022"))
			: ShiftPixelStyle::PanelBg());
		BannerBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		BannerBrush.OutlineSettings.Color = FSlateColor(bIsWarning
			? ShiftPixelStyle::Red()
			: ShiftPixelStyle::Green());
		BannerBrush.OutlineSettings.Width = 3.0f;
		BannerBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		BannerBrush.OutlineSettings.bUseBrushTransparency = false;

		Border_EchoBanner->SetBrush(BannerBrush);
		Border_EchoBanner->SetBrushColor(FLinearColor::White);
		Border_EchoBanner->SetPadding(FMargin(14.0f, 8.0f, 14.0f, 8.0f));
		Border_EchoBanner->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (Txt_EchoBanner)
	{
		Txt_EchoBanner->SetText(FText::FromString(CleanStr));
		Txt_EchoBanner->SetColorAndOpacity(FSlateColor(
			bIsWarning ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::Lime()));
		Txt_EchoBanner->SetJustification(ETextJustify::Center);
		Txt_EchoBanner->SetAutoWrapText(true);
		Txt_EchoBanner->SetLineHeightPercentage(1.28f);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EchoBanner,
			ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
			ShiftPixelStyle::FontSizeMD,
			FVector2D(1.0f, 1.0f));
		Txt_EchoBanner->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}

void UShiftWhiteboardWidget::ClearActionEcho()
{
	if (Txt_EchoBanner)
	{
		Txt_EchoBanner->SetText(FText::GetEmpty());
	}
	if (Border_EchoBanner)
	{
		Border_EchoBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftWhiteboardWidget::ApplyStaticChrome()
{
	ShiftPixelWidgetUtils::ApplyCrispImage(
		Img_IconKPI,
		ThemeAsset ? ThemeAsset->Icon_KPI.Get() : nullptr,
		FVector2D(32.0f, 32.0f));

	if (Border_KPITrack)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_KPITrack,
			ThemeAsset ? ThemeAsset->UI_GaugeTrack.Get() : nullptr,
			ShiftSliceMargins::GaugeTrack,
			ShiftPixelStyle::BarTrackBg(),
			FLinearColor::White,
			1.0f);
		Border_KPITrack->SetPadding(FMargin(4.0f, 3.0f, 4.0f, 3.0f));
	}
}

void UShiftWhiteboardWidget::ApplyTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;

	// 白板为浅白/暖米底面：使用深靛墨色 InkDark 且无重黑阴影，如白板笔字迹清晰锐利
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_ShiftClock,
		FontAsset,
		ShiftPixelStyle::FontSizeLG,
		FVector2D::ZeroVector);
	if (Txt_ShiftClock)
	{
		Txt_ShiftClock->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_KPIProgress,
		FontAsset,
		ShiftPixelStyle::FontSizeSM,
		FVector2D::ZeroVector);
	if (Txt_KPIProgress)
	{
		Txt_KPIProgress->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_AttitudeState,
		FontAsset,
		ShiftPixelStyle::FontSizeSM,
		FVector2D(1.0f, 1.0f));
	if (Txt_AttitudeState)
	{
		Txt_AttitudeState->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
	}
}
