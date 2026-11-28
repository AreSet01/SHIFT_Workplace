#include "UI/ShiftStatusBarWidget.h"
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
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UShiftStatusBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyStaticChromeAndTypography();
}

void UShiftStatusBarWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	ApplyStaticChromeAndTypography();
}

void UShiftStatusBarWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	ApplyStaticChromeAndTypography();

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const FShiftStateAttribute& Attr = Subsystem->GetPlayerAttributes();
	const int32 MaxEnergy = FMath::Max(1, Subsystem->GetEffectiveMaxEnergy());
	const int32 MaxBlame = FMath::Max(1, GameData ? GameData->MaxAttributes.Blame : 8);
	const int32 ScoldThreshold = FMath::Clamp(Subsystem->GetCurrentScoldingThreshold(), 1, MaxBlame);
	const bool bLowEnergy = (Attr.Energy <= 2);
	const bool bHighBlame = (Attr.Blame >= FMath::Min(FMath::Max(1, MaxBlame - 2), ScoldThreshold));

	// 1. 数值标签（低精力 / 触及当日训话红线自动转警戒红）
	if (Txt_Energy)
	{
		Txt_Energy->SetText(FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("SAN %d/%d"), Attr.Energy, MaxEnergy)
			: FString::Printf(TEXT("精力 %d/%d"), Attr.Energy, MaxEnergy)));
		Txt_Energy->SetColorAndOpacity(FSlateColor(
			bLowEnergy ? ShiftPixelStyle::Red() : ShiftPixelStyle::PaperCream()));
	}

	if (Txt_Blame)
	{
		Txt_Blame->SetText(FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("BLAME %d/%d"), Attr.Blame, MaxBlame)
			: FString::Printf(TEXT("黑锅 %d/%d"), Attr.Blame, MaxBlame)));
		Txt_Blame->SetColorAndOpacity(FSlateColor(
			bHighBlame ? ShiftPixelStyle::Red() : ShiftPixelStyle::PaperCream()));
	}

	// 2. 立体像素 LED 仪表格（精力上限扩至 10 格时自动微缩灯珠间距，确保在 420x236 3D 电脑屏幕上不溢出）
	UTexture2D* PipEnergyTex    = ThemeAsset ? ThemeAsset->UI_Pip_Energy.Get()    : nullptr;
	UTexture2D* PipBlameTex     = ThemeAsset ? ThemeAsset->UI_Pip_Blame.Get()     : nullptr;
	UTexture2D* PipBlameCritTex = ThemeAsset ? ThemeAsset->UI_Pip_BlameCrit.Get() : nullptr;
	UTexture2D* PipEmptyTex     = ThemeAsset ? ThemeAsset->UI_Pip_Empty.Get()     : nullptr;

	const FVector2D EnergyPipSize = (MaxEnergy > 8) ? FVector2D(17.0f, 24.0f) : FVector2D(21.0f, 27.0f);
	const float EnergyPipGap = (MaxEnergy > 8) ? 2.0f : 3.0f;
	const FVector2D BlamePipSize(21.0f, 27.0f);

	if (Box_EnergyBar && WidgetTree)
	{
		if (PipEnergyTex && PipEmptyTex)
		{
			UTexture2D* ActiveTex = (bLowEnergy && PipBlameCritTex) ? PipBlameCritTex : PipEnergyTex;
			TArray<UTexture2D*> Pips;
			Pips.Reserve(MaxEnergy);
			for (int32 i = 0; i < MaxEnergy; ++i)
			{
				Pips.Add(i < Attr.Energy ? ActiveTex : PipEmptyTex);
			}
			ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_EnergyBar, Pips, EnergyPipSize, EnergyPipGap);
		}
		else
		{
			TArray<FLinearColor> Segments;
			Segments.Reserve(MaxEnergy);
			for (int32 i = 0; i < MaxEnergy; ++i)
			{
				Segments.Add(i < Attr.Energy
					? (bLowEnergy ? ShiftPixelStyle::Red() : ShiftPixelStyle::Sky())
					: ShiftPixelStyle::BarTrackBg());
			}
			ShiftPixelWidgetUtils::PopulateSolidFallbackBar(
				WidgetTree,
				Box_EnergyBar,
				Segments,
				(MaxEnergy > 8) ? FVector2D(14.0f, 18.0f) : FVector2D(18.0f, 20.0f),
				EnergyPipGap);
		}
	}

	if (Box_BlameBar && WidgetTree)
	{
		if (PipBlameTex && PipEmptyTex)
		{
			UTexture2D* ActiveTex = (bHighBlame && PipBlameCritTex) ? PipBlameCritTex : PipBlameTex;
			TArray<UTexture2D*> Pips;
			Pips.Reserve(MaxBlame);
			for (int32 i = 0; i < MaxBlame; ++i)
			{
				Pips.Add(i < Attr.Blame ? ActiveTex : PipEmptyTex);
			}
			ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_BlameBar, Pips, BlamePipSize, 3.0f);
		}
		else
		{
			TArray<FLinearColor> Segments;
			Segments.Reserve(MaxBlame);
			for (int32 i = 0; i < MaxBlame; ++i)
			{
				Segments.Add(i < Attr.Blame
					? (bHighBlame ? ShiftPixelStyle::Red() : ShiftPixelStyle::Orange())
					: ShiftPixelStyle::BarTrackBg());
			}
			ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, Box_BlameBar, Segments, FVector2D(18.0f, 20.0f), 3.0f);
		}
	}

	BP_OnPlayerStatusRefreshed(Attr.Energy, Attr.Blame, bLowEnergy, bHighBlame);
}

void UShiftStatusBarWidget::ApplyStaticChromeAndTypography()
{
	// 1. 玩家电脑屏幕深色仪表外壳（T_UI_HUDStripTop @ 2x）
	if (Border_StatusIsland)
	{
		UTexture2D* StripTex = ThemeAsset ? ThemeAsset->UI_HUDStripTop.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_StatusIsland,
			StripTex,
			ShiftSliceMargins::HUDStripTop,
			ShiftPixelStyle::PanelBg(),
			FLinearColor::White,
			1.0f);
		Border_StatusIsland->SetPadding(FMargin(22.0f, 18.0f, 22.0f, 18.0f));
	}

	// 2. 属性图标清晰 48x48（配合 3D 电脑屏幕远观清晰）
	ShiftPixelWidgetUtils::ApplyCrispImage(
		Img_IconEnergy,
		ThemeAsset ? ThemeAsset->Icon_San.Get() : nullptr,
		FVector2D(48.0f, 48.0f));
	ShiftPixelWidgetUtils::ApplyCrispImage(
		Img_IconBlame,
		ThemeAsset ? ThemeAsset->Icon_Blame.Get() : nullptr,
		FVector2D(48.0f, 48.0f));

	// 3. LED 仪表玻璃管外壳（T_UI_GaugeTrack）
	UTexture2D* TrackTex = ThemeAsset ? ThemeAsset->UI_GaugeTrack.Get() : nullptr;
	auto ApplyTrackStyle = [TrackTex](UBorder* TrackBorder)
	{
		if (!TrackBorder)
		{
			return;
		}
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			TrackBorder,
			TrackTex,
			ShiftSliceMargins::GaugeTrack,
			ShiftPixelStyle::BarTrackBg(),
			FLinearColor::White,
			1.0f);
		TrackBorder->SetPadding(FMargin(6.0f, 5.0f, 6.0f, 5.0f));
	};
	ApplyTrackStyle(Border_EnergyTrack);
	ApplyTrackStyle(Border_BlameTrack);

	// 4. Zpix 18pt 像素大字号（贴合 3D 电脑显示器 420x236 分辨率清晰可读）
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const FVector2D MdShadow(2.0f, 2.0f);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Energy, FontAsset, ShiftPixelStyle::FontSizeLG, MdShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Blame, FontAsset, ShiftPixelStyle::FontSizeLG, MdShadow);
}
