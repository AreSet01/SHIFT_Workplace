#include "UI/ShiftColleagueBadgeWidget.h"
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

void UShiftColleagueBadgeWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyTypography();
	if (Border_StatusTag)
	{
		Border_StatusTag->SetVisibility(ESlateVisibility::Collapsed);
	}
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
	}
	if (Border_StatusTag)
	{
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
	const int32 MaxColBlame = FMath::Max(1, GameData ? GameData->MaxColleagueBlame : 4);
	const int32 MinCoverBlame = bHasDef ? ColDef.CoverShiftMinBlame : 1;

	const FShiftColleagueRunTime State = Subsystem->GetColleagueState(ColleagueId);
	const bool bGone = State.bIsLeaves;
	const bool bTargeted = (!bGone && bInIsTargeted);
	const bool bBoomWarn = (!bGone && State.CurrentBlame >= FMath::Max(1, MaxColBlame - 1));
	const bool bInCoverSafeZone = (!bGone && State.CurrentBlame >= MinCoverBlame && State.CurrentBlame < MaxColBlame);

	// 1. 整体透明度与被瞄准上浮微动
	SetRenderOpacity(bGone ? 0.40f : 1.0f);
	SetRenderTranslation(bTargeted ? FVector2D(0.0f, -3.0f) : FVector2D::ZeroVector);

	// 2. 单层 9-Slice 工位铭牌底板（T_UI_BadgeNormal / T_UI_BadgeTarget）
	if (Border_BadgeBg)
	{
		UTexture2D* ActiveBadgeTex = ThemeAsset
			? (bTargeted ? ThemeAsset->UI_BadgeTarget.Get() : ThemeAsset->UI_BadgeNormal.Get())
			: nullptr;
		const FLinearColor FallbackFill = bTargeted ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::SlotDarkBg();
		const FLinearColor BadgeTint = (!bTargeted && bBoomWarn)
			? FLinearColor(1.16f, 0.88f, 0.74f, 1.0f)
			: FLinearColor::White;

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
	}

	// 3. 姓名与顶班 / 离场状态文案
	if (Txt_Name)
	{
		if (bGone)
		{
			Txt_Name->SetText(FText::FromString(FString::Printf(TEXT("%s·离场"), *ShortName)));
			Txt_Name->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
		}
		else if (bInCoverSafeZone)
		{
			Txt_Name->SetText(FText::FromString(FString::Printf(TEXT("%s·顶班"), *ShortName)));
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

	// 5. 顶部背锅目标 / 满锅危浮标胶囊与 16x16 准星/警告图标
	const bool bShowTag = (!bGone && (bTargeted || bBoomWarn));

	if (Border_StatusTag)
	{
		if (bShowTag)
		{
			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_StatusTag,
				ThemeAsset.Get(),
				bTargeted ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::Orange(),
				FMargin(6.0f, 1.5f, 6.0f, 1.5f));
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
				? (bTargeted ? ThemeAsset->Icon_TargetCrosshair.Get() : ThemeAsset->Icon_BoomWarn.Get())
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
			Txt_StatusTag->SetText(FText::FromString(bTargeted ? TEXT("背锅目标") : TEXT("满锅危!")));
			Txt_StatusTag->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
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
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;
	const FVector2D SmShadow(1.0f, 1.0f);

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Name, FontAsset, ShiftPixelStyle::FontSizeSM, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_StatusTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
}
