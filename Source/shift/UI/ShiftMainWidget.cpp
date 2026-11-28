#include "UI/ShiftMainWidget.h"
#include "UI/ShiftBottomDockWidget.h"
#include "UI/ShiftCardDragDropOp.h"
#include "UI/ShiftCardWidget.h"
#include "UI/ShiftChoicePanelWidget.h"
#include "UI/ShiftColleagueBadgeWidget.h"
#include "UI/ShiftCutInWidget.h"
#include "UI/ShiftDailyDraftWidget.h"
#include "UI/ShiftDesktopIMWidget.h"
#include "UI/ShiftHandTrayWidget.h"
#include "UI/ShiftModalOverlayWidget.h"
#include "UI/ShiftMorningStoryWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftSpeechBubbleWidget.h"
#include "UI/ShiftStatusBarWidget.h"
#include "UI/ShiftSystemOverlayWidget.h"
#include "UI/ShiftTitleOverlayWidget.h"
#include "UI/ShiftTutorialOverlayWidget.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "Stage3D/ShiftColleagueSpotActor.h"
#include "Stage3D/ShiftOfficeStageActor.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/TextLayout.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"
#include "TimerManager.h"

namespace ShiftMainWidgetInternal
{
	struct FPixelSparkParticle
	{
		TWeakObjectPtr<UBorder> Widget;
		FVector2D Pos = FVector2D::ZeroVector;
		FVector2D Vel = FVector2D::ZeroVector;
		float Gravity = 680.0f;
		float Drag = 2.4f;
		float Elapsed = 0.0f;
		float Lifetime = 0.0f;
		float BaseAngle = 0.0f;
		float SpinSpeed = 0.0f;
		float TwinklePhase = 0.0f;
		bool bActive = false;
	};

	struct FFloatingGainPopup
	{
		TWeakObjectPtr<UBorder> Container;
		TWeakObjectPtr<UTextBlock> Label;
		FVector2D StartPos = FVector2D::ZeroVector;
		float RiseDistance = 88.0f;
		float Elapsed = 0.0f;
		float Lifetime = 0.0f;
		float Delay = 0.0f;
		bool bNegative = false;
		bool bActive = false;
	};

	struct FMainWidgetDockAuxState
	{
		// 底部工位控制台底板多层像素壳
		TWeakObjectPtr<UBorder> HandTrayBackingBoard;
		TWeakObjectPtr<UBorder> BackingTopAccent;
		TWeakObjectPtr<USizeBox> BackingHeaderSize;
		TWeakObjectPtr<UBorder> BackingHeaderBar;
		TWeakObjectPtr<USizeBox> BackingDividerSize;
		TWeakObjectPtr<UBorder> BackingTopDivider;
		TWeakObjectPtr<USizeBox> BackingRimSize;
		TWeakObjectPtr<UBorder> BackingBayInnerRim;
		TWeakObjectPtr<UBorder> BackingCardBay;
		TWeakObjectPtr<UHorizontalBox> HeaderLeftCleanBox;
		TWeakObjectPtr<UBorder> HeaderLeftLed;
		TWeakObjectPtr<UTextBlock> HeaderLeftLabel;
		TWeakObjectPtr<UHorizontalBox> HeaderRightModeBox;
		TWeakObjectPtr<UBorder> HeaderRightLed;
		TWeakObjectPtr<UTextBlock> HeaderRightLabel;
		TWeakObjectPtr<UBorder> DebuffDockContainer;
		// [V4 B方案] 选卡聚光压暗幕布（Z=0，置于所有 2D HUD 之下，护住 3D 显示器与白板）
		TWeakObjectPtr<UImage> SpotlightScrimImage;
		float CurrentSpotlightAlpha = 0.0f;
		uint32 PrevDebuffBitmask = 0;
		float DebuffPopRemaining = 0.0f;
		bool bLastBackingDarkMode = false;
		bool bLastBackingEnglish = false;
		bool bBackingModeInitialized = false;
		bool bLastSettingsEnglish = false;
		bool bSettingsLanguageInitialized = false;
		bool bLogicalDebuffDockVisible = false;
		bool bLogicalBackingBoardVisible = false;

		// 回答成功 / 反转爆发 2D 像素庆贺粒子与漂浮收益弹字池
		TArray<FPixelSparkParticle> CelebrationSparks;
		TArray<FFloatingGainPopup> FloatingGainPopups;
		bool bCelebrationPoolsInitialized = false;
	};

	static TMap<TWeakObjectPtr<const UShiftMainWidget>, FMainWidgetDockAuxState> GMainWidgetDockAuxMap;

	static FMainWidgetDockAuxState& GetDockAuxState(const UShiftMainWidget* Widget)
	{
		for (auto It = GMainWidgetDockAuxMap.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
		return GMainWidgetDockAuxMap.FindOrAdd(Widget);
	}

	static FLinearColor MakeHexAlpha(const TCHAR* Hex, float Alpha)
	{
		FLinearColor Color = ShiftPixelStyle::FromHex(Hex);
		Color.A = Alpha;
		return Color;
	}

	static void ApplyFlatBorder(UBorder* Border, const FLinearColor& FillColor)
	{
		if (!Border) { return; }
		FSlateBrush SolidBrush;
		SolidBrush.DrawAs = ESlateBrushDrawType::Box;
		SolidBrush.TintColor = FSlateColor(FLinearColor::White);
		Border->SetBrush(SolidBrush);
		Border->SetBrushColor(FillColor);
	}

	static void ApplyOutlinedPixelBorder(
		UBorder* Border,
		const FLinearColor& FillColor,
		const FLinearColor& OutlineColor,
		float OutlineWidth,
		const FVector4& CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f))
	{
		if (!Border) { return; }
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(FillColor);
		Brush.OutlineSettings.CornerRadii = CornerRadii;
		Brush.OutlineSettings.Color = FSlateColor(OutlineColor);
		Brush.OutlineSettings.Width = OutlineWidth;
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.bUseBrushTransparency = (FillColor.A < 0.99f || OutlineColor.A < 0.99f);
		Border->SetBrush(Brush);
		Border->SetBrushColor(FLinearColor::White);
	}

	static void ApplyWorkstationDockChrome(FMainWidgetDockAuxState& Aux, bool bDarkMode, const UObject* FontAsset)
	{
		// 外壳：底部贴地磨砂暗钢板（顶部 5px 精致像素倒角，底边平整贴地，彻底去除老气黄色弹窗包角）
		if (UBorder* BackingBoard = Aux.HandTrayBackingBoard.Get())
		{
			ApplyOutlinedPixelBorder(
				BackingBoard,
				bDarkMode ? MakeHexAlpha(TEXT("#160619"), 0.88f) : MakeHexAlpha(TEXT("#0C1222"), 0.86f),
				bDarkMode ? MakeHexAlpha(TEXT("#5E122B"), 0.96f) : MakeHexAlpha(TEXT("#2D4168"), 0.94f),
				2.0f,
				FVector4(5.0f, 5.0f, 0.0f, 0.0f));
			BackingBoard->SetPadding(FMargin(2.0f, 2.0f, 2.0f, 0.0f));
		}

		// 顶部 2px 金属反光棱线（与 3D 电脑显示器 / 职聊窗口的像素科技语言统一）
		ApplyFlatBorder(
			Aux.BackingTopAccent.Get(),
			bDarkMode ? MakeHexAlpha(TEXT("#FF3B5C"), 0.96f) : MakeHexAlpha(TEXT("#48A9E6"), 0.92f));

		// 顶部 48px 控制台抬头条（深石板蓝 / 暗绯紫，稳稳托住 SHIFT 键帽与负面怨念条）
		ApplyFlatBorder(
			Aux.BackingHeaderBar.Get(),
			bDarkMode ? MakeHexAlpha(TEXT("#2D0D26"), 0.95f) : MakeHexAlpha(TEXT("#18243E"), 0.94f));

		// 中部 2px 深墨卡槽分隔缝 + 1px 微亮内缘反光
		ApplyFlatBorder(
			Aux.BackingTopDivider.Get(),
			bDarkMode ? MakeHexAlpha(TEXT("#0E0312"), 0.98f) : MakeHexAlpha(TEXT("#070B16"), 0.98f));
		ApplyFlatBorder(
			Aux.BackingBayInnerRim.Get(),
			bDarkMode ? MakeHexAlpha(TEXT("#7C1A37"), 0.72f) : MakeHexAlpha(TEXT("#354C78"), 0.65f));

		// 下半部内凹卡牌托盘井（更深半透底色，让浅米手牌与摸鱼票高对比浮出，且隐约透出桌面层次）
		if (UBorder* CardBay = Aux.BackingCardBay.Get())
		{
			ApplyOutlinedPixelBorder(
				CardBay,
				bDarkMode ? MakeHexAlpha(TEXT("#100414"), 0.74f) : MakeHexAlpha(TEXT("#090E1B"), 0.72f),
				bDarkMode ? MakeHexAlpha(TEXT("#471026"), 0.55f) : MakeHexAlpha(TEXT("#1E2C4A"), 0.52f),
				1.0f,
				FVector4(0.0f, 0.0f, 0.0f, 0.0f));
		}

		// 抬头左侧常态工位灯（仅在无负面时轻量显示，消除左侧空白，一有负面立即让位）
		if (UBorder* LeftLed = Aux.HeaderLeftLed.Get())
		{
			ApplyOutlinedPixelBorder(
				LeftLed,
				bDarkMode ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::Green(),
				ShiftPixelStyle::BgDark(),
				1.0f);
		}
		if (UTextBlock* LeftTxt = Aux.HeaderLeftLabel.Get())
		{
			LeftTxt->SetText(FText::FromString(bDarkMode
				? ShiftLoc::Pick(TEXT("GRUDGE ALERT: NONE"), TEXT("怨念警戒 · 暂无"))
				: ShiftLoc::Pick(TEXT("DESK STATUS: NORMAL"), TEXT("工位状态 · 正常"))));
			LeftTxt->SetColorAndOpacity(FSlateColor(bDarkMode ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::Muted()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(LeftTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		}

		// 抬头右侧模式指示（消除右侧大块空洞，同步提示 SHIFT 切换状态）
		if (UBorder* RightLed = Aux.HeaderRightLed.Get())
		{
			ApplyOutlinedPixelBorder(
				RightLed,
				bDarkMode ? ShiftPixelStyle::Red() : ShiftPixelStyle::Sky(),
				ShiftPixelStyle::BgDark(),
				1.0f);
		}
		if (UTextBlock* RightTxt = Aux.HeaderRightLabel.Get())
		{
			RightTxt->SetText(FText::FromString(bDarkMode
				? ShiftLoc::Pick(TEXT("SHADY MODE - [SHIFT] POLITE"), TEXT("腹黑模式 · [SHIFT] 回表态"))
				: ShiftLoc::Pick(TEXT("DRAG TO PLAY - [SHIFT] FLIP"), TEXT("拖牌应对 · [SHIFT] 切里态"))));
			RightTxt->SetColorAndOpacity(FSlateColor(bDarkMode ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::SteelHighlight()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(RightTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		}
	}

	static void EnsureCelebrationPoolsCreated(
		UWidgetTree* WidgetTree,
		UCanvasPanel* HostCanvas,
		FMainWidgetDockAuxState& Aux)
	{
		if (Aux.bCelebrationPoolsInitialized || !WidgetTree || !HostCanvas)
		{
			return;
		}
		Aux.bCelebrationPoolsInitialized = true;

		constexpr int32 SparkCount = 20;
		Aux.CelebrationSparks.Reset(SparkCount);
		for (int32 Idx = 0; Idx < SparkCount; ++Idx)
		{
			UBorder* Spark = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			if (!Spark) { continue; }
			Spark->SetVisibility(ESlateVisibility::Collapsed);
			Spark->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			if (UCanvasPanelSlot* SparkSlot = HostCanvas->AddChildToCanvas(Spark))
			{
				SparkSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
				SparkSlot->SetAlignment(FVector2D(0.5, 0.5));
				SparkSlot->SetAutoSize(false);
				SparkSlot->SetSize(FVector2D(8.0, 8.0));
				SparkSlot->SetPosition(FVector2D(-100.0, -100.0));
				SparkSlot->SetZOrder(38);
			}
			FPixelSparkParticle Particle;
			Particle.Widget = Spark;
			Aux.CelebrationSparks.Add(Particle);
		}

		constexpr int32 PopupCount = 6;
		Aux.FloatingGainPopups.Reset(PopupCount);
		for (int32 Idx = 0; Idx < PopupCount; ++Idx)
		{
			UBorder* PopupBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			UTextBlock* PopupTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			if (!PopupBox || !PopupTxt) { continue; }

			PopupTxt->SetJustification(ETextJustify::Center);
			PopupBox->SetContent(PopupTxt);
			PopupBox->SetVisibility(ESlateVisibility::Collapsed);
			PopupBox->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			if (UCanvasPanelSlot* PopSlot = HostCanvas->AddChildToCanvas(PopupBox))
			{
				PopSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
				PopSlot->SetAlignment(FVector2D(0.5, 0.5));
				PopSlot->SetAutoSize(true);
				PopSlot->SetPosition(FVector2D(-200.0, -200.0));
				PopSlot->SetZOrder(39);
			}

			FFloatingGainPopup Popup;
			Popup.Container = PopupBox;
			Popup.Label = PopupTxt;
			Aux.FloatingGainPopups.Add(Popup);
		}
	}

	static void SpawnPixelSparkBurst(
		FMainWidgetDockAuxState& Aux,
		const FVector2D& Origin,
		int32 Count,
		const TArray<FLinearColor>& Palette,
		float SpeedMin,
		float SpeedMax,
		float UpwardBias,
		float LifeMin = 0.55f,
		float LifeMax = 0.92f)
	{
		if (Aux.CelebrationSparks.IsEmpty() || Palette.IsEmpty())
		{
			return;
		}
		const int32 SpawnNum = FMath::Clamp(Count, 1, Aux.CelebrationSparks.Num());
		for (int32 i = 0; i < SpawnNum; ++i)
		{
			FPixelSparkParticle& P = Aux.CelebrationSparks[i];
			UBorder* Spark = P.Widget.Get();
			if (!Spark) { continue; }

			// 均匀扇形覆盖 + 少量随机扰动，呈现干净利落的像素礼花喷射
			const float BaseArc = (static_cast<float>(i) + 0.5f) / static_cast<float>(SpawnNum);
			const float AngleRad = FMath::Lerp(-PI * 0.94f, -PI * 0.06f, BaseArc) + FMath::FRandRange(-0.14f, 0.14f);
			const float Speed = FMath::FRandRange(SpeedMin, SpeedMax);
			const FLinearColor& Fill = Palette[i % Palette.Num()];
			const double PixelSize = (i % 3 == 0) ? 12.0 : ((i % 2 == 0) ? 10.0 : 8.0);
			const double PixelH = (i % 4 == 0) ? PixelSize * 0.65 : PixelSize;

			ApplyOutlinedPixelBorder(Spark, Fill, ShiftPixelStyle::BgDark(), 1.5f);
			if (UCanvasPanelSlot* SparkSlot = Cast<UCanvasPanelSlot>(Spark->Slot))
			{
				SparkSlot->SetSize(FVector2D(PixelSize, PixelH));
				SparkSlot->SetPosition(Origin);
			}

			P.Pos = Origin + FVector2D(FMath::FRandRange(-28.0f, 28.0f), FMath::FRandRange(-12.0f, 12.0f));
			P.Vel = FVector2D(FMath::Cos(AngleRad) * Speed, FMath::Sin(AngleRad) * Speed - UpwardBias);
			P.Gravity = FMath::FRandRange(430.0f, 640.0f);
			P.Drag = FMath::FRandRange(2.1f, 3.1f);
			P.Elapsed = 0.0f;
			P.Lifetime = FMath::FRandRange(LifeMin, LifeMax);
			P.BaseAngle = FMath::FRandRange(-45.0f, 45.0f);
			P.SpinSpeed = FMath::FRandRange(-260.0f, 260.0f);
			P.TwinklePhase = FMath::FRandRange(0.0f, 6.28f);
			P.bActive = true;

			Spark->SetRenderOpacity(1.0f);
			Spark->SetRenderScale(FVector2D(1.15, 1.15));
			Spark->SetRenderTransformAngle(P.BaseAngle);
			Spark->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}

	static void SpawnFloatingGainPopups(
		FMainWidgetDockAuxState& Aux,
		const UShiftGameSubsystem* Subsystem,
		const UShiftUIThemeDataAsset* Theme,
		const FVector2D& Origin,
		bool bIsBackfire,
		const FString& FallbackSuccessLabel,
		const FShiftStateAttribute* OverrideDelta = nullptr)
	{
		if (Aux.FloatingGainPopups.IsEmpty())
		{
			return;
		}

		struct FPopupSpec
		{
			FString Text;
			FLinearColor Bg;
			FLinearColor Border;
			FLinearColor TextColor;
			bool bNegative = false;
		};

		TArray<FPopupSpec> Specs;
		if (OverrideDelta || Subsystem)
		{
			const FShiftReplyChoice* ChosenPtr = (!OverrideDelta && Subsystem)
				? &Subsystem->GetActiveInteraction().ChosenResult
				: nullptr;
			const FShiftStateAttribute Delta = OverrideDelta
				? *OverrideDelta
				: ChosenPtr->ChoiceAttribute;

			if (Delta.KPI != 0)
			{
				const bool bPos = (Delta.KPI > 0);
				Specs.Add({
					FString::Printf(TEXT("KPI %+d!"), Delta.KPI),
					bPos ? ShiftPixelStyle::GreenDark() : ShiftPixelStyle::FromHex(TEXT("#6E1022")),
					bPos ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::Red(),
					bPos ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight(),
					!bPos
				});
			}
			if (Delta.Blame != 0)
			{
				const bool bPos = (Delta.Blame < 0);
				Specs.Add({
					ShiftLoc::IsEN()
						? FString::Printf(TEXT("BLAME %+d"), Delta.Blame)
						: FString::Printf(TEXT("黑锅 %+d"), Delta.Blame),
					bPos ? ShiftPixelStyle::SkyDark() : ShiftPixelStyle::FromHex(TEXT("#6E1022")),
					bPos ? ShiftPixelStyle::Mint() : ShiftPixelStyle::Red(),
					bPos ? ShiftPixelStyle::PureWhite() : ShiftPixelStyle::BrassHighlight(),
					!bPos
				});
			}
			if (Delta.Energy != 0)
			{
				const bool bPos = (Delta.Energy > 0);
				Specs.Add({
					ShiftLoc::IsEN()
						? FString::Printf(TEXT("SAN %+d"), Delta.Energy)
						: FString::Printf(TEXT("精力 %+d"), Delta.Energy),
					bPos ? ShiftPixelStyle::OceanDark() : ShiftPixelStyle::OrangeDark(),
					bPos ? ShiftPixelStyle::SkyLight() : ShiftPixelStyle::Orange(),
					bPos ? ShiftPixelStyle::SkyLight() : ShiftPixelStyle::OrangeLight(),
					!bPos
				});
			}
			if (ChosenPtr && ChosenPtr->ColleagueId != EShiftColleagueId::None && ChosenPtr->ColleagueBlameChange != 0)
			{
				const FString ColName = ShiftPixelWidgetUtils::GetColleagueFallbackShortName(ChosenPtr->ColleagueId);
				const bool bSoothe = (ChosenPtr->ColleagueBlameChange < 0);
				Specs.Add({
					ShiftLoc::IsEN()
						? FString::Printf(TEXT("%s %+d"), ColName.IsEmpty() ? TEXT("Peer") : *ColName, ChosenPtr->ColleagueBlameChange)
						: FString::Printf(TEXT("%s锅 %+d"), ColName.IsEmpty() ? TEXT("同事") : *ColName, ChosenPtr->ColleagueBlameChange),
					bSoothe ? ShiftPixelStyle::GreenDark() : ShiftPixelStyle::FromHex(TEXT("#4A1248")),
					bSoothe ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassGold(),
					bSoothe ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight(),
					false
				});
			}

			// [3B-1] KPI 溢出转化专属飘字（优先消锅 / 结转明日开局 KPI）
			if (Subsystem && !OverrideDelta)
			{
				const int32 OverflowBlame = Subsystem->GetLastKPIOverflowBlameReduced();
				if (OverflowBlame > 0)
				{
					Specs.Add({
						ShiftLoc::IsEN()
							? FString::Printf(TEXT("KPI OVERFLOW BLAME -%d!"), OverflowBlame)
							: FString::Printf(TEXT("KPI溢出 消锅-%d!"), OverflowBlame),
						ShiftPixelStyle::SkyDark(),
						ShiftPixelStyle::BrassGold(),
						ShiftPixelStyle::Mint(),
						false
					});
				}
				const int32 OverflowCarry = Subsystem->GetLastKPIOverflowCarriedNextDay();
				if (OverflowCarry > 0)
				{
					Specs.Add({
						ShiftLoc::IsEN()
							? FString::Printf(TEXT("KPI OVERFLOW NEXT DAY +%d!"), OverflowCarry)
							: FString::Printf(TEXT("KPI溢出 明日+%d!"), OverflowCarry),
						ShiftPixelStyle::GreenDark(),
						ShiftPixelStyle::BrassHighlight(),
						ShiftPixelStyle::BrassHighlight(),
						false
					});
				}
			}
		}

		if (Specs.IsEmpty())
		{
			const FString CleanFallback = ShiftPixelWidgetUtils::SanitizePixelString(FallbackSuccessLabel);
			if (!bIsBackfire)
			{
				Specs.Add({
					CleanFallback.IsEmpty() ? ShiftLoc::Str(TEXT("NICE CLEAR!"), TEXT("漂亮过关！")) : CleanFallback,
					ShiftPixelStyle::GreenDark(),
					ShiftPixelStyle::BrassGold(),
					ShiftPixelStyle::BrassHighlight(),
					false
				});
			}
			else if (!CleanFallback.IsEmpty())
			{
				Specs.Add({
					CleanFallback,
					ShiftPixelStyle::FromHex(TEXT("#6E1022")),
					ShiftPixelStyle::Red(),
					ShiftPixelStyle::BrassHighlight(),
					true
				});
			}
		}

		const UObject* FontAsset = Theme ? Theme->GetActivePixelFont() : nullptr;
		const int32 ActiveCount = FMath::Min(Specs.Num(), Aux.FloatingGainPopups.Num());
		for (int32 i = 0; i < Aux.FloatingGainPopups.Num(); ++i)
		{
			FFloatingGainPopup& Slot = Aux.FloatingGainPopups[i];
			UBorder* Box = Slot.Container.Get();
			UTextBlock* Txt = Slot.Label.Get();
			if (!Box || !Txt) { continue; }

			if (i >= ActiveCount)
			{
				Slot.bActive = false;
				Box->SetVisibility(ESlateVisibility::Collapsed);
				continue;
			}

			const FPopupSpec& Spec = Specs[i];
			const double SpreadX = (ActiveCount > 1)
				? (static_cast<double>(i) - 0.5 * static_cast<double>(ActiveCount - 1)) * 138.0
				: 0.0;

			ApplyOutlinedPixelBorder(Box, Spec.Bg, Spec.Border, 2.5f);
			Box->SetPadding(FMargin(14.0f, 5.0f, 14.0f, 5.0f));
			Txt->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Spec.Text)));
			Txt->SetColorAndOpacity(FSlateColor(Spec.TextColor));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(2.0f, 2.0f));
			FSlateFontInfo FontInfo = Txt->GetFont();
			FontInfo.OutlineSettings.OutlineSize = 2;
			FontInfo.OutlineSettings.OutlineColor = ShiftPixelStyle::BgDark();
			Txt->SetFont(FontInfo);

			Slot.StartPos = Origin + FVector2D(SpreadX, static_cast<double>(i % 2) * -14.0);
			Slot.RiseDistance = Spec.bNegative ? -48.0f : 72.0f;
			Slot.Elapsed = 0.0f;
			Slot.Lifetime = 1.68f;
			Slot.Delay = 0.065f * static_cast<float>(i);
			Slot.bNegative = Spec.bNegative;
			Slot.bActive = true;

			if (UCanvasPanelSlot* PopSlot = Cast<UCanvasPanelSlot>(Box->Slot))
			{
				PopSlot->SetPosition(Slot.StartPos);
			}
			Box->SetRenderOpacity(0.0f);
			Box->SetRenderScale(FVector2D(0.45, 0.45));
			Box->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}

	static void UpdateCelebrationVFX(FMainWidgetDockAuxState& Aux, float InDeltaTime)
	{
		for (FPixelSparkParticle& P : Aux.CelebrationSparks)
		{
			if (!P.bActive) { continue; }
			UBorder* Spark = P.Widget.Get();
			if (!Spark) { P.bActive = false; continue; }

			P.Elapsed += InDeltaTime;
			if (P.Elapsed >= P.Lifetime)
			{
				P.bActive = false;
				Spark->SetVisibility(ESlateVisibility::Collapsed);
				continue;
			}

			const float Damp = FMath::Max(0.0f, 1.0f - P.Drag * InDeltaTime);
			P.Vel.X *= Damp;
			P.Vel.Y = P.Vel.Y * Damp + P.Gravity * InDeltaTime;
			P.Pos += P.Vel * InDeltaTime;

			const float T = P.Elapsed / FMath::Max(0.01f, P.Lifetime);
			const float Fade = (T < 0.62f) ? 1.0f : FMath::Clamp(1.0f - (T - 0.62f) / 0.38f, 0.0f, 1.0f);
			const float Twinkle = 0.80f + 0.25f * FMath::Sin(P.Elapsed * 24.0f + P.TwinklePhase);
			const float Scale = FMath::Lerp(1.15f, 0.45f, T * T) * Twinkle;

			if (UCanvasPanelSlot* SparkSlot = Cast<UCanvasPanelSlot>(Spark->Slot))
			{
				SparkSlot->SetPosition(FVector2D(FMath::RoundToDouble(P.Pos.X), FMath::RoundToDouble(P.Pos.Y)));
			}
			Spark->SetRenderScale(FVector2D(Scale, Scale));
			Spark->SetRenderTransformAngle(P.BaseAngle + P.SpinSpeed * P.Elapsed);
			Spark->SetRenderOpacity(Fade);
		}

		for (FFloatingGainPopup& Pop : Aux.FloatingGainPopups)
		{
			if (!Pop.bActive) { continue; }
			UBorder* Box = Pop.Container.Get();
			if (!Box) { Pop.bActive = false; continue; }

			if (Pop.Delay > 0.0f)
			{
				Pop.Delay = FMath::Max(0.0f, Pop.Delay - InDeltaTime);
				continue;
			}

			Pop.Elapsed += InDeltaTime;
			if (Pop.Elapsed >= Pop.Lifetime)
			{
				Pop.bActive = false;
				Box->SetVisibility(ESlateVisibility::Collapsed);
				continue;
			}

			const float T = Pop.Elapsed / FMath::Max(0.01f, Pop.Lifetime);
			const float MoveEase = 1.0f - FMath::Pow(1.0f - T, 2.4f);
			const FVector2D CurPos(
				Pop.StartPos.X,
				Pop.StartPos.Y - static_cast<double>(Pop.RiseDistance) * static_cast<double>(MoveEase));

			float Scale = 1.0f;
			if (T < 0.16f)
			{
				const float K = T / 0.16f;
				Scale = FMath::Lerp(0.42f, 1.34f, 1.0f - FMath::Pow(1.0f - K, 2.5f));
			}
			else if (T < 0.32f)
			{
				const float K = (T - 0.16f) / 0.16f;
				Scale = FMath::Lerp(1.34f, 1.0f, K);
			}

			const float Opacity = (T < 0.74f)
				? FMath::Clamp(T / 0.07f, 0.0f, 1.0f)
				: FMath::Clamp(1.0f - (T - 0.74f) / 0.26f, 0.0f, 1.0f);

			if (UCanvasPanelSlot* PopSlot = Cast<UCanvasPanelSlot>(Box->Slot))
			{
				PopSlot->SetPosition(FVector2D(FMath::RoundToDouble(CurPos.X), FMath::RoundToDouble(CurPos.Y)));
			}
			Box->SetRenderScale(FVector2D(Scale, Scale));
			Box->SetRenderOpacity(Opacity);
		}
	}

	static void StopCelebrationVFXImmediate(FMainWidgetDockAuxState& Aux)
	{
		for (FPixelSparkParticle& P : Aux.CelebrationSparks)
		{
			P.bActive = false;
			if (UBorder* Spark = P.Widget.Get())
			{
				Spark->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		for (FFloatingGainPopup& Pop : Aux.FloatingGainPopups)
		{
			Pop.bActive = false;
			if (UBorder* Box = Pop.Container.Get())
			{
				Box->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}

	static void SetVisibilityIfChanged(UWidget* Widget, ESlateVisibility NewVisibility)
	{
		if (Widget && Widget->GetVisibility() != NewVisibility)
		{
			Widget->SetVisibility(NewVisibility);
		}
	}

	static void SetRenderOpacityIfChanged(UWidget* Widget, float NewOpacity)
	{
		if (Widget && !FMath::IsNearlyEqual(Widget->GetRenderOpacity(), NewOpacity, 0.004f))
		{
			Widget->SetRenderOpacity(NewOpacity);
		}
	}

	static void ApplyCanvasSlotIfChanged(
		UCanvasPanelSlot* CanvasSlot,
		const FAnchors& TargetAnchors,
		const FVector2D& TargetAlignment,
		bool bTargetAutoSize,
		const FVector2D& TargetPos,
		int32 TargetZOrder,
		const FVector2D* TargetSize = nullptr)
	{
		if (!CanvasSlot) { return; }
		const FAnchors CurAnchors = CanvasSlot->GetAnchors();
		if (!CurAnchors.Minimum.Equals(TargetAnchors.Minimum, 0.001) ||
			!CurAnchors.Maximum.Equals(TargetAnchors.Maximum, 0.001))
		{
			CanvasSlot->SetAnchors(TargetAnchors);
		}
		if (!CanvasSlot->GetAlignment().Equals(TargetAlignment, 0.001))
		{
			CanvasSlot->SetAlignment(TargetAlignment);
		}
		if (CanvasSlot->GetAutoSize() != bTargetAutoSize)
		{
			CanvasSlot->SetAutoSize(bTargetAutoSize);
		}
		if (TargetSize && !CanvasSlot->GetSize().Equals(*TargetSize, 0.5))
		{
			CanvasSlot->SetSize(*TargetSize);
		}
		if (!CanvasSlot->GetPosition().Equals(TargetPos, 0.25))
		{
			CanvasSlot->SetPosition(TargetPos);
		}
		if (CanvasSlot->GetZOrder() != TargetZOrder)
		{
			CanvasSlot->SetZOrder(TargetZOrder);
		}
	}

	static FVector2D ResolveWidgetCanvasSize(UWidget* Widget, const FVector2D& FallbackSize)
	{
		if (!Widget) { return FallbackSize; }
		FVector2D Size = Widget->GetCachedGeometry().GetLocalSize();
		if (Size.X < 4.0 || Size.Y < 4.0)
		{
			Size = Widget->GetDesiredSize();
			if (Size.X < 4.0 || Size.Y < 4.0)
			{
				Widget->ForceLayoutPrepass();
				Size = Widget->GetDesiredSize();
			}
		}
		return FVector2D(Size.X >= 4.0 ? Size.X : FallbackSize.X, Size.Y >= 4.0 ? Size.Y : FallbackSize.Y);
	}

	static void PlaceCanvasWidget(UWidget* Widget, const FVector2D& CanvasPos, const FVector2D& Alignment)
	{
		if (UCanvasPanelSlot* CanvasSlot = Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr)
		{
			const FAnchors ZeroAnchors(0.0f, 0.0f, 0.0f, 0.0f);
			const FAnchors CurAnchors = CanvasSlot->GetAnchors();
			if (!CurAnchors.Minimum.Equals(ZeroAnchors.Minimum, 0.001) ||
				!CurAnchors.Maximum.Equals(ZeroAnchors.Maximum, 0.001))
			{
				CanvasSlot->SetAnchors(ZeroAnchors);
			}
			if (!CanvasSlot->GetAutoSize())
			{
				CanvasSlot->SetAutoSize(true);
			}
			if (!CanvasSlot->GetAlignment().Equals(Alignment, 0.001))
			{
				CanvasSlot->SetAlignment(Alignment);
			}
			if (!CanvasSlot->GetPosition().Equals(CanvasPos, 0.25))
			{
				CanvasSlot->SetPosition(CanvasPos);
			}
		}
	}
}

void UShiftMainWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ResolveAndInjectTheme();
	CacheSceneStageActors(true);

	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->OnStateChanged.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemStateChanged);
		Subsystem->OnFaceModeChanged.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFaceModeChanged);
		Subsystem->OnFeedbackTriggered.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFeedback);
		Subsystem->OnFeedbackCueTriggered.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFeedbackCue);
		Subsystem->OnFeedbackCleared.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFeedbackCleared);
		Subsystem->OnPauseStateChanged.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemPauseStateChanged);
		Subsystem->OnSettingsChanged.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemSettingsChanged);
		Subsystem->OnTutorialNudge.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemTutorialNudge);
	}
	if (Panel_HandTray)
	{
		Panel_HandTray->OnCardHoverTargetChanged.RemoveAll(this);
		Panel_HandTray->OnCardHoverTargetChanged.AddUObject(this, &UShiftMainWidget::HandleCardHoverTargetChanged);
		Panel_HandTray->OnBlurredCardClicked.RemoveAll(this);
		Panel_HandTray->OnBlurredCardClicked.AddUObject(this, &UShiftMainWidget::RequestResetLookAround);
	}

	EnsureTopMenuButtonCreated();
	RefreshAllUI();
}

void UShiftMainWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StageShakeTimerHandle);
		World->GetTimerManager().ClearTimer(MismatchClearTimerHandle);
		World->GetTimerManager().ClearTimer(BackfireWobbleTimerHandle);
	}
	ActiveShakeStep = 0;
	ActiveShakeCue = EShiftFeedbackCue::None;
	StopFlyingReplyImmediate(false);
	StopCardSlamFlightImmediate();
	HideAllDragAimDots();
	for (const TPair<EShiftColleagueId, TWeakObjectPtr<AShiftColleagueSpotActor>>& Pair : CachedColleagueSpots)
	{
		if (AShiftColleagueSpotActor* Spot = Pair.Value.Get())
		{
			Spot->SetAimedTarget(false);
		}
	}

	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->OnStateChanged.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemStateChanged);
		Subsystem->OnFaceModeChanged.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFaceModeChanged);
		Subsystem->OnFeedbackTriggered.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFeedback);
		Subsystem->OnFeedbackCueTriggered.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFeedbackCue);
		Subsystem->OnFeedbackCleared.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFeedbackCleared);
		Subsystem->OnPauseStateChanged.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemPauseStateChanged);
		Subsystem->OnSettingsChanged.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemSettingsChanged);
		Subsystem->OnTutorialNudge.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemTutorialNudge);
	}
	if (Btn_TopMenuToggle)
	{
		Btn_TopMenuToggle->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnTopMenuToggleClicked);
	}
	if (RuntimeTitleOverlayWidget)
	{
		RuntimeTitleOverlayWidget->OnOpenManualRequested.RemoveAll(this);
		RuntimeTitleOverlayWidget->OnOpenSettingsRequested.RemoveAll(this);
	}
	if (Panel_HandTray)
	{
		Panel_HandTray->OnCardHoverTargetChanged.RemoveAll(this);
		Panel_HandTray->OnBlurredCardClicked.RemoveAll(this);
	}
	if (AShiftOfficeStageActor* StageActor = CachedStageActor.Get())
	{
		StageActor->SetEdgePanBlockedByUI(false);
		StageActor->SetDraggingCard(false);
	}

	ShiftMainWidgetInternal::GMainWidgetDockAuxMap.Remove(this);

	Super::NativeDestruct();
}

void UShiftMainWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (ActorRescanCooldown > 0.0f) { ActorRescanCooldown = FMath::Max(0.0f, ActorRescanCooldown - InDeltaTime); }
	else if (!CachedStageActor.IsValid() || CachedColleagueSpots.Num() < 3)
	{
		CacheSceneStageActors(false);
		ActorRescanCooldown = 1.0f;
	}

	if (AShiftOfficeStageActor* StageActor = CachedStageActor.Get())
	{
		const bool bIsDraggingCard = FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping();
		const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		const bool bCanDragPlay = bIsDraggingCard && Subsystem && (Subsystem->GetFlowState() == EShiftFlowState::HandReady);
		SetDragOverlayActive(bCanDragPlay);

		// 巡视环顾中（或指针已进入 StageActor 底缘热区 EdgePanZoneY 时）放行边缘巡视，彻底解决贴底手牌/底板卡住向下看视角或抬头后无法低头回看的问题
		const bool bInInspectLookAround = (CurrentInspectUIAlpha > 0.05f) || StageActor->IsLookingAround();
		bool bPointerAtBottomRim = false;
		if (const APlayerController* OwningPC = GetOwningPlayer())
		{
			int32 ViewW = 0;
			int32 ViewH = 0;
			float MouseX = 0.0f;
			float MouseY = 0.0f;
			OwningPC->GetViewportSize(ViewW, ViewH);
			if (ViewW > 0 && ViewH > 0 && OwningPC->GetMousePosition(MouseX, MouseY))
			{
				const float NormY = MouseY / static_cast<float>(ViewH);
				const float SafeZoneY = FMath::Clamp(StageActor->EdgePanZoneY, 0.02f, 0.20f);
				bPointerAtBottomRim = (NormY >= (1.0f - SafeZoneY) && NormY <= 1.0f);
			}
		}

		const bool bInMorningStoryNow = Subsystem && (Subsystem->GetFlowState() == EShiftFlowState::MorningStory);
		const bool bTutorialSpotlightNow = Subsystem && Subsystem->IsTutorialSpotlightActive() && !Subsystem->IsGamePaused();
		if ((bTutorialSpotlightNow || bInMorningStoryNow) && StageActor->IsLookingAround())
		{
			StageActor->ResetLookAround(false);
		}

		const bool bHoverInteractive =
			bInMorningStoryNow ||
			bTutorialSpotlightNow ||
			(RuntimeTutorialOverlayWidget && RuntimeTutorialOverlayWidget->IsPointerHoveringTutorialControls()) ||
			(Subsystem && (Subsystem->GetFlowState() == EShiftFlowState::DailyDraft ||
				Subsystem->GetFlowState() == EShiftFlowState::TitleScreen ||
				Subsystem->IsGamePaused())) ||
			(RuntimeSystemOverlayWidget && RuntimeSystemOverlayWidget->IsOverlayOpen()) ||
			(Btn_TopMenuToggle && Btn_TopMenuToggle->IsVisible() && Btn_TopMenuToggle->IsHovered()) ||
			(!bInInspectLookAround && (
				IsAnyActivePerkBadgeHovered() ||
				(!bPointerAtBottomRim && Panel_HandTray && Panel_HandTray->IsAnyInteractiveControlHovered()) ||
				(Panel_BottomDock && Panel_BottomDock->IsShiftButtonHovered()) ||
				(Panel_ChoiceDeck && Panel_ChoiceDeck->IsVisible() && Panel_ChoiceDeck->IsPointerHoveringControls())));
		StageActor->SetEdgePanBlockedByUI(bHoverInteractive);
		StageActor->SetDraggingCard(bIsDraggingCard);

		const float TargetInspectAlpha = StageActor->GetLookAroundAlpha();
		if (!FMath::IsNearlyEqual(CurrentInspectUIAlpha, TargetInspectAlpha, 0.002f))
		{
			CurrentInspectUIAlpha = TargetInspectAlpha;
			ApplyInspectUIVisuals();
		}
	}
	else
	{
		const bool bIsDraggingCard = FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping();
		const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		SetDragOverlayActive(bIsDraggingCard && Subsystem && (Subsystem->GetFlowState() == EShiftFlowState::HandReady));
	}

	UpdateActivePerkTooltipHover();

	// [V4.4] 右上角暂停菜单键与系统/设置/手册弹窗动态按钮悬停音效驱动
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(
		this,
		RuntimeTheme.Get(),
		Btn_TopMenuToggle,
		bLogicalTopMenuVisible && (!RuntimeSystemOverlayWidget || !RuntimeSystemOverlayWidget->IsOverlayOpen()),
		1.02f);
	if (RuntimeSystemOverlayWidget)
	{
		ShiftPixelWidgetUtils::TickTrackedHoverButtons(
			this,
			RuntimeTheme.Get(),
			RuntimeSystemOverlayWidget.Get(),
			RuntimeSystemOverlayWidget->IsOverlayOpen());
	}

	// 底部负面状态条「放大后缩小」弹入动效、选卡聚光焦点压暗与 2D 庆贺粒子更新
	{
		ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
		const double NowSec = GetWorld() ? GetWorld()->GetRealTimeSeconds() : FPlatformTime::Seconds();

		// [V4 B方案] 动态聚光压暗幕布平滑过渡（选卡压暗背景、巡视环顾/弹窗自动抬亮）
		if (UImage* SpotlightImg = Aux.SpotlightScrimImage.Get())
		{
			const UShiftGameSubsystem* SubNow = GetShiftSubsystem();
			const EShiftFlowState FlowNow = SubNow ? SubNow->GetFlowState() : EShiftFlowState::HandReady;
			const bool bDarkNow = SubNow && SubNow->IsDarkFaceMode();
			float TargetSpotlight = 0.0f;
			if (FlowNow == EShiftFlowState::HandReady)
			{
				TargetSpotlight = FMath::Clamp(1.0f - CurrentInspectUIAlpha, 0.0f, 1.0f) * (bDarkNow ? 0.65f : 1.0f);
			}
			else if (FlowNow == EShiftFlowState::ShiftChoosing)
			{
				TargetSpotlight = bDarkNow ? 0.45f : 0.62f;
			}
			else if (FlowNow == EShiftFlowState::ShiftResult)
			{
				TargetSpotlight = 0.25f;
			}

			if (!FMath::IsNearlyEqual(Aux.CurrentSpotlightAlpha, TargetSpotlight, 0.004f))
			{
				Aux.CurrentSpotlightAlpha = FMath::FInterpTo(Aux.CurrentSpotlightAlpha, TargetSpotlight, InDeltaTime, 8.5f);
				if (FMath::Abs(Aux.CurrentSpotlightAlpha - TargetSpotlight) < 0.006f)
				{
					Aux.CurrentSpotlightAlpha = TargetSpotlight;
				}
			}

			if (Aux.CurrentSpotlightAlpha <= 0.01f)
			{
				ShiftMainWidgetInternal::SetVisibilityIfChanged(SpotlightImg, ESlateVisibility::Collapsed);
			}
			else
			{
				ShiftMainWidgetInternal::SetVisibilityIfChanged(SpotlightImg, ESlateVisibility::HitTestInvisible);
				ShiftMainWidgetInternal::SetRenderOpacityIfChanged(SpotlightImg, Aux.CurrentSpotlightAlpha);
			}
		}

		if (UBorder* RightLed = Aux.HeaderRightLed.Get(); RightLed && Aux.bLogicalBackingBoardVisible && RightLed->IsVisible())
		{
			const float LedSpeed = Aux.bLastBackingDarkMode ? 5.2f : 2.2f;
			const float LedPulse = 0.55f + 0.45f * FMath::Sin(static_cast<float>(NowSec) * LedSpeed);
			ShiftMainWidgetInternal::SetRenderOpacityIfChanged(RightLed, LedPulse);
		}
		if (UBorder* DebuffDock = Aux.DebuffDockContainer.Get())
		{
			if (Aux.bLogicalDebuffDockVisible && CurrentInspectUIAlpha <= 0.05f)
			{
				constexpr float PopTotalDur = 0.96f;
				constexpr float PopUpDur = 0.24f;
				constexpr float PopHoldDur = 0.18f;
				constexpr float PopDownDur = 0.54f;
				if (Aux.DebuffPopRemaining > 0.0f)
				{
					Aux.DebuffPopRemaining = FMath::Max(0.0f, Aux.DebuffPopRemaining - InDeltaTime);
					const float Elapsed = PopTotalDur - Aux.DebuffPopRemaining;
					float Scale = 1.0f;
					float LiftY = 0.0f;
					if (Elapsed < PopUpDur)
					{
						const float T = Elapsed / PopUpDur;
						const float Ease = 1.0f - FMath::Pow(1.0f - T, 2.5f);
						Scale = FMath::Lerp(0.60f, 1.40f, Ease);
						LiftY = -7.0f * Ease;
					}
					else if (Elapsed < PopUpDur + PopHoldDur)
					{
						Scale = 1.40f;
						LiftY = -7.0f;
					}
					else
					{
						const float T = FMath::Clamp((Elapsed - PopUpDur - PopHoldDur) / PopDownDur, 0.0f, 1.0f);
						const float Smooth = FMath::InterpEaseInOut(0.0f, 1.0f, T, 2.0f);
						const float Undershoot = FMath::Sin(T * PI) * -0.05f;
						Scale = FMath::Lerp(1.40f, 1.0f, Smooth) + Undershoot;
						LiftY = FMath::Lerp(-7.0f, 0.0f, Smooth);
					}
					DebuffDock->SetRenderScale(FVector2D(Scale, Scale));
					DebuffDock->SetRenderTranslation(FVector2D(0.0, LiftY));
					DebuffDock->SetContentColorAndOpacity(FLinearColor(1.24f, 1.06f, 1.04f, 1.0f));
				}
				else
				{
					const float Pulse = 0.5f + 0.5f * FMath::Sin(static_cast<float>(NowSec) * 3.8f);
					const float BreathScale = FMath::Lerp(1.0f, 1.035f, Pulse);
					DebuffDock->SetRenderScale(FVector2D(BreathScale, BreathScale));
					DebuffDock->SetRenderTranslation(FVector2D(0.0, -1.5 * Pulse));
					DebuffDock->SetContentColorAndOpacity(FMath::Lerp(
						FLinearColor::White,
						FLinearColor(1.20f, 1.04f, 0.96f, 1.0f),
						Pulse * 0.45f));
				}
			}
		}

		ShiftMainWidgetInternal::UpdateCelebrationVFX(Aux, InDeltaTime);
	}

	// [V5] 二段 [SHIFT] 拍桌顿帧（Hitstop）：命中瞬间 55ms/30ms 短暂凝滞 2D 动效与粒子，爆发时力量感倍增
	if (UIHitstopRemaining > 0.0f)
	{
		UIHitstopRemaining = FMath::Max(0.0f, UIHitstopRemaining - InDeltaTime);
		UpdateWorldProjectedWidgets();
		return;
	}

	UpdateShiftChargeFeedback(GetShiftSubsystem(), InDeltaTime);
	UpdateComboBadgeAnim(InDeltaTime);
	UpdateActiveDragTactileFeedback(InDeltaTime);
	UpdateCardSlamFlightAnim(InDeltaTime);
	UpdateWidgetPopAnim(InDeltaTime);
	UpdateFlyingReplyAnim(InDeltaTime);
	ShiftPixelWidgetUtils::TickSmoothReplyUnfoldAnims(InDeltaTime);
	ShiftPixelWidgetUtils::TickSmoothDialogueExpandAnims(InDeltaTime);
	UpdateWorldProjectedWidgets();
	UpdateTutorialOverlay(InDeltaTime);
}

FReply UShiftMainWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::MiddleMouseButton && CurrentInspectUIAlpha > 0.05f)
	{
		RequestResetLookAround();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UShiftMainWidget::RefreshAllUI()
{
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!Subsystem) { return; }
	if (!RuntimeTheme) { ResolveAndInjectTheme(); }
	CacheSceneStageActors(false);

	const EShiftFlowState PrevFlowState = LastObservedFlowState;
	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	LastObservedFlowState = FlowState;
	if (FlowState != EShiftFlowState::ShiftResult)
	{
		StopFlyingReplyImmediate(false);
	}
	const bool bInTitleScreen = (FlowState == EShiftFlowState::TitleScreen);
	const bool bInMorningStory = !bInTitleScreen && (FlowState == EShiftFlowState::MorningStory);
	const bool bShowModal = !bInTitleScreen && (FlowState == EShiftFlowState::ModalPopup);
	const bool bShowDraft = !bInTitleScreen && (FlowState == EShiftFlowState::DailyDraft);
	const bool bShowHandTray = !bInTitleScreen && (FlowState == EShiftFlowState::HandReady || FlowState == EShiftFlowState::ModalPopup);
	bLogicalChoiceDeckVisible = !bInTitleScreen && (FlowState == EShiftFlowState::ShiftChoosing || FlowState == EShiftFlowState::ShiftResult);
	bLogicalTopMenuVisible = !bInTitleScreen;

	EnsureTopMenuButtonCreated();
	if (Btn_TopMenuToggle)
	{
		Btn_TopMenuToggle->SetVisibility(bLogicalTopMenuVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		const bool bMenuDark = Subsystem->IsDarkFaceMode() || (bInMorningStory && Subsystem->IsMorningDarkThoughtActive());
		RefreshTopMenuButtonChrome(bMenuDark);
	}
	RefreshComboBadge(Subsystem);

	if (Panel_StatusBar)
	{
		Panel_StatusBar->SetVisibility(bInTitleScreen ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		if (!bInTitleScreen)
		{
			Panel_StatusBar->RefreshFromSubsystem(Subsystem);
		}
	}
	RefreshActivePerksBar(Subsystem);
	RefreshDialogueChannel(Subsystem);

	if (FlowState != EShiftFlowState::HandReady ||
		Subsystem->IsMismatchBeatActive() ||
		Subsystem->GetEventReactionText().IsEmpty())
	{
		HideMismatchPopup();
	}

	if (Panel_ChoiceDeck)
	{
		Panel_ChoiceDeck->SetVisibility(bLogicalChoiceDeckVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (bLogicalChoiceDeckVisible)
		{
			Panel_ChoiceDeck->RefreshFromSubsystem(Subsystem, bLogicalDesktopIMVisible);
			if (PrevFlowState != EShiftFlowState::ShiftChoosing && FlowState == EShiftFlowState::ShiftChoosing)
			{
				TriggerWidgetPop(Panel_ChoiceDeck, 0.86f, 1.05f, 0.19f);
			}
		}
	}
	if (Panel_HandTray)
	{
		Panel_HandTray->RefreshFromSubsystem(Subsystem);
		Panel_HandTray->SetVisibility(bShowHandTray ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		HoveredCardTargetColleague = (FlowState == EShiftFlowState::HandReady)
			? Panel_HandTray->GetCurrentHoveredTargetColleague()
			: EShiftColleagueId::None;
	}
	else { HoveredCardTargetColleague = EShiftColleagueId::None; }

	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsDragDropping())
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
	}

	RefreshAllColleagueBadges(Subsystem);
	RefreshDarkModeChrome(Subsystem);

	if (Panel_ModalOverlay)
	{
		Panel_ModalOverlay->SetVisibility(bShowModal ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShowModal) { Panel_ModalOverlay->RefreshFromSubsystem(Subsystem); }
	}

	if (UShiftDailyDraftWidget* DraftWidget = bShowDraft ? EnsureDailyDraftWidgetCreated() : (Panel_DailyDraft ? Panel_DailyDraft.Get() : RuntimeDailyDraftWidget.Get()))
	{
		DraftWidget->SetVisibility(bShowDraft ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShowDraft)
		{
			DraftWidget->RefreshFromSubsystem(Subsystem);
			if (PrevFlowState != EShiftFlowState::DailyDraft)
			{
				TriggerWidgetPop(DraftWidget, 0.94f, 1.02f, 0.18f);
			}
		}
	}

	// 每日 09:00 早会小剧场 AVG 覆盖层（仅 MorningStory 且未暂停时显现，同步触发在座发言同事立牌微弹跳）
	const bool bShowMorningStoryOverlay = bInMorningStory && !Subsystem->IsGamePaused();
	if (UShiftMorningStoryWidget* StoryWidget = bShowMorningStoryOverlay ? EnsureMorningStoryWidgetCreated() : RuntimeMorningStoryWidget.Get())
	{
		StoryWidget->SetVisibility(bShowMorningStoryOverlay ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (bShowMorningStoryOverlay)
		{
			StoryWidget->RefreshFromSubsystem(Subsystem);
			if (PrevFlowState != EShiftFlowState::MorningStory)
			{
				TriggerWidgetPop(StoryWidget, 0.97f, 1.0f, 0.20f);
			}
		}
	}
	if (bInMorningStory)
	{
		const int32 CurDayIdx = Subsystem->GetDayIndex();
		const int32 CurLineIdx = Subsystem->GetMorningStoryLineIndex();
		if (CurDayIdx != LastMorningBounceDayIndex || CurLineIdx != LastMorningBounceLineIndex)
		{
			LastMorningBounceDayIndex = CurDayIdx;
			LastMorningBounceLineIndex = CurLineIdx;
			FShiftMorningLineDefinition CurLine;
			if (Subsystem->GetCurrentMorningLine(CurLine))
			{
				EShiftColleagueId SpeakColId = EShiftColleagueId::None;
				if (CurLine.Speaker == EShiftMorningSpeaker::Li)         { SpeakColId = EShiftColleagueId::Li; }
				else if (CurLine.Speaker == EShiftMorningSpeaker::Zhang) { SpeakColId = EShiftColleagueId::Zhang; }
				else if (CurLine.Speaker == EShiftMorningSpeaker::Chen)  { SpeakColId = EShiftColleagueId::Chen; }

				if (SpeakColId != EShiftColleagueId::None && !Subsystem->GetColleagueState(SpeakColId).bIsLeaves)
				{
					if (AShiftColleagueSpotActor* Spot = FindColleagueSpot(SpeakColId))
					{
						Spot->TriggerTalkBounce();
					}
				}
			}
		}
	}
	else
	{
		LastMorningBounceDayIndex = INDEX_NONE;
		LastMorningBounceLineIndex = INDEX_NONE;
	}

	// 开始标题界面覆盖层（仅 TitleScreen 显示，与 3D 实时办公室无缝衔接）
	if (UShiftTitleOverlayWidget* TitleWidget = bInTitleScreen ? EnsureTitleOverlayWidgetCreated() : RuntimeTitleOverlayWidget.Get())
	{
		TitleWidget->SetVisibility(bInTitleScreen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (bInTitleScreen)
		{
			TitleWidget->RefreshFromSubsystem(Subsystem);
			if (PrevFlowState != EShiftFlowState::TitleScreen)
			{
				TriggerWidgetPop(TitleWidget, 0.97f, 1.0f, 0.20f);
			}
		}
	}
	if (!bInTitleScreen && PrevFlowState == EShiftFlowState::TitleScreen)
	{
		if (RuntimeSystemOverlayWidget && RuntimeSystemOverlayWidget->IsOverlayOpen())
		{
			RuntimeSystemOverlayWidget->CloseOverlay();
		}
		if (RuntimeTheme)
		{
			RuntimeTheme->PlaySoundSlot2D(this, RuntimeTheme->SFX_UIConfirm, 0.88f, 1.04f);
		}
	}
	else if (bInTitleScreen && RuntimeSystemOverlayWidget && RuntimeSystemOverlayWidget->GetCurrentMode() == EShiftSystemOverlayMode::Pause)
	{
		RuntimeSystemOverlayWidget->CloseOverlay();
	}

	ApplyInspectUIVisuals();
	UpdateWorldProjectedWidgets();
	UpdateTutorialOverlay(0.0f);

	// 刚进入二段结果揭晓态时，发射「发送短信 / 话语飞向在座同事」过渡气泡，落位后再点亮对话区蓝/红回话泡
	if (FlowState == EShiftFlowState::ShiftResult && PrevFlowState != EShiftFlowState::ShiftResult)
	{
		StartFlyingReplyTransition(Subsystem);
	}

	// [V4.3] 模态弹窗、每日锦囊选择与桌面职聊 IM 来信音效（去重且同时覆盖鼠标与快捷键操作）
	const EShiftModalType CurrentModalType = bShowModal ? Subsystem->GetModalData().ModalType : EShiftModalType::None;
	const FName CurrentEventId = Subsystem->GetCurrentEvent().EventId;
	if (!bAudioStateInitialized)
	{
		bAudioStateInitialized = true;
		LastAudioModalType = CurrentModalType;
		if (FlowState == EShiftFlowState::HandReady && bLogicalDesktopIMVisible)
		{
			LastNotifiedIMEventId = CurrentEventId;
		}
	}
	else if (RuntimeTheme)
	{
		if (bShowModal && CurrentModalType != LastAudioModalType)
		{
			RuntimeTheme->PlayModalOpenSFX(this, CurrentModalType);
		}
		else if (!bShowModal && PrevFlowState == EShiftFlowState::ModalPopup)
		{
			RuntimeTheme->PlaySoundSlot2D(this, RuntimeTheme->SFX_UIConfirm, 0.78f, 1.0f);
		}
		else if (!bShowDraft && PrevFlowState == EShiftFlowState::DailyDraft)
		{
			RuntimeTheme->PlaySoundSlot2D(this, RuntimeTheme->SFX_UIConfirm, 0.90f, 1.08f);
		}

		if (FlowState == EShiftFlowState::HandReady &&
			bLogicalDesktopIMVisible &&
			!Subsystem->IsMismatchBeatActive() &&
			!CurrentEventId.IsNone() &&
			CurrentEventId != LastNotifiedIMEventId)
		{
			LastNotifiedIMEventId = CurrentEventId;
			if (PrevFlowState != EShiftFlowState::ModalPopup && PrevFlowState != EShiftFlowState::DailyDraft)
			{
				RuntimeTheme->PlaySoundSlot2D(this, RuntimeTheme->SFX_IMNotify, 0.76f, FMath::FRandRange(0.97f, 1.04f));
			}
		}
		else if (FlowState == EShiftFlowState::HandReady && !bLogicalDesktopIMVisible)
		{
			LastNotifiedIMEventId = NAME_None;
		}

		LastAudioModalType = CurrentModalType;
	}
}

void UShiftMainWidget::ResolveAndInjectTheme()
{
	RuntimeTheme = ThemeAsset ? ThemeAsset.Get() : UShiftUIThemeDataAsset::LoadOrCreateDefaultTheme(this);
	if (RuntimeTheme) { RuntimeTheme->EnsureDefaultAssetsLoaded(); }

	if (Panel_StatusBar)    { Panel_StatusBar->InitPanel(RuntimeTheme); }
	if (Panel_ChoiceDeck)   { Panel_ChoiceDeck->InitPanel(RuntimeTheme); }
	if (Panel_HandTray)     { Panel_HandTray->InitPanel(RuntimeTheme); }
	if (Panel_BottomDock)   { Panel_BottomDock->InitPanel(RuntimeTheme); }
	if (Panel_ModalOverlay) { Panel_ModalOverlay->InitPanel(RuntimeTheme); }
	if (Panel_DailyDraft)   { Panel_DailyDraft->InitPanel(RuntimeTheme); }
	if (RuntimeDailyDraftWidget) { RuntimeDailyDraftWidget->InitPanel(RuntimeTheme); }
	if (RuntimeTitleOverlayWidget) { RuntimeTitleOverlayWidget->InitPanel(RuntimeTheme); }
	if (RuntimeMorningStoryWidget) { RuntimeMorningStoryWidget->InitPanel(RuntimeTheme); }
	if (RuntimeSystemOverlayWidget) { RuntimeSystemOverlayWidget->InitPanel(RuntimeTheme); }
	if (RuntimeTutorialOverlayWidget) { RuntimeTutorialOverlayWidget->InitPanel(RuntimeTheme); }
	if (Panel_CutIn)        { Panel_CutIn->InitPanel(RuntimeTheme); }
	if (Panel_SpeechBubble) { Panel_SpeechBubble->InitPanel(RuntimeTheme); }
	if (Panel_DesktopIM)    { Panel_DesktopIM->InitPanel(RuntimeTheme); }
	if (Badge_Li)           { Badge_Li->InitBadge(EShiftColleagueId::Li, RuntimeTheme); }
	if (Badge_Zhang)        { Badge_Zhang->InitBadge(EShiftColleagueId::Zhang, RuntimeTheme); }
	if (Badge_Chen)         { Badge_Chen->InitBadge(EShiftColleagueId::Chen, RuntimeTheme); }

	if (Border_DarkModeFrame)
	{
		if (UTexture2D* VignetteTex = RuntimeTheme ? RuntimeTheme->UI_DarkVignetteCorner.Get() : nullptr)
		{
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				Border_DarkModeFrame, VignetteTex, ShiftSliceMargins::DarkVignette, FLinearColor::Transparent, FLinearColor::White, 1.0f);
		}
		else
		{
			FSlateBrush HollowBrush;
			HollowBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
			HollowBrush.TintColor = FSlateColor(FLinearColor::Transparent);
			HollowBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::Red());
			HollowBrush.OutlineSettings.Width = 4.0f;
			HollowBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
			HollowBrush.OutlineSettings.bUseBrushTransparency = false;
			Border_DarkModeFrame->SetBrush(HollowBrush);
			Border_DarkModeFrame->SetBrushColor(FLinearColor::White);
		}
		Border_DarkModeFrame->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Border_DragDropCatcher)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_DragDropCatcher, nullptr, FMargin(0.0f), FLinearColor::Transparent);
		Border_DragDropCatcher->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Txt_DragCancelLabel)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_DragCancelLabel,
			RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr,
			ShiftPixelStyle::FontSizeSM,
			FVector2D(1.0f, 1.0f));
	}
	if (Txt_MismatchPopup)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_MismatchPopup,
			RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr,
			ShiftPixelStyle::FontSizeMD,
			FVector2D(1.0f, 1.0f));
		Txt_MismatchPopup->SetJustification(ETextJustify::Center);
	}
	HideMismatchPopup();
	SetCancelZoneHighlight(false, true);
	SetDragOverlayActive(false, true);
	EnsureActivePerksHudCreated();
}

void UShiftMainWidget::CacheSceneStageActors(bool bForceRescan)
{
	UWorld* World = GetWorld();
	if (!World) { return; }

	if (bForceRescan || !CachedStageActor.IsValid())
	{
		CachedStageActor = Cast<AShiftOfficeStageActor>(
			UGameplayStatics::GetActorOfClass(World, AShiftOfficeStageActor::StaticClass()));
	}

	bool bNeedSpots = bForceRescan || (CachedColleagueSpots.Num() < 3);
	for (const TPair<EShiftColleagueId, TWeakObjectPtr<AShiftColleagueSpotActor>>& Pair : CachedColleagueSpots)
	{
		if (!Pair.Value.IsValid()) { bNeedSpots = true; break; }
	}
	if (bNeedSpots)
	{
		CachedColleagueSpots.Reset();
		for (TActorIterator<AShiftColleagueSpotActor> It(World); It; ++It)
		{
			if (AShiftColleagueSpotActor* Spot = *It; Spot && Spot->BoundColleagueId != EShiftColleagueId::None)
			{
				CachedColleagueSpots.Add(Spot->BoundColleagueId, Spot);
			}
		}
	}
}

AShiftColleagueSpotActor* UShiftMainWidget::FindColleagueSpot(EShiftColleagueId ColleagueId) const
{
	const TWeakObjectPtr<AShiftColleagueSpotActor>* Found = CachedColleagueSpots.Find(ColleagueId);
	return Found ? Found->Get() : nullptr;
}

UShiftGameSubsystem* UShiftMainWidget::GetShiftSubsystem() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
}

void UShiftMainWidget::RefreshDialogueChannel(const UShiftGameSubsystem* Subsystem)
{
	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	if (FlowState == EShiftFlowState::TitleScreen ||
		FlowState == EShiftFlowState::MorningStory ||
		FlowState == EShiftFlowState::ModalPopup ||
		FlowState == EShiftFlowState::DailyDraft)
	{
		ActiveBubbleSpeakerId = EShiftColleagueId::None;
		bLogicalSpeechBubbleVisible = false;
		bLogicalDesktopIMVisible = false;
		SetActiveDropHighlight(false, true);
		if (Panel_SpeechBubble) { Panel_SpeechBubble->SetVisibility(ESlateVisibility::Collapsed); }
		if (Panel_DesktopIM)    { Panel_DesktopIM->SetVisibility(ESlateVisibility::Collapsed); }
		return;
	}

	const FShiftEventDefinition& Event = Subsystem->GetCurrentEvent();
	const bool bIsInteraction = (FlowState == EShiftFlowState::ShiftChoosing || FlowState == EShiftFlowState::ShiftResult);
	const FText& EffectiveSpeaker = (bIsInteraction && !Subsystem->GetActiveInteraction().CurrentBranch.ResponderName.IsEmpty())
		? Subsystem->GetActiveInteraction().CurrentBranch.ResponderName
		: Event.SpeakerName;
	const FString SpeakerName = EffectiveSpeaker.ToString();
	const FString SpeakerRole = (!bIsInteraction || EffectiveSpeaker.EqualTo(Event.SpeakerName))
		? Event.SpeakerRole.ToString()
		: FString();

	const EShiftColleagueId SpeakerColId = RuntimeTheme
		? RuntimeTheme->ResolveSpeakerColleagueId(SpeakerName, SpeakerRole)
		: EShiftColleagueId::None;
	const AShiftColleagueSpotActor* SpeakerSpot = FindColleagueSpot(SpeakerColId);
	const bool bBossInterject =
		(FlowState == EShiftFlowState::ShiftResult) &&
		!Subsystem->GetActiveInteraction().ChosenResult.InterjectQuote.IsEmpty();
	const bool bUseInSeatBubble =
		!bBossInterject &&
		(SpeakerColId != EShiftColleagueId::None) &&
		!Subsystem->GetColleagueState(SpeakerColId).bIsLeaves &&
		(SpeakerSpot != nullptr) &&
		(Panel_SpeechBubble != nullptr);

	ActiveBubbleSpeakerId = bUseInSeatBubble ? SpeakerColId : EShiftColleagueId::None;
	bActiveBubbleTailLeft = bUseInSeatBubble ? SpeakerSpot->ShouldBubbleExtendRight() : true;
	bLogicalSpeechBubbleVisible = bUseInSeatBubble;
	bLogicalDesktopIMVisible = !bUseInSeatBubble && (Panel_DesktopIM != nullptr);

	if (Panel_SpeechBubble)
	{
		Panel_SpeechBubble->SetVisibility(bLogicalSpeechBubbleVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bLogicalSpeechBubbleVisible) { Panel_SpeechBubble->SetDropHighlight(false); }
		else if (bIsInteraction) { Panel_SpeechBubble->ShowInteractionReply(Subsystem, bActiveBubbleTailLeft); }
		else { Panel_SpeechBubble->ShowEventDialogue(Subsystem, bActiveBubbleTailLeft); }
	}
	if (Panel_DesktopIM)
	{
		Panel_DesktopIM->SetVisibility(bLogicalDesktopIMVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bLogicalDesktopIMVisible) { Panel_DesktopIM->SetDropHighlight(false); }
		else if (bIsInteraction) { Panel_DesktopIM->ShowInteractionMessage(Subsystem); }
		else { Panel_DesktopIM->ShowEventMessage(Subsystem); }
	}
}

void UShiftMainWidget::RefreshAllColleagueBadges(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem) { return; }
	const EShiftColleagueId TargetId = GetActiveTargetedColleague();
	const bool bSpotlightBadgesActive =
		(Subsystem->GetFlowState() == EShiftFlowState::HandReady) &&
		(CurrentInspectUIAlpha <= 0.05f);
	if (Badge_Li)
	{
		Badge_Li->SetSpotlightContext(bSpotlightBadgesActive, ActiveBubbleSpeakerId == EShiftColleagueId::Li);
		Badge_Li->RefreshBadge(Subsystem, TargetId == EShiftColleagueId::Li);
	}
	if (Badge_Zhang)
	{
		Badge_Zhang->SetSpotlightContext(bSpotlightBadgesActive, ActiveBubbleSpeakerId == EShiftColleagueId::Zhang);
		Badge_Zhang->RefreshBadge(Subsystem, TargetId == EShiftColleagueId::Zhang);
	}
	if (Badge_Chen)
	{
		Badge_Chen->SetSpotlightContext(bSpotlightBadgesActive, ActiveBubbleSpeakerId == EShiftColleagueId::Chen);
		Badge_Chen->RefreshBadge(Subsystem, TargetId == EShiftColleagueId::Chen);
	}

	// [V5] 同步驱动 3D 同事立牌实时受惊抖动与惊慌表情预览（悬停 / 拖拽 / 空中翻面 / 二段蓄力全覆盖）
	static const EShiftColleagueId AllColleagues[] = {
		EShiftColleagueId::Li,
		EShiftColleagueId::Zhang,
		EShiftColleagueId::Chen
	};
	for (EShiftColleagueId ColId : AllColleagues)
	{
		if (AShiftColleagueSpotActor* Spot = FindColleagueSpot(ColId))
		{
			Spot->SetAimedTarget(TargetId == ColId);
		}
	}
}

void UShiftMainWidget::RefreshDarkModeChrome(const UShiftGameSubsystem* Subsystem)
{
	const EShiftFlowState FlowState = Subsystem ? Subsystem->GetFlowState() : EShiftFlowState::HandReady;
	const bool bMorningDark = (FlowState == EShiftFlowState::MorningStory) && Subsystem && Subsystem->IsMorningDarkThoughtActive();
	const bool bIsDarkMode = (Subsystem && Subsystem->IsDarkFaceMode()) || bMorningDark;
	const bool bIsChoosing = (FlowState == EShiftFlowState::ShiftChoosing);
	const bool bShiftedResult = (FlowState == EShiftFlowState::ShiftResult) && Subsystem->GetActiveInteraction().bChoseShiftFace;
	const bool bShowDarkVignette = bIsDarkMode || bShiftedResult;
	const bool bShiftInteractive = (FlowState == EShiftFlowState::HandReady || bIsChoosing);
	const bool bShowShiftKeycap = bShiftInteractive;

	if (Border_DarkModeFrame)
	{
		Border_DarkModeFrame->SetVisibility(bShowDarkVignette ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Panel_BottomDock)
	{
		Panel_BottomDock->RefreshDarkMode(bIsDarkMode, bShiftInteractive, bIsChoosing, bShowShiftKeycap);
	}
	RefreshTopMenuButtonChrome(bIsDarkMode);
	if (RuntimeTitleOverlayWidget && FlowState == EShiftFlowState::TitleScreen)
	{
		RuntimeTitleOverlayWidget->RefreshFromSubsystem(Subsystem);
	}
	if (RuntimeMorningStoryWidget && FlowState == EShiftFlowState::MorningStory && Subsystem && !Subsystem->IsGamePaused())
	{
		RuntimeMorningStoryWidget->RefreshFromSubsystem(Subsystem);
	}
	if (RuntimeSystemOverlayWidget && RuntimeSystemOverlayWidget->IsOverlayOpen())
	{
		RuntimeSystemOverlayWidget->RefreshActiveOverlay();
	}

	// 同步更新底部工位控制台表/里态风格（贴地磨砂暗钢板 + 顶边棱线 + 抬头状态条）
	ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
	if (Aux.HandTrayBackingBoard.IsValid())
	{
		const bool bUseDarkBoard = bIsDarkMode;
		const bool bEnglishNow = ShiftLoc::IsEN();
		if (!Aux.bBackingModeInitialized || Aux.bLastBackingDarkMode != bUseDarkBoard || Aux.bLastBackingEnglish != bEnglishNow)
		{
			Aux.bBackingModeInitialized = true;
			Aux.bLastBackingDarkMode = bUseDarkBoard;
			Aux.bLastBackingEnglish = bEnglishNow;
			ShiftMainWidgetInternal::ApplyWorkstationDockChrome(
				Aux,
				bUseDarkBoard,
				RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr);
		}
	}
}

void UShiftMainWidget::UpdateWorldProjectedWidgets()
{
	using namespace ShiftMainWidgetInternal;

	const APlayerController* PC = GetOwningPlayer();
	FVector2D ViewportLocalSize = GetCachedGeometry().GetLocalSize();
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
	{
		const float DPIScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
		ViewportLocalSize = UWidgetLayoutLibrary::GetViewportSize(this) / static_cast<double>(DPIScale);
	}
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0) { return; }

	// 0. 同步底部工位控制台底板、位于卡牌上方的 SHIFT 按钮，以及停靠在控制台抬头条的负面状态栏
	{
		FMainWidgetDockAuxState& Aux = GetDockAuxState(this);
		const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		const EShiftFlowState FlowState = Subsystem ? Subsystem->GetFlowState() : EShiftFlowState::HandReady;
		const bool bShowHandArea = Panel_HandTray && Panel_HandTray->IsVisible();
		const bool bShowBoard = bShowHandArea && (FlowState == EShiftFlowState::HandReady || FlowState == EShiftFlowState::ModalPopup);
		Aux.bLogicalBackingBoardVisible = bShowBoard;

		// 手牌区收贴于内凹托盘井中，底部留 12px 精致沉底边，视野更开阔
		if (Panel_HandTray)
		{
			ApplyCanvasSlotIfChanged(
				Cast<UCanvasPanelSlot>(Panel_HandTray->Slot),
				FAnchors(0.5f, 1.0f, 0.5f, 1.0f),
				FVector2D(0.5f, 1.0f),
				true,
				FVector2D(0.0, -12.0),
				6);
		}

		const bool bDebuffsShown = Aux.bLogicalDebuffDockVisible && Aux.DebuffDockContainer.IsValid();

		// [V4] 顶栏抬头带常驻收起：负面状态栏改为悬浮在托盘外上方，彻底不再压住悬停抬起的手牌标题
		SetVisibilityIfChanged(Aux.BackingHeaderSize.Get(), ESlateVisibility::Collapsed);
		SetVisibilityIfChanged(Aux.BackingDividerSize.Get(), ESlateVisibility::Collapsed);
		SetVisibilityIfChanged(Aux.BackingRimSize.Get(), ESlateVisibility::Collapsed);

		const FVector2D HandSize = bShowHandArea
			? ResolveWidgetCanvasSize(Panel_HandTray, FVector2D(860.0, 246.0))
			: FVector2D(860.0, 246.0);
		const double CompactCardHeight = FMath::Max(204.0, HandSize.Y - 22.0);
		constexpr double TopHeaderHeight = 6.0;
		const double BoardWidth = FMath::Clamp(HandSize.X + 32.0, 840.0, FMath::Max(600.0, ViewportLocalSize.X - 24.0));
		const double BoardHeight = CompactCardHeight + TopHeaderHeight + 12.0;
		// 负面栏底边离托盘顶棱的安全距离（> 手牌悬停上浮 22px + 指示箭头余量）
		constexpr double DebuffAboveBoardGap = 18.0;
		const double DebuffLeftX = -BoardWidth * 0.5 + 16.0;
		const FVector2D DebuffSize = bDebuffsShown
			? ResolveWidgetCanvasSize(Aux.DebuffDockContainer.Get(), FVector2D(260.0, 34.0))
			: FVector2D::ZeroVector;
		// SHIFT 键帽若会与左侧负面栏重叠，则整体向右让位
		constexpr double ShiftKeyHalfWidth = 120.0;
		double ShiftKeyOffsetX = 0.0;
		if (bDebuffsShown && bShowBoard)
		{
			const double DebuffRightEdge = DebuffLeftX + DebuffSize.X;
			if (DebuffRightEdge + 12.0 > -ShiftKeyHalfWidth)
			{
				ShiftKeyOffsetX = DebuffRightEdge + 12.0 + ShiftKeyHalfWidth;
			}
		}

		if (UBorder* BackingBoard = Aux.HandTrayBackingBoard.Get())
		{
			SetVisibilityIfChanged(BackingBoard, bShowBoard ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			const FVector2D TargetBoardSize(BoardWidth, BoardHeight);
			ApplyCanvasSlotIfChanged(
				Cast<UCanvasPanelSlot>(BackingBoard->Slot),
				FAnchors(0.5f, 1.0f, 0.5f, 1.0f),
				FVector2D(0.5f, 1.0f),
				false,
				FVector2D(0.0, 0.0),
				5,
				&TargetBoardSize);
		}

		// SHIFT 按钮：
		// - 出牌态：移出暗钢底板外侧，独立悬浮在控制台顶棱正上方 10px 处，视觉干净不突兀且绝不裁切中间悬停抬起的手牌；
		// - 交锋态：独立悬浮在二段抉择按钮（Panel_ChoiceDeck）正上方！
		if (Panel_BottomDock)
		{
			FVector2D TargetDockPos;
			if (FlowState == EShiftFlowState::HandReady)
			{
				TargetDockPos = FVector2D(ShiftKeyOffsetX, -(BoardHeight + 10.0));
			}
			else
			{
				double ShiftAboveChoiceY = -208.0;
				if (Panel_ChoiceDeck && Panel_ChoiceDeck->IsVisible())
				{
					const FGeometry MainGeo = GetCachedGeometry();
					const FGeometry ChoiceGeo = Panel_ChoiceDeck->GetCachedGeometry();
					if (MainGeo.GetLocalSize().Y > 4.0 && ChoiceGeo.GetLocalSize().Y > 4.0)
					{
						const FVector2D ChoiceTopLocal = MainGeo.AbsoluteToLocal(ChoiceGeo.GetAbsolutePosition());
						const double ChoiceTopFromBottom = ViewportLocalSize.Y - ChoiceTopLocal.Y;
						ShiftAboveChoiceY = -(ChoiceTopFromBottom + 14.0);
					}
				}
				TargetDockPos = FVector2D(0.0, ShiftAboveChoiceY);
			}
			ApplyCanvasSlotIfChanged(
				Cast<UCanvasPanelSlot>(Panel_BottomDock->Slot),
				FAnchors(0.5f, 1.0f, 0.5f, 1.0f),
				FVector2D(0.5f, 1.0f),
				true,
				TargetDockPos,
				7);
		}

		// [V4 D方案] 常驻隐藏左右两条装饰提示文本（「工位状态·正常」「拖牌应对·[SHIFT]切里态」）
		SetVisibilityIfChanged(Aux.HeaderLeftCleanBox.Get(), ESlateVisibility::Collapsed);
		SetVisibilityIfChanged(Aux.HeaderRightModeBox.Get(), ESlateVisibility::Collapsed);

		// 负面状态条：出牌态悬浮在托盘外左上方（与 SHIFT 键帽同一行，不压手牌）；交锋/揭晓态居中置底
		if (UBorder* DebuffDock = Aux.DebuffDockContainer.Get())
		{
			if (bDebuffsShown)
			{
				ApplyCanvasSlotIfChanged(
					Cast<UCanvasPanelSlot>(DebuffDock->Slot),
					FAnchors(0.5f, 1.0f, 0.5f, 1.0f),
					bShowBoard ? FVector2D(0.0f, 1.0f) : FVector2D(0.5f, 0.5f),
					true,
					bShowBoard ? FVector2D(DebuffLeftX, -(BoardHeight + DebuffAboveBoardGap)) : FVector2D(0.0, -40.0),
					8);
			}
		}
	}

	const float BottomSafeMargin = static_cast<float>(FMath::Clamp(ViewportLocalSize.Y * 0.34, 190.0, 325.0));

	// 1. 三位同事随身铭牌投影至立牌底座/胸前（标题大厅界面隐藏所有局内铭牌，保留干净 3D 办公室全景）
	const UShiftGameSubsystem* SubForBadges = GetShiftSubsystem();
	const bool bHideBadgesForTitle = (SubForBadges && SubForBadges->GetFlowState() == EShiftFlowState::TitleScreen);
	const TPair<EShiftColleagueId, UShiftColleagueBadgeWidget*> Badges[] = {
		{ EShiftColleagueId::Li, Badge_Li.Get() },
		{ EShiftColleagueId::Zhang, Badge_Zhang.Get() },
		{ EShiftColleagueId::Chen, Badge_Chen.Get() }
	};
	for (const TPair<EShiftColleagueId, UShiftColleagueBadgeWidget*>& Entry : Badges)
	{
		UShiftColleagueBadgeWidget* Badge = Entry.Value;
		if (!Badge) { continue; }
		if (bHideBadgesForTitle) { SetVisibilityIfChanged(Badge, ESlateVisibility::Collapsed); continue; }
		const AShiftColleagueSpotActor* Spot = FindColleagueSpot(Entry.Key);
		FVector2D CanvasPos = FVector2D::ZeroVector;
		const bool bProjected = Spot && ShiftPixelWidgetUtils::ProjectWorldToCanvasPosition(PC, Spot->GetNameplateWorldLocation(), CanvasPos);
		const bool bInFrustum = bProjected &&
			CanvasPos.X >= -60.0 && CanvasPos.X <= ViewportLocalSize.X + 60.0 &&
			CanvasPos.Y >= -60.0 && CanvasPos.Y <= ViewportLocalSize.Y + 60.0;
		if (!bInFrustum) { SetVisibilityIfChanged(Badge, ESlateVisibility::Collapsed); continue; }

		SetVisibilityIfChanged(Badge, ESlateVisibility::HitTestInvisible);
		const FVector2D Alignment(0.5, 0.5);
		PlaceCanvasWidget(Badge, ShiftPixelWidgetUtils::ClampCanvasPositionToSafeZone(
			CanvasPos, ResolveWidgetCanvasSize(Badge, FVector2D(132.0, 56.0)), ViewportLocalSize, FMargin(12.0f), Alignment), Alignment);
	}

	// 2. 在座同事延伸漫画气泡投影至发话人头顶正中，尖角实时锁定角色头部投影点（即便靠边钳位或巡视平移也不偏离）
	if (bLogicalSpeechBubbleVisible && Panel_SpeechBubble && Panel_SpeechBubble->IsVisible() &&
		ActiveBubbleSpeakerId != EShiftColleagueId::None)
	{
		const AShiftColleagueSpotActor* Spot = FindColleagueSpot(ActiveBubbleSpeakerId);
		const bool bTailLeft = Spot ? Spot->ShouldBubbleExtendRight() : bActiveBubbleTailLeft;
		const FVector2D Alignment(bTailLeft ? 0.0 : 1.0, 1.0);
		const FVector2D BubbleSize = ResolveWidgetCanvasSize(Panel_SpeechBubble, FVector2D(342.0, 190.0));
		FVector2D ProjectedPos(bTailLeft ? ViewportLocalSize.X * 0.30 : ViewportLocalSize.X * 0.72, ViewportLocalSize.Y * 0.38);
		const bool bHasProjected = Spot && ShiftPixelWidgetUtils::ProjectWorldToCanvasPosition(PC, Spot->GetSpeechBubbleWorldLocation(), ProjectedPos);

		// 按每位同事的工位间距设置最自然的横向落位：小李向右展开兼顾居中、陈哥向左严格避让右侧老张、老张居中落回自身工位上方
		double PreferredEdgeToTipX = bTailLeft ? 96.0 : 84.0;
		if (ActiveBubbleSpeakerId == EShiftColleagueId::Li)
		{
			PreferredEdgeToTipX = 96.0;
		}
		else if (ActiveBubbleSpeakerId == EShiftColleagueId::Chen)
		{
			PreferredEdgeToTipX = 54.0;
		}
		else if (ActiveBubbleSpeakerId == EShiftColleagueId::Zhang)
		{
			PreferredEdgeToTipX = 64.0;
		}

		const FVector2D RawPos = bHasProjected
			? FVector2D(ProjectedPos.X + (bTailLeft ? -PreferredEdgeToTipX : PreferredEdgeToTipX), ProjectedPos.Y - 4.0)
			: ProjectedPos;
		const FVector2D ClampedPos = ShiftPixelWidgetUtils::ClampCanvasPositionToSafeZone(
			RawPos, BubbleSize, ViewportLocalSize, FMargin(18.0f, 16.0f, 18.0f, BottomSafeMargin), Alignment);
		PlaceCanvasWidget(Panel_SpeechBubble, ClampedPos, Alignment);

		// 按钳位后的实际气泡边框反推尖角水平内边距，确保 T_UI_BubbleTail_L/R 尖端精准对准 ProjectedPos.X
		if (bHasProjected)
		{
			const double BubbleLeft = ClampedPos.X - Alignment.X * BubbleSize.X;
			const double BubbleRight = BubbleLeft + BubbleSize.X;
			if (bTailLeft && Panel_SpeechBubble->Img_TailLeft)
			{
				if (UHorizontalBoxSlot* TailSlot = Cast<UHorizontalBoxSlot>(Panel_SpeechBubble->Img_TailLeft->Slot))
				{
					float RowLeftPad = 20.0f;
					if (UWidget* TailRow = Panel_SpeechBubble->Img_TailLeft->GetParent())
					{
						if (const UVerticalBoxSlot* RowVSlot = Cast<UVerticalBoxSlot>(TailRow->Slot))
						{
							RowLeftPad = RowVSlot->GetPadding().Left;
						}
					}
					const double TipLocalX = ProjectedPos.X - BubbleLeft;
					const float DesiredLeftPad = static_cast<float>(FMath::Clamp(
						TipLocalX - static_cast<double>(RowLeftPad) - 2.5,
						4.0,
						FMath::Max(4.0, BubbleSize.X - static_cast<double>(RowLeftPad) - 44.0)));
					FMargin CurPad = TailSlot->GetPadding();
					if (FMath::Abs(CurPad.Left - DesiredLeftPad) > 0.5f)
					{
						CurPad.Left = DesiredLeftPad;
						TailSlot->SetPadding(CurPad);
					}
				}
			}
			else if (!bTailLeft && Panel_SpeechBubble->Img_TailRight)
			{
				if (UWidget* RightMask = Panel_SpeechBubble->Img_TailRight->GetParent())
				{
					if (UHorizontalBoxSlot* MaskSlot = Cast<UHorizontalBoxSlot>(RightMask->Slot))
					{
						float RowRightPad = 0.0f;
						if (UWidget* TailRow = RightMask->GetParent())
						{
							if (const UVerticalBoxSlot* RowVSlot = Cast<UVerticalBoxSlot>(TailRow->Slot))
							{
								RowRightPad = RowVSlot->GetPadding().Right;
							}
						}
						const double TipFromRight = BubbleRight - ProjectedPos.X;
						const float DesiredRightPad = static_cast<float>(FMath::Clamp(
							TipFromRight - static_cast<double>(RowRightPad) - 3.5,
							16.0,
							FMath::Max(16.0, BubbleSize.X - static_cast<double>(RowRightPad) - 64.0)));
						FMargin CurPad = MaskSlot->GetPadding();
						if (FMath::Abs(CurPad.Right - DesiredRightPad) > 0.5f)
						{
							CurPad.Right = DesiredRightPad;
							MaskSlot->SetPadding(CurPad);
						}
					}
				}
			}
		}
	}

	// 3. 桌面电脑职聊弹窗投影至左偏前显示器上方（缺舞台或背向相机时回退左侧视口）
	if (bLogicalDesktopIMVisible && Panel_DesktopIM && Panel_DesktopIM->IsVisible())
	{
		const FVector2D Alignment(0.5, 1.0);
		const FVector2D IMSize = ResolveWidgetCanvasSize(Panel_DesktopIM, FVector2D(380.0, 240.0));
		const AShiftOfficeStageActor* StageActor = CachedStageActor.Get();
		FVector2D RawPos(28.0 + IMSize.X * 0.5, 150.0 + IMSize.Y);
		FVector2D ProjectedPos = FVector2D::ZeroVector;
		if (StageActor && ShiftPixelWidgetUtils::ProjectWorldToCanvasPosition(PC, StageActor->GetMonitorPopupWorldLocation(), ProjectedPos))
		{
			RawPos = FVector2D(ProjectedPos.X, ProjectedPos.Y - 6.0);
		}
		PlaceCanvasWidget(Panel_DesktopIM, ShiftPixelWidgetUtils::ClampCanvasPositionToSafeZone(
			RawPos, IMSize, ViewportLocalSize, FMargin(18.0f, 24.0f, 18.0f, BottomSafeMargin), Alignment), Alignment);
	}
}

bool UShiftMainWidget::NativeOnDragOver(
	const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UShiftCardDragDropOp* CardOp = Cast<UShiftCardDragDropOp>(InOperation);
	if (!CardOp) { return Super::NativeOnDragOver(InGeometry, InDragDropEvent, InOperation); }

	ActiveCardDragOp = CardOp;
	SetDragOverlayActive(true);

	const FVector2D CurLocalPos = InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition());
	const double NowSec = FPlatformTime::Seconds();
	if (bHasLastDragPos && LastDragSampleRealTime > 0.0)
	{
		const float Dt = FMath::Clamp(static_cast<float>(NowSec - LastDragSampleRealTime), 0.008f, 0.05f);
		const FVector2D InstVel = (CurLocalPos - LastDragLocalPos) / static_cast<double>(Dt);
		SmoothedDragVelocity = FMath::Lerp(SmoothedDragVelocity, InstVel, 0.38f);
	}
	else
	{
		SmoothedDragVelocity = FVector2D::ZeroVector;
	}
	LastDragLocalPos = CurLocalPos;
	LastDragSampleRealTime = NowSec;
	bHasLastDragPos = true;

	EShiftColleagueId DragTarget = EShiftColleagueId::None;
	bool bCardFlippedNow = false;
	if (const UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
		const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
		int32 ResolvedIdx = CardOp->HandIndex;
		if (!HandCards.IsValidIndex(ResolvedIdx) || HandCards[ResolvedIdx].InstanceId != CardOp->CardInstanceId)
		{
			ResolvedIdx = HandCards.IndexOfByPredicate([CardOp](const FShiftHandCardInstance& Item)
			{
				return Item.InstanceId == CardOp->CardInstanceId;
			});
		}
		FShiftCardDefinition CardDef;
		if (GameData && HandCards.IsValidIndex(ResolvedIdx) && GameData->GetCardDefinition(HandCards[ResolvedIdx].CardId, CardDef))
		{
			bCardFlippedNow = HandCards[ResolvedIdx].bIsFlipped;
			DragTarget = bCardFlippedNow ? CardDef.BackSide.TargetColleagueId : CardDef.FrontSide.TargetColleagueId;
		}
		else if (CardOp->SourceCardWidget.IsValid())
		{
			bCardFlippedNow = CardOp->SourceCardWidget->IsCardFlipped();
			DragTarget = CardOp->SourceCardWidget->GetTargetColleagueId();
		}
	}
	bDraggedCardIsDark = bCardFlippedNow;

	if (DragTarget != DraggedCardTargetColleague)
	{
		DraggedCardTargetColleague = DragTarget;
		RefreshAllColleagueBadges(GetShiftSubsystem());
	}

	if (!bDragPlayArmed && HasPointerReachedPlayArmThreshold(InGeometry, InDragDropEvent))
	{
		SetDragPlayArmed(true);
	}

	const bool bInCancelZone = bDragPlayArmed && IsPointerInCancelZone(InDragDropEvent);
	SetCancelZoneHighlight(bInCancelZone);
	SetActiveDropHighlight(bDragPlayArmed && !bInCancelZone && IsPointerInPlayDropZone(InGeometry, InDragDropEvent));

	if (CardOp->DefaultDragVisual)
	{
		const float VisualScale = bDragPlayArmed ? (bInCancelZone ? 0.90f : 1.06f) : 0.98f;
		float FlipScaleX = 1.0f;
		if (DragAerialFlipRemaining > 0.0f)
		{
			const float T = 1.0f - FMath::Clamp(DragAerialFlipRemaining / 0.16f, 0.0f, 1.0f);
			FlipScaleX = FMath::Lerp(0.14f, 1.0f, 1.0f - FMath::Pow(1.0f - T, 3.0f));
		}
		CardOp->DefaultDragVisual->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		CardOp->DefaultDragVisual->SetRenderScale(FVector2D(VisualScale * FlipScaleX, VisualScale));
		CardOp->DefaultDragVisual->SetRenderTransformAngle(CurrentDragTiltDeg);
	}
	return true;
}

bool UShiftMainWidget::NativeOnDrop(
	const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const FVector2D DropLocalPos = InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition());
	const float DropAngle = CurrentDragTiltDeg;
	const bool bWasArmed = bDragPlayArmed || HasPointerReachedPlayArmThreshold(InGeometry, InDragDropEvent);
	const bool bDroppedInCancel = bWasArmed && IsPointerInCancelZone(InDragDropEvent);
	const bool bDroppedInPlay = bWasArmed && !bDroppedInCancel && IsPointerInPlayDropZone(InGeometry, InDragDropEvent);
	SetDragOverlayActive(false, true);

	if (DraggedCardTargetColleague != EShiftColleagueId::None || HoveredCardTargetColleague != EShiftColleagueId::None)
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
		HoveredCardTargetColleague = EShiftColleagueId::None;
		RefreshAllColleagueBadges(GetShiftSubsystem());
	}

	UShiftCardDragDropOp* CardOp = Cast<UShiftCardDragDropOp>(InOperation);
	if (!CardOp) { return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation); }

	UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!bDroppedInPlay || !Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		if (CardOp->SourceCardWidget.IsValid()) { CardOp->SourceCardWidget->RestoreFromDrag(); }
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return false;
	}

	const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
	int32 ResolvedIndex = CardOp->HandIndex;
	if (!HandCards.IsValidIndex(ResolvedIndex) || HandCards[ResolvedIndex].InstanceId != CardOp->CardInstanceId)
	{
		ResolvedIndex = HandCards.IndexOfByPredicate([CardOp](const FShiftHandCardInstance& Item)
		{
			return Item.InstanceId == CardOp->CardInstanceId;
		});
	}
	if (ResolvedIndex == INDEX_NONE)
	{
		if (CardOp->SourceCardWidget.IsValid()) { CardOp->SourceCardWidget->RestoreFromDrag(); }
		return false;
	}

	// [V5] 出牌前记录快照（起点、归位槽坐标、目标气泡坐标与卡面数据），用于松手甩拍飞入或无损答偏弹回动画
	const FShiftHandCardInstance PlayedInstSnapshot = HandCards[ResolvedIndex];
	FShiftCardDefinition PlayedDefSnapshot;
	const bool bHasCardDef = Subsystem->GetGameData() && Subsystem->GetGameData()->GetCardDefinition(PlayedInstSnapshot.CardId, PlayedDefSnapshot);
	const bool bWasRelevant = Subsystem->IsCardRelevantToCurrentEvent(ResolvedIndex);
	const FVector2D TargetImpactPos = ResolveActiveDialogueCenterLocalPos();
	FVector2D HomeSlotPos = DropLocalPos + FVector2D(0.0, 220.0);
	TSubclassOf<UShiftCardWidget> CardWidgetClass = nullptr;
	UShiftCardWidget* SourceCardPtr = CardOp->SourceCardWidget.Get();
	if (SourceCardPtr)
	{
		CardWidgetClass = SourceCardPtr->GetClass();
		const FGeometry SourceGeo = SourceCardPtr->GetCachedGeometry();
		if (SourceGeo.GetLocalSize().X > 4.0)
		{
			HomeSlotPos = InGeometry.AbsoluteToLocal(SourceGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f)));
		}
		SourceCardPtr->RestoreFromDrag();
	}

	const bool bPlayedAccepted = Subsystem->TryPlayCard(ResolvedIndex);
	if (bPlayedAccepted && bHasCardDef && CardWidgetClass)
	{
		const bool bSoftGraceBounce = Subsystem->IsSoftGraceMismatchActive();
		StartCardSlamFlight(
			CardWidgetClass,
			PlayedInstSnapshot,
			PlayedDefSnapshot,
			true,
			bWasRelevant,
			DropLocalPos,
			TargetImpactPos,
			HomeSlotPos,
			DropAngle,
			bSoftGraceBounce,
			bSoftGraceBounce ? SourceCardPtr : nullptr);
	}

	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
	return true;
}

void UShiftMainWidget::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragLeave(InDragDropEvent, InOperation);
	SetCancelZoneHighlight(false);
	SetActiveDropHighlight(false);
	if (DraggedCardTargetColleague != EShiftColleagueId::None)
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
		RefreshAllColleagueBadges(GetShiftSubsystem());
	}
}

bool UShiftMainWidget::HasPointerReachedPlayArmThreshold(
	const FGeometry& InGeometry,
	const FDragDropEvent& InDragDropEvent) const
{
	const FVector2D LocalSize = InGeometry.GetLocalSize();
	if (LocalSize.Y <= 4.0)
	{
		return false;
	}

	const FVector2D LocalPos = InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition());
	double ArmLineY = LocalSize.Y * static_cast<double>(StageDropThresholdY);

	// 同步参考当前手牌区顶沿，确保玩家必须将卡牌明显拖出手牌区后才进入“打出状态”
	if (Panel_HandTray && Panel_HandTray->IsVisible())
	{
		const FGeometry HandGeo = Panel_HandTray->GetCachedGeometry();
		if (HandGeo.GetLocalSize().Y > 4.0)
		{
			const FVector2D HandTopLocal = InGeometry.AbsoluteToLocal(HandGeo.GetAbsolutePosition());
			ArmLineY = FMath::Min(ArmLineY, HandTopLocal.Y - 18.0);
		}
	}

	return LocalPos.Y <= ArmLineY;
}

bool UShiftMainWidget::IsPointerInCancelZone(const FDragDropEvent& InDragDropEvent) const
{
	if (!bDragPlayArmed || !Border_DragCancelZone || !Border_DragCancelZone->IsVisible())
	{
		return false;
	}
	const FGeometry CancelGeo = Border_DragCancelZone->GetCachedGeometry();
	if (CancelGeo.GetLocalSize().X < 4.0 || CancelGeo.GetLocalSize().Y < 4.0)
	{
		return false;
	}
	return CancelGeo.IsUnderLocation(InDragDropEvent.GetScreenSpacePosition());
}

bool UShiftMainWidget::IsPointerInPlayDropZone(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent) const
{
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady) { return false; }

	// 仅越过打出阈值进入“打出状态”后，松手在非红框区域才打出；未越过阈值直接松手归位
	return !IsPointerInCancelZone(InDragDropEvent);
}

void UShiftMainWidget::SetDragOverlayActive(bool bActive, bool bForceSync)
{
	if (!bForceSync && bDragOverlayActive == bActive)
	{
		return;
	}
	bDragOverlayActive = bActive;

	if (Border_DragDropCatcher)
	{
		Border_DragDropCatcher->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (!bActive)
	{
		ActiveCardDragOp.Reset();
		bHasLastDragPos = false;
		LastDragSampleRealTime = -1.0;
		SmoothedDragVelocity = FVector2D::ZeroVector;
		CurrentDragTiltDeg = 0.0f;
		DragAerialFlipRemaining = 0.0f;
		bWasShiftDownDuringDrag = false;
		HideAllDragAimDots();

		SetDragPlayArmed(false, bForceSync);
		if (DraggedCardTargetColleague != EShiftColleagueId::None)
		{
			DraggedCardTargetColleague = EShiftColleagueId::None;
			RefreshAllColleagueBadges(GetShiftSubsystem());
		}
	}
	else if (bForceSync && !bDragPlayArmed)
	{
		SetDragPlayArmed(false, true);
	}
}

void UShiftMainWidget::SetDragPlayArmed(bool bArmed, bool bForceSync)
{
	if (!bForceSync && bDragPlayArmed == bArmed)
	{
		return;
	}
	bDragPlayArmed = bArmed;

	if (Border_DragCancelZone)
	{
		Border_DragCancelZone->SetVisibility(bArmed ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (!bArmed)
	{
		SetCancelZoneHighlight(false, bForceSync);
		SetActiveDropHighlight(false, bForceSync);
	}
}

void UShiftMainWidget::SetCancelZoneHighlight(bool bIsHovered, bool bForceSync)
{
	if (!bForceSync && bIsCancelZoneHovered == bIsHovered)
	{
		return;
	}
	bIsCancelZoneHovered = bIsHovered;

	if (Border_DragCancelZone)
	{
		FSlateBrush CancelBrush;
		CancelBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		CancelBrush.TintColor = FSlateColor(bIsHovered
			? FLinearColor(0.54f, 0.05f, 0.11f, 0.92f)
			: FLinearColor(0.24f, 0.03f, 0.07f, 0.80f));
		CancelBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		CancelBrush.OutlineSettings.Color = FSlateColor(bIsHovered
			? ShiftPixelStyle::BrassHighlight()
			: ShiftPixelStyle::Red());
		CancelBrush.OutlineSettings.Width = bIsHovered ? 4.0f : 3.0f;
		CancelBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		CancelBrush.OutlineSettings.bUseBrushTransparency = false;
		Border_DragCancelZone->SetBrush(CancelBrush);
		Border_DragCancelZone->SetBrushColor(FLinearColor::White);
		Border_DragCancelZone->SetPadding(FMargin(14.0f, 10.0f, 14.0f, 10.0f));
	}

	if (Txt_DragCancelLabel)
	{
		// 手动两行断句并关闭自动换行，避免窄框里被拆成「拖至此取 / 消」
		Txt_DragCancelLabel->SetAutoWrapText(false);
		Txt_DragCancelLabel->SetJustification(ETextJustify::Center);
		Txt_DragCancelLabel->SetText(FText::FromString(bIsHovered
			? ShiftLoc::Pick(TEXT("[X] RELEASE\nTO CANCEL"), TEXT("× 松手\n取消出牌"))
			: ShiftLoc::Pick(TEXT("[X] DRAG HERE\nTO CANCEL"), TEXT("× 拖到这里\n取消出牌"))));
		Txt_DragCancelLabel->SetColorAndOpacity(FSlateColor(
			bIsHovered ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::QuotePink()));
	}
}

void UShiftMainWidget::SetActiveDropHighlight(bool bIsHovered, bool bForceSync)
{
	if (!bForceSync && bIsDropZoneHovered == bIsHovered) { return; }
	const bool bChanged = (bIsDropZoneHovered != bIsHovered);
	bIsDropZoneHovered = bIsHovered;

	const bool bHighlightBubble = bIsHovered && Panel_SpeechBubble && Panel_SpeechBubble->IsVisible();
	const bool bHighlightIM = bIsHovered && !bHighlightBubble && Panel_DesktopIM && Panel_DesktopIM->IsVisible();
	if (Panel_SpeechBubble) { Panel_SpeechBubble->SetDropHighlight(bHighlightBubble); }
	if (Panel_DesktopIM)    { Panel_DesktopIM->SetDropHighlight(bHighlightIM); }
	if (bChanged)           { BP_OnDropZoneHoverChanged(bIsDropZoneHovered); }
}

void UShiftMainWidget::EnsureDragAimLinesCreated()
{
	if ((!PrimaryAimDots.IsEmpty() && !BlameAimDots.IsEmpty()) || !WidgetTree)
	{
		return;
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_DesktopIM)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_DesktopIM->GetParent());
	}
	if (!HostCanvas)
	{
		return;
	}

	auto BuildDotPool = [this, HostCanvas](TArray<TObjectPtr<UBorder>>& OutPool, int32 Count)
	{
		if (!OutPool.IsEmpty())
		{
			return;
		}
		OutPool.Reserve(Count);
		for (int32 i = 0; i < Count; ++i)
		{
			UBorder* Dot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			if (!Dot)
			{
				continue;
			}
			Dot->SetVisibility(ESlateVisibility::Collapsed);
			Dot->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			if (UCanvasPanelSlot* DotSlot = HostCanvas->AddChildToCanvas(Dot))
			{
				DotSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
				DotSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				DotSlot->SetAutoSize(false);
				DotSlot->SetSize(FVector2D(8.0, 8.0));
				DotSlot->SetZOrder(22);
			}
			OutPool.Add(Dot);
		}
	};

	BuildDotPool(PrimaryAimDots, 10);
	BuildDotPool(BlameAimDots, 8);
}

void UShiftMainWidget::HideAllDragAimDots()
{
	for (UBorder* Dot : PrimaryAimDots)
	{
		if (Dot && Dot->IsVisible())
		{
			Dot->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	for (UBorder* Dot : BlameAimDots)
	{
		if (Dot && Dot->IsVisible())
		{
			Dot->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

FVector2D UShiftMainWidget::ResolveActiveDialogueCenterLocalPos() const
{
	const FGeometry MainGeo = GetCachedGeometry();
	FVector2D ViewportLocalSize = MainGeo.GetLocalSize();
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
	{
		const float DPIScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
		ViewportLocalSize = UWidgetLayoutLibrary::GetViewportSize(this) / static_cast<double>(DPIScale);
	}

	if (bLogicalSpeechBubbleVisible && Panel_SpeechBubble && Panel_SpeechBubble->IsVisible())
	{
		const FGeometry Geo = Panel_SpeechBubble->GetCachedGeometry();
		if (Geo.GetLocalSize().X > 4.0)
		{
			return MainGeo.AbsoluteToLocal(Geo.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f)));
		}
	}
	if (bLogicalDesktopIMVisible && Panel_DesktopIM && Panel_DesktopIM->IsVisible())
	{
		const FGeometry Geo = Panel_DesktopIM->GetCachedGeometry();
		if (Geo.GetLocalSize().X > 4.0)
		{
			return MainGeo.AbsoluteToLocal(Geo.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f)));
		}
	}
	return FVector2D(ViewportLocalSize.X * 0.5, ViewportLocalSize.Y * 0.36);
}

void UShiftMainWidget::TryAerialFlipDraggedCard()
{
	UShiftCardDragDropOp* CardOp = ActiveCardDragOp.Get();
	UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!CardOp || !Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady || Subsystem->IsMismatchBeatActive())
	{
		return;
	}

	const TArray<FShiftHandCardInstance>& HandBefore = Subsystem->GetHandCards();
	int32 ResolvedIdx = CardOp->HandIndex;
	if (!HandBefore.IsValidIndex(ResolvedIdx) || HandBefore[ResolvedIdx].InstanceId != CardOp->CardInstanceId)
	{
		ResolvedIdx = HandBefore.IndexOfByPredicate([CardOp](const FShiftHandCardInstance& Item)
		{
			return Item.InstanceId == CardOp->CardInstanceId;
		});
	}
	if (!HandBefore.IsValidIndex(ResolvedIdx))
	{
		return;
	}

	const bool bWasFlipped = HandBefore[ResolvedIdx].bIsFlipped;
	Subsystem->FlipSingleHandCard(ResolvedIdx);

	const TArray<FShiftHandCardInstance>& HandAfter = Subsystem->GetHandCards();
	if (!HandAfter.IsValidIndex(ResolvedIdx) || HandAfter[ResolvedIdx].bIsFlipped == bWasFlipped)
	{
		return;
	}

	const FShiftHandCardInstance& UpdatedInst = HandAfter[ResolvedIdx];
	bDraggedCardIsDark = UpdatedInst.bIsFlipped;
	FShiftCardDefinition CardDef;
	if (const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
		GameData && GameData->GetCardDefinition(UpdatedInst.CardId, CardDef))
	{
		FText DummyReason;
		const bool bCanPlay = Subsystem->CanPlayCard(ResolvedIdx, DummyReason);
		const bool bRelevant = Subsystem->IsCardRelevantToCurrentEvent(ResolvedIdx);
		if (UShiftCardWidget* DragVis = CardOp->DragVisualWidget.Get())
		{
			DragVis->SetupCardView(ResolvedIdx, HandAfter.Num(), UpdatedInst, CardDef, bCanPlay, bRelevant, true);
		}
		const FShiftCardSide& NewSide = UpdatedInst.bIsFlipped ? CardDef.BackSide : CardDef.FrontSide;
		DraggedCardTargetColleague = NewSide.TargetColleagueId;
		RefreshAllColleagueBadges(Subsystem);
	}

	DragAerialFlipRemaining = 0.16f;
	if (RuntimeTheme)
	{
		RuntimeTheme->PlaySoundSlot2D(this, RuntimeTheme->SFX_CardFlipSingle, 0.90f, UpdatedInst.bIsFlipped ? 0.90f : 1.08f);
	}
}

void UShiftMainWidget::UpdateActiveDragTactileFeedback(float InDeltaTime)
{
	if (!bDragOverlayActive || !ActiveCardDragOp.IsValid())
	{
		HideAllDragAimDots();
		return;
	}

	// 1. 拖拽途中按 [SHIFT] 空中翻面（无需松手取消拖拽）
	bool bShiftDownNow = false;
	if (const APlayerController* OwningPC = GetOwningPlayer())
	{
		bShiftDownNow = OwningPC->IsInputKeyDown(EKeys::LeftShift) || OwningPC->IsInputKeyDown(EKeys::RightShift);
	}
	if (!bShiftDownNow && FSlateApplication::IsInitialized())
	{
		bShiftDownNow = FSlateApplication::Get().GetModifierKeys().IsShiftDown();
	}
	if (bShiftDownNow && !bWasShiftDownDuringDrag)
	{
		TryAerialFlipDraggedCard();
	}
	bWasShiftDownDuringDrag = bShiftDownNow;

	// 2. 速度驱动弹性倾斜（±14°）与空中翻面弹性挤压恢复
	SmoothedDragVelocity = FMath::Vector2DInterpTo(SmoothedDragVelocity, FVector2D::ZeroVector, InDeltaTime, 12.0f);
	const float TargetTiltDeg = FMath::Clamp(static_cast<float>(SmoothedDragVelocity.X) * 0.015f, -14.0f, 14.0f);
	CurrentDragTiltDeg = FMath::FInterpTo(CurrentDragTiltDeg, TargetTiltDeg, InDeltaTime, 18.0f);

	if (DragAerialFlipRemaining > 0.0f)
	{
		DragAerialFlipRemaining = FMath::Max(0.0f, DragAerialFlipRemaining - InDeltaTime);
	}

	if (UShiftCardDragDropOp* CardOp = ActiveCardDragOp.Get(); CardOp && CardOp->DefaultDragVisual)
	{
		const float BaseScale = bDragPlayArmed ? (bIsCancelZoneHovered ? 0.90f : 1.06f) : 0.98f;
		float FlipScaleX = 1.0f;
		if (DragAerialFlipRemaining > 0.0f)
		{
			const float T = 1.0f - FMath::Clamp(DragAerialFlipRemaining / 0.16f, 0.0f, 1.0f);
			FlipScaleX = FMath::Lerp(0.14f, 1.0f, 1.0f - FMath::Pow(1.0f - T, 3.0f));
		}
		CardOp->DefaultDragVisual->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		CardOp->DefaultDragVisual->SetRenderTransformAngle(CurrentDragTiltDeg);
		CardOp->DefaultDragVisual->SetRenderScale(FVector2D(BaseScale * FlipScaleX, BaseScale));
	}

	// 3. 像素虚线瞄准线（越过手牌区且不在红框取消区时显示）
	if (!bDragPlayArmed || bIsCancelZoneHovered || !bHasLastDragPos)
	{
		HideAllDragAimDots();
		return;
	}

	EnsureDragAimLinesCreated();
	const double NowSec = GetWorld() ? GetWorld()->GetRealTimeSeconds() : FPlatformTime::Seconds();
	const float MarchPhase = static_cast<float>(FMath::Fmod(NowSec * 2.1, 1.0));

	auto RenderBezierDotLine = [](
		const TArray<TObjectPtr<UBorder>>& Dots,
		const FVector2D& StartPt,
		const FVector2D& EndPt,
		const FLinearColor& FillCol,
		float PhaseOffset,
		double ArcHeight)
	{
		const int32 Count = Dots.Num();
		if (Count <= 0) { return; }

		const FVector2D ControlPt = (StartPt + EndPt) * 0.5 + FVector2D(0.0, -ArcHeight);
		FSlateBrush DotBrush;
		DotBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		DotBrush.TintColor = FSlateColor(FillCol);
		DotBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		DotBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::BgDark());
		DotBrush.OutlineSettings.Width = 2.0f;
		DotBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		DotBrush.OutlineSettings.bUseBrushTransparency = false;

		for (int32 i = 0; i < Count; ++i)
		{
			UBorder* Dot = Dots[i].Get();
			if (!Dot) { continue; }

			const bool bIsTip = (i == Count - 1);
			const float T = bIsTip
				? 1.0f
				: FMath::Clamp((static_cast<float>(i) + PhaseOffset) / static_cast<float>(Count - 1), 0.06f, 0.94f);
			const float InvT = 1.0f - T;
			const FVector2D Pos =
				StartPt * static_cast<double>(InvT * InvT) +
				ControlPt * static_cast<double>(2.0f * InvT * T) +
				EndPt * static_cast<double>(T * T);

			Dot->SetBrush(DotBrush);
			Dot->SetBrushColor(FLinearColor::White);
			Dot->SetVisibility(ESlateVisibility::HitTestInvisible);
			const float SizePx = bIsTip ? 14.0f : FMath::Lerp(6.0f, 9.0f, T);
			if (UCanvasPanelSlot* DotSlot = Cast<UCanvasPanelSlot>(Dot->Slot))
			{
				DotSlot->SetPosition(Pos);
				DotSlot->SetSize(FVector2D(SizePx, SizePx));
			}
			Dot->SetRenderTransformAngle(bIsTip ? (45.0f + static_cast<float>(FMath::Sin(PhaseOffset * PI * 2.0f)) * 8.0f) : 0.0f);
			Dot->SetRenderOpacity(bIsTip ? 0.96f : FMath::Lerp(0.42f, 0.92f, T));
		}
	};

	const FVector2D PrimaryTarget = ResolveActiveDialogueCenterLocalPos();
	const FLinearColor PrimaryColor = bDraggedCardIsDark
		? ShiftPixelStyle::OrangeLight()
		: ShiftPixelStyle::BrassHighlight();
	RenderBezierDotLine(PrimaryAimDots, LastDragLocalPos, PrimaryTarget, PrimaryColor, MarchPhase, 42.0);

	// 4. 若当前面是甩锅牌，额外连出绯红准星虚线直指目标同事 3D 立牌胸口
	bool bDrewBlameLine = false;
	if (DraggedCardTargetColleague != EShiftColleagueId::None)
	{
		if (const APlayerController* PC = GetOwningPlayer())
		{
			if (const AShiftColleagueSpotActor* Spot = FindColleagueSpot(DraggedCardTargetColleague))
			{
				FVector2D ColCanvasPos = FVector2D::ZeroVector;
				const FVector ChestWorld = Spot->GetNameplateWorldLocation() + FVector(0.0, 0.0, 32.0);
				if (ShiftPixelWidgetUtils::ProjectWorldToCanvasPosition(PC, ChestWorld, ColCanvasPos))
				{
					RenderBezierDotLine(BlameAimDots, LastDragLocalPos, ColCanvasPos, ShiftPixelStyle::Red(), MarchPhase, 58.0);
					bDrewBlameLine = true;
				}
			}
		}
	}
	if (!bDrewBlameLine)
	{
		for (UBorder* Dot : BlameAimDots)
		{
			if (Dot && Dot->IsVisible())
			{
				Dot->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}
}

void UShiftMainWidget::StartCardSlamFlight(
	TSubclassOf<UShiftCardWidget> CardClass,
	const FShiftHandCardInstance& Instance,
	const FShiftCardDefinition& CardDef,
	bool bCanPlay,
	bool bRelevant,
	const FVector2D& DropPos,
	const FVector2D& ImpactPos,
	const FVector2D& HomePos,
	float StartAngleDeg,
	bool bIsBounceBack,
	UShiftCardWidget* SourceToRevealOnLand)
{
	StopCardSlamFlightImmediate();
	if (!CardClass)
	{
		return;
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_DesktopIM)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_DesktopIM->GetParent());
	}
	if (!HostCanvas)
	{
		return;
	}

	if (!FlyingSlamCardWidget || FlyingSlamCardWidget->GetClass() != CardClass)
	{
		if (FlyingSlamCardWidget)
		{
			FlyingSlamCardWidget->RemoveFromParent();
			FlyingSlamCardWidget = nullptr;
		}
		APlayerController* PC = GetOwningPlayer();
		FlyingSlamCardWidget = PC
			? CreateWidget<UShiftCardWidget>(PC, CardClass)
			: CreateWidget<UShiftCardWidget>(GetWorld(), CardClass);
		if (!FlyingSlamCardWidget)
		{
			return;
		}
		FlyingSlamCardWidget->InitTheme(RuntimeTheme.Get());
		FlyingSlamCardWidget->SetVisibility(ESlateVisibility::Collapsed);
		FlyingSlamCardWidget->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		if (UCanvasPanelSlot* FlySlot = HostCanvas->AddChildToCanvas(FlyingSlamCardWidget))
		{
			FlySlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			FlySlot->SetAlignment(FVector2D(0.5f, 0.5f));
			FlySlot->SetAutoSize(true);
			FlySlot->SetZOrder(34);
		}
	}

	FlyingSlamCardWidget->InitTheme(RuntimeTheme.Get());
	FlyingSlamCardWidget->SetupCardView(0, 1, Instance, CardDef, bCanPlay, bRelevant, true);
	FlyingSlamCardWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	FlyingSlamCardWidget->SetRenderOpacity(0.96f);

	bFlyingSlamActive = true;
	bFlyingSlamIsBounce = bIsBounceBack;
	FlyingSlamElapsed = 0.0f;
	FlyingSlamDuration = bIsBounceBack ? 0.34f : 0.14f;
	FlyingSlamStartAngle = StartAngleDeg;
	FlyingSlamStartPos = DropPos;
	FlyingSlamImpactPos = ImpactPos;
	FlyingSlamHomePos = HomePos;
	BounceReturnSourceCard = SourceToRevealOnLand;
	if (bIsBounceBack && BounceReturnSourceCard.IsValid())
	{
		BounceReturnSourceCard->SetHiddenForBounceReturn(true);
	}

	UpdateCardSlamFlightAnim(0.0f);
}

void UShiftMainWidget::UpdateCardSlamFlightAnim(float InDeltaTime)
{
	if (!bFlyingSlamActive || !FlyingSlamCardWidget)
	{
		return;
	}

	FlyingSlamElapsed += InDeltaTime;
	const float P = FMath::Clamp(FlyingSlamElapsed / FMath::Max(0.05f, FlyingSlamDuration), 0.0f, 1.0f);

	if (P >= 1.0f)
	{
		StopCardSlamFlightImmediate();
		return;
	}

	FVector2D CurPos = FlyingSlamStartPos;
	float CurScale = 1.0f;
	float CurAngle = FlyingSlamStartAngle;
	float CurOpacity = 1.0f;

	if (bFlyingSlamIsBounce)
	{
		// 0.00 ~ 0.28：疾速撞向气泡；0.28 ~ 1.00：被弹飞画弧线旋转回原手牌槽
		if (P < 0.28f)
		{
			const float T = P / 0.28f;
			const float EaseIn = T * T;
			CurPos = FMath::Lerp(FlyingSlamStartPos, FlyingSlamImpactPos, EaseIn);
			CurScale = FMath::Lerp(1.02f, 0.86f, EaseIn);
			CurAngle = FMath::Lerp(FlyingSlamStartAngle, -10.0f, EaseIn);
			CurOpacity = 0.96f;
		}
		else
		{
			const float T = (P - 0.28f) / 0.72f;
			const float EaseOut = 1.0f - FMath::Pow(1.0f - T, 2.4f);
			const double ArcY = -58.0 * static_cast<double>(FMath::Sin(T * PI));
			CurPos = FMath::Lerp(FlyingSlamImpactPos, FlyingSlamHomePos, EaseOut) + FVector2D(0.0, ArcY);
			CurScale = FMath::Lerp(0.86f, 1.0f, EaseOut);
			CurAngle = FMath::Lerp(22.0f, 0.0f, EaseOut);
			CurOpacity = 0.96f;
		}
	}
	else
	{
		// 常规出牌甩拍：干脆加速拍进事件目标并收束爆发
		const float EaseIn = P * P;
		const double WhipArcY = -18.0 * static_cast<double>(FMath::Sin(P * PI));
		CurPos = FMath::Lerp(FlyingSlamStartPos, FlyingSlamImpactPos, EaseIn) + FVector2D(0.0, WhipArcY);
		CurScale = FMath::Lerp(1.04f, 0.66f, EaseIn);
		CurAngle = FMath::Lerp(FlyingSlamStartAngle, -9.0f, EaseIn);
		CurOpacity = (P < 0.72f) ? 0.96f : FMath::Lerp(0.96f, 0.0f, (P - 0.72f) / 0.28f);
	}

	if (UCanvasPanelSlot* FlySlot = Cast<UCanvasPanelSlot>(FlyingSlamCardWidget->Slot))
	{
		FlySlot->SetPosition(CurPos);
	}
	FlyingSlamCardWidget->SetRenderScale(FVector2D(CurScale, CurScale));
	FlyingSlamCardWidget->SetRenderTransformAngle(CurAngle);
	FlyingSlamCardWidget->SetRenderOpacity(CurOpacity);
}

void UShiftMainWidget::StopCardSlamFlightImmediate()
{
	const bool bWasBounce = bFlyingSlamIsBounce;
	bFlyingSlamActive = false;
	bFlyingSlamIsBounce = false;
	FlyingSlamElapsed = 0.0f;

	if (FlyingSlamCardWidget)
	{
		FlyingSlamCardWidget->SetVisibility(ESlateVisibility::Collapsed);
		FlyingSlamCardWidget->SetRenderOpacity(0.0f);
	}

	if (UShiftCardWidget* SourceCard = BounceReturnSourceCard.Get())
	{
		if (bWasBounce)
		{
			SourceCard->PlayBounceLandingPop();
		}
		else
		{
			SourceCard->SetHiddenForBounceReturn(false);
		}
	}
	BounceReturnSourceCard.Reset();
}

void UShiftMainWidget::HandleSubsystemStateChanged()
{
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	const bool bKeepActiveDragAlive =
		Subsystem &&
		Subsystem->GetFlowState() == EShiftFlowState::HandReady &&
		!Subsystem->IsMismatchBeatActive() &&
		FSlateApplication::IsInitialized() &&
		FSlateApplication::Get().IsDragDropping();

	if (!bKeepActiveDragAlive)
	{
		if (Subsystem && Subsystem->GetFlowState() != EShiftFlowState::HandReady)
		{
			HoveredCardTargetColleague = EShiftColleagueId::None;
			DraggedCardTargetColleague = EShiftColleagueId::None;
			if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping())
			{
				FSlateApplication::Get().CancelDragDrop();
			}
		}
		SetDragOverlayActive(false, true);
	}
	RefreshAllUI();
}

void UShiftMainWidget::HandleSubsystemFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift)
{
	RefreshDarkModeChrome(GetShiftSubsystem());
	BP_OnFaceModeChanged(bIsDarkMode, bIsInstantShift);
}

void UShiftMainWidget::HandleSubsystemFeedback(bool bShake, const FText& EchoText)
{
	// V3.2：ActionEcho 已迁至 3D 白板横幅；
	// V4.2：真实不切题走 0.8s 原气泡/IM 就地变红怒怼 + 大印章 + 惩罚飘字，不再顶部另弹孤立红框；
	//       仅目标同事离职等未推进阶段的轻拦截保留独立红框提示。
	if (const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		Subsystem &&
		Subsystem->GetFlowState() == EShiftFlowState::HandReady &&
		!Subsystem->IsMismatchBeatActive() &&
		!Subsystem->GetEventReactionText().IsEmpty() &&
		Subsystem->GetEventReactionRevision() != LastShownMismatchRevision)
	{
		LastShownMismatchRevision = Subsystem->GetEventReactionRevision();
		ShowMismatchPopup(Subsystem);
	}

	BP_OnFeedbackTriggered(bShake, EchoText);
}

void UShiftMainWidget::HandleSubsystemFeedbackCue(const FShiftFeedbackCueData& CueData)
{
	// 1. 可选分级音效（结合表/里与反噬语义，DA_ShiftUITheme 音频槽未配置时静默跳过）
	if (RuntimeTheme)
	{
		RuntimeTheme->PlayFeedbackCueSFX(this, CueData);
	}

	// 2. 顶层漫画爆发印章 / 闪帧 / 外圈集中线
	if (Panel_CutIn)
	{
		Panel_CutIn->PlayCue(CueData);
	}

	// 3. 分级 2D 动效反馈（确保每种玩法交互在方向、幅度、节奏与庆贺粒子上区分清晰）
	EnsureActivePerksHudCreated();
	ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
	FVector2D ViewportLocalSize = GetCachedGeometry().GetLocalSize();
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
	{
		const float DPIScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
		ViewportLocalSize = UWidgetLayoutLibrary::GetViewportSize(this) / static_cast<double>(DPIScale);
	}
	const FVector2D StageCenterOrigin(ViewportLocalSize.X * 0.5, ViewportLocalSize.Y * 0.56);

	switch (CueData.Cue)
	{
	case EShiftFeedbackCue::CardPlaySnap:
	{
		// 切题出牌命中：目标对话气泡强弹性弹出 + 像素命中火花，立刻建立“答对了方向”的爽快感
		FVector2D HitOrigin(ViewportLocalSize.X * 0.5, ViewportLocalSize.Y * 0.44);
		if (bLogicalSpeechBubbleVisible && Panel_SpeechBubble)
		{
			TriggerWidgetPop(Panel_SpeechBubble, 0.88f, 1.07f, 0.19f);
			const FGeometry BubbleGeo = Panel_SpeechBubble->GetCachedGeometry();
			if (BubbleGeo.GetLocalSize().X > 4.0)
			{
				HitOrigin = GetCachedGeometry().AbsoluteToLocal(BubbleGeo.GetAbsolutePosition()) + BubbleGeo.GetLocalSize() * 0.5;
			}
		}
		else if (bLogicalDesktopIMVisible && Panel_DesktopIM)
		{
			TriggerWidgetPop(Panel_DesktopIM, 0.90f, 1.06f, 0.19f);
			const FGeometry IMGeo = Panel_DesktopIM->GetCachedGeometry();
			if (IMGeo.GetLocalSize().X > 4.0)
			{
				HitOrigin = GetCachedGeometry().AbsoluteToLocal(IMGeo.GetAbsolutePosition()) + IMGeo.GetLocalSize() * 0.5;
			}
		}

		const TArray<FLinearColor> HitPalette = CueData.bIsDarkTarget
			? TArray<FLinearColor>{ ShiftPixelStyle::Red(), ShiftPixelStyle::BrassGold(), ShiftPixelStyle::VioletHi(), ShiftPixelStyle::PureWhite() }
			: TArray<FLinearColor>{ ShiftPixelStyle::SkyLight(), ShiftPixelStyle::BrassGold(), ShiftPixelStyle::Mint(), ShiftPixelStyle::PureWhite() };
		ShiftMainWidgetInternal::SpawnPixelSparkBurst(Aux, HitOrigin, 12, HitPalette, 180.0f, 430.0f, 130.0f, 0.48f, 0.78f);

		// [3B-1] 一段出牌若已触发 KPI 溢出且进入二段交锋，立刻在气泡旁飘出溢出转化提示（无二段卡由 DirectWinCue 统一飘出）
		if (const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
			Subsystem && Subsystem->GetFlowState() == EShiftFlowState::ShiftChoosing)
		{
			const int32 Stage1OverflowBlame = Subsystem->GetLastKPIOverflowBlameReduced();
			const int32 Stage1OverflowCarry = Subsystem->GetLastKPIOverflowCarriedNextDay();
			if (Stage1OverflowBlame > 0 || Stage1OverflowCarry > 0)
			{
				FString OverflowText;
				if (Stage1OverflowBlame > 0 && Stage1OverflowCarry > 0)
				{
					OverflowText = ShiftLoc::IsEN()
						? FString::Printf(TEXT("KPI OVERFLOW BLAME -%d NEXT +%d!"), Stage1OverflowBlame, Stage1OverflowCarry)
						: FString::Printf(TEXT("KPI溢出 消锅-%d 明日+%d!"), Stage1OverflowBlame, Stage1OverflowCarry);
				}
				else if (Stage1OverflowBlame > 0)
				{
					OverflowText = ShiftLoc::IsEN()
						? FString::Printf(TEXT("KPI OVERFLOW BLAME -%d!"), Stage1OverflowBlame)
						: FString::Printf(TEXT("KPI溢出 消锅-%d!"), Stage1OverflowBlame);
				}
				else
				{
					OverflowText = ShiftLoc::IsEN()
						? FString::Printf(TEXT("KPI OVERFLOW NEXT DAY +%d!"), Stage1OverflowCarry)
						: FString::Printf(TEXT("KPI溢出 明日+%d!"), Stage1OverflowCarry);
				}
				const FShiftStateAttribute ZeroDelta;
				ShiftMainWidgetInternal::SpawnFloatingGainPopups(
					Aux,
					Subsystem,
					RuntimeTheme.Get(),
					HitOrigin + FVector2D(0.0, -28.0),
					false,
					OverflowText,
					&ZeroDelta);
			}
		}
		break;
	}

	case EShiftFeedbackCue::GlobalFaceFlip:
		// 全局 SHIFT 翻面：手牌从左到右 36ms 错峰波浪翻牌，零受击震动
		if (Panel_HandTray)
		{
			Panel_HandTray->TriggerWaveFlipRipple();
		}
		break;

	case EShiftFeedbackCue::KeepReplyCommit:
		// 事件回答成功 / 顺着说确认：30ms 微顿帧 + 庆贺礼花（随连准加量）+ 上扬弹性震屏 + 漂浮数值弹字；踩坑则走受挫横向摇晃
		UIHitstopRemaining = CueData.bIsBackfire ? 0.025f : 0.030f;
		if (!CueData.bIsBackfire)
		{
			TriggerStageShake(EShiftFeedbackCue::KeepReplyCommit, 1.0f + FMath::Min(CueData.ComboCount, 5) * 0.06f);
			if (Panel_ChoiceDeck)
			{
				TriggerWidgetPop(Panel_ChoiceDeck, 0.84f, 1.08f, 0.28f);
			}
			const bool bBigWin = CueData.bIsDarkTarget;
			const TArray<FLinearColor> WinPalette = {
				ShiftPixelStyle::BrassGold(),
				ShiftPixelStyle::Lime(),
				ShiftPixelStyle::SkyLight(),
				ShiftPixelStyle::PureWhite(),
				ShiftPixelStyle::Green()
			};
			const int32 SparkCount = (bBigWin ? 20 : 18) + FMath::Min(CueData.ComboCount, 5) * 3;
			ShiftMainWidgetInternal::SpawnPixelSparkBurst(
				Aux,
				StageCenterOrigin,
				SparkCount,
				WinPalette,
				bBigWin ? 270.0f : 220.0f,
				bBigWin ? 580.0f : 480.0f,
				bBigWin ? 260.0f : 210.0f,
				0.92f,
				1.45f);
			ShiftMainWidgetInternal::SpawnFloatingGainPopups(
				Aux,
				GetShiftSubsystem(),
				RuntimeTheme.Get(),
				StageCenterOrigin + FVector2D(0.0, 56.0),
				false,
				CueData.StampLabel.ToString());
		}
		else
		{
			TriggerStageShake(EShiftFeedbackCue::MismatchReject);
			if (Panel_ChoiceDeck)
			{
				TriggerWidgetPop(Panel_ChoiceDeck, 0.94f, 1.03f, 0.22f);
			}
			ShiftMainWidgetInternal::SpawnFloatingGainPopups(
				Aux,
				GetShiftSubsystem(),
				RuntimeTheme.Get(),
				StageCenterOrigin + FVector2D(0.0, 42.0),
				true,
				FString());
		}
		break;

	case EShiftFeedbackCue::MismatchReject:
		// [1B-1 + V4.2]
		// - 正式不切题（bIsBackfire=true）：原事件气泡/IM 就地强抖弹出 + 警示红火花 + 惩罚飘字（作废补抽，不跳阶段）；
		// - 软容错（!bIsBackfire && bIsDarkTarget）：原事件气泡/IM 温和弹出吐槽提示 + 暖金无损退回飘字；
		// - 同事离场轻拦截（!bIsBackfire && !bIsDarkTarget）：横向摇头 + 顶部红框弹出
		TriggerStageShake(EShiftFeedbackCue::MismatchReject);
		if (CueData.bIsBackfire)
		{
			HideMismatchPopup();
			FVector2D MismatchOrigin = StageCenterOrigin + FVector2D(0.0, -32.0);
			if (bLogicalSpeechBubbleVisible && Panel_SpeechBubble)
			{
				TriggerWidgetPop(Panel_SpeechBubble, 1.12f, 0.96f, 0.22f);
				const FGeometry BubbleGeo = Panel_SpeechBubble->GetCachedGeometry();
				if (BubbleGeo.GetLocalSize().X > 4.0)
				{
					MismatchOrigin = GetCachedGeometry().AbsoluteToLocal(BubbleGeo.GetAbsolutePosition()) + BubbleGeo.GetLocalSize() * 0.5;
				}
			}
			else if (bLogicalDesktopIMVisible && Panel_DesktopIM)
			{
				TriggerWidgetPop(Panel_DesktopIM, 1.10f, 0.96f, 0.22f);
				const FGeometry IMGeo = Panel_DesktopIM->GetCachedGeometry();
				if (IMGeo.GetLocalSize().X > 4.0)
				{
					MismatchOrigin = GetCachedGeometry().AbsoluteToLocal(IMGeo.GetAbsolutePosition()) + IMGeo.GetLocalSize() * 0.5;
				}
			}

			const TArray<FLinearColor> RejectPalette = {
				ShiftPixelStyle::Red(),
				ShiftPixelStyle::Orange(),
				ShiftPixelStyle::BrassGold(),
				ShiftPixelStyle::PureWhite()
			};
			ShiftMainWidgetInternal::SpawnPixelSparkBurst(
				Aux,
				MismatchOrigin,
				16,
				RejectPalette,
				210.0f,
				480.0f,
				160.0f,
				0.58f,
				0.92f);

			const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
			const FShiftStateAttribute PunishDelta = Subsystem
				? Subsystem->GetLastMismatchPunishAttr()
				: FShiftStateAttribute();
			ShiftMainWidgetInternal::SpawnFloatingGainPopups(
				Aux,
				Subsystem,
				RuntimeTheme.Get(),
				StageCenterOrigin + FVector2D(0.0, -24.0),
				true,
				ShiftLoc::Str(TEXT("Card Voided - Draw 1"), TEXT("卡牌作废·补抽1张")),
				&PunishDelta);
		}
		else if (CueData.bIsDarkTarget)
		{
			HideMismatchPopup();
			FVector2D GraceOrigin = StageCenterOrigin + FVector2D(0.0, -28.0);
			if (bLogicalSpeechBubbleVisible && Panel_SpeechBubble)
			{
				TriggerWidgetPop(Panel_SpeechBubble, 1.08f, 0.98f, 0.20f);
				const FGeometry BubbleGeo = Panel_SpeechBubble->GetCachedGeometry();
				if (BubbleGeo.GetLocalSize().X > 4.0)
				{
					GraceOrigin = GetCachedGeometry().AbsoluteToLocal(BubbleGeo.GetAbsolutePosition()) + BubbleGeo.GetLocalSize() * 0.5;
				}
			}
			else if (bLogicalDesktopIMVisible && Panel_DesktopIM)
			{
				TriggerWidgetPop(Panel_DesktopIM, 1.07f, 0.98f, 0.20f);
				const FGeometry IMGeo = Panel_DesktopIM->GetCachedGeometry();
				if (IMGeo.GetLocalSize().X > 4.0)
				{
					GraceOrigin = GetCachedGeometry().AbsoluteToLocal(IMGeo.GetAbsolutePosition()) + IMGeo.GetLocalSize() * 0.5;
				}
			}

			const FShiftStateAttribute ZeroDelta;
			ShiftMainWidgetInternal::SpawnFloatingGainPopups(
				Aux,
				GetShiftSubsystem(),
				RuntimeTheme.Get(),
				GraceOrigin + FVector2D(0.0, -20.0),
				false,
				ShiftLoc::Str(TEXT("Free Bounce - Pick Another!"), TEXT("无损退回·换张牌!")),
				&ZeroDelta);
		}
		else if (Border_MismatchPopup)
		{
			TriggerWidgetPop(Border_MismatchPopup, 1.18f, 0.96f, 0.18f);
		}
		break;

	case EShiftFeedbackCue::ConfrontationShift:
	{
		// 二段 SHIFT 逆转裁判式高潮：55ms 拍桌顿帧 + 蓄力放大冲击震屏 + 爆发礼花与飘字 + 反噬喜剧微抖
		const float ChargeBoost = FMath::Clamp(CueData.ChargeAlpha, 0.0f, 1.0f);
		UIHitstopRemaining = 0.055f + 0.015f * ChargeBoost;
		TriggerStageShake(EShiftFeedbackCue::ConfrontationShift, 1.0f + 0.45f * ChargeBoost);
		if (Panel_ChoiceDeck)
		{
			TriggerWidgetPop(Panel_ChoiceDeck, 0.85f - 0.05f * ChargeBoost, 1.08f + 0.05f * ChargeBoost, 0.28f);
		}
		if (!CueData.bIsBackfire)
		{
			const TArray<FLinearColor> ShiftWinPalette = {
				ShiftPixelStyle::BrassGold(),
				ShiftPixelStyle::Red(),
				ShiftPixelStyle::BrassHighlight(),
				ShiftPixelStyle::Lime(),
				ShiftPixelStyle::PureWhite()
			};
			const int32 SparkCount = FMath::RoundToInt(20.0f + 10.0f * ChargeBoost + FMath::Min(CueData.ComboCount, 5) * 3.0f);
			ShiftMainWidgetInternal::SpawnPixelSparkBurst(
				Aux,
				StageCenterOrigin,
				SparkCount,
				ShiftWinPalette,
				280.0f + 80.0f * ChargeBoost,
				610.0f + 140.0f * ChargeBoost,
				250.0f + 40.0f * ChargeBoost,
				0.95f,
				1.50f + 0.25f * ChargeBoost);
		}
		ShiftMainWidgetInternal::SpawnFloatingGainPopups(
			Aux,
			GetShiftSubsystem(),
			RuntimeTheme.Get(),
			StageCenterOrigin + FVector2D(0.0, 56.0),
			CueData.bIsBackfire,
			CueData.StampLabel.ToString());
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(BackfireWobbleTimerHandle);
			if (CueData.bIsBackfire)
			{
				World->GetTimerManager().SetTimer(
					BackfireWobbleTimerHandle,
					this,
					&UShiftMainWidget::TriggerBackfireWobble,
					0.48f,
					false);
			}
		}
		break;
	}

	case EShiftFeedbackCue::BlameSpike:
		// 同事背锅命中：对应工位铭牌与锅槽弹性跳起高亮
		if (CueData.TargetColleague == EShiftColleagueId::Li && Badge_Li)
		{
			Badge_Li->TriggerBlamePop();
		}
		else if (CueData.TargetColleague == EShiftColleagueId::Zhang && Badge_Zhang)
		{
			Badge_Zhang->TriggerBlamePop();
		}
		else if (CueData.TargetColleague == EShiftColleagueId::Chen && Badge_Chen)
		{
			Badge_Chen->TriggerBlamePop();
		}
		break;

	case EShiftFeedbackCue::ColleagueBoom:
		// 同事爆煲：重度全向震动 + 模态弹窗重锤砸入
		TriggerStageShake(EShiftFeedbackCue::ColleagueBoom);
		if (Panel_ModalOverlay)
		{
			TriggerWidgetPop(Panel_ModalOverlay, 1.12f, 0.98f, 0.20f);
		}
		break;

	default:
		break;
	}
}

void UShiftMainWidget::HandleSubsystemFeedbackCleared()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BackfireWobbleTimerHandle);
	}
	if (Panel_CutIn)
	{
		Panel_CutIn->StopImmediate();
	}
	ShiftMainWidgetInternal::StopCelebrationVFXImmediate(ShiftMainWidgetInternal::GetDockAuxState(this));
	StopFlyingReplyImmediate(false);
	HideMismatchPopup();
}

void UShiftMainWidget::ShowMismatchPopup(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem || !Border_MismatchPopup)
	{
		return;
	}

	const FString CleanReaction = ShiftPixelWidgetUtils::SanitizePixelString(Subsystem->GetEventReactionText().ToString());
	if (CleanReaction.IsEmpty())
	{
		HideMismatchPopup();
		return;
	}

	const FText& ReactionSpeaker = Subsystem->GetEventReactionSpeakerName();
	const FString SpeakerName = ShiftPixelWidgetUtils::SanitizePixelString(
		(!ReactionSpeaker.IsEmpty() ? ReactionSpeaker : Subsystem->GetCurrentEvent().SpeakerName).ToString());
	const bool bIsSystemBlock =
		CleanReaction.Contains(TEXT("离职")) ||
		CleanReaction.Contains(TEXT("无法打出")) ||
		CleanReaction.Contains(TEXT("left"), ESearchCase::IgnoreCase) ||
		CleanReaction.Contains(TEXT("gone"), ESearchCase::IgnoreCase) ||
		CleanReaction.Contains(TEXT("resigned"), ESearchCase::IgnoreCase) ||
		CleanReaction.Contains(TEXT("cannot play"), ESearchCase::IgnoreCase) ||
		CleanReaction.Contains(TEXT("can't play"), ESearchCase::IgnoreCase);
	const FString DisplayLine = (!bIsSystemBlock && !SpeakerName.IsEmpty())
		? (ShiftLoc::IsEN()
			? FString::Printf(TEXT("%s: \"%s\""), *SpeakerName, *CleanReaction)
			: FString::Printf(TEXT("%s：「%s」"), *SpeakerName, *CleanReaction))
		: FString::Printf(TEXT("! %s"), *CleanReaction);

	FSlateBrush AngryBrush;
	AngryBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	AngryBrush.TintColor = FSlateColor(ShiftPixelStyle::TargetedBadgeBg());
	AngryBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
	AngryBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::Red());
	AngryBrush.OutlineSettings.Width = 3.0f;
	AngryBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	AngryBrush.OutlineSettings.bUseBrushTransparency = false;

	Border_MismatchPopup->SetBrush(AngryBrush);
	Border_MismatchPopup->SetBrushColor(FLinearColor::White);
	Border_MismatchPopup->SetPadding(FMargin(20.0f, 10.0f, 20.0f, 10.0f));
	Border_MismatchPopup->SetVisibility(ESlateVisibility::HitTestInvisible);
	bLogicalMismatchVisible = true;

	if (Txt_MismatchPopup)
	{
		Txt_MismatchPopup->SetText(FText::FromString(DisplayLine));
		Txt_MismatchPopup->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
		Txt_MismatchPopup->SetJustification(ETextJustify::Center);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_MismatchPopup,
			RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr,
			ShiftPixelStyle::FontSizeMD,
			FVector2D(1.0f, 1.0f));
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MismatchClearTimerHandle);
		World->GetTimerManager().SetTimer(
			MismatchClearTimerHandle,
			this,
			&UShiftMainWidget::HideMismatchPopup,
			FMath::Max(1.5f, MismatchPopupDuration),
			false);
	}
}

void UShiftMainWidget::HideMismatchPopup()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MismatchClearTimerHandle);
	}
	bLogicalMismatchVisible = false;
	if (Border_MismatchPopup)
	{
		Border_MismatchPopup->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_MismatchPopup)
	{
		Txt_MismatchPopup->SetText(FText::GetEmpty());
	}
}

void UShiftMainWidget::HandleCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered)
{
	const EShiftColleagueId PrevEffective = GetActiveTargetedColleague();
	if (bIsHovered) { HoveredCardTargetColleague = TargetColleague; }
	else if (HoveredCardTargetColleague == TargetColleague)
	{
		HoveredCardTargetColleague = Panel_HandTray ? Panel_HandTray->GetCurrentHoveredTargetColleague() : EShiftColleagueId::None;
	}
	if (GetActiveTargetedColleague() != PrevEffective) { RefreshAllColleagueBadges(GetShiftSubsystem()); }
}

void UShiftMainWidget::RequestResetLookAround()
{
	if (!CachedStageActor.IsValid()) { CacheSceneStageActors(false); }
	if (AShiftOfficeStageActor* StageActor = CachedStageActor.Get()) { StageActor->ResetLookAround(false); }
}

void UShiftMainWidget::TriggerStageShake(EShiftFeedbackCue ShakeCue, float ScaleMult)
{
	if (UWorld* World = GetWorld())
	{
		ActiveShakeCue = ShakeCue;
		ActiveShakeScaleMult = FMath::Clamp(ScaleMult, 0.5f, 2.0f);
		ActiveShakeStep = 0;
		StepStageShake();
		const float StepInterval = (ShakeCue == EShiftFeedbackCue::MismatchReject) ? 0.042f : 0.046f;
		World->GetTimerManager().ClearTimer(StageShakeTimerHandle);
		World->GetTimerManager().SetTimer(StageShakeTimerHandle, this, &UShiftMainWidget::StepStageShake, StepInterval, true);
	}
}

void UShiftMainWidget::UpdateShiftChargeFeedback(const UShiftGameSubsystem* Subsystem, float InDeltaTime)
{
	const bool bCharging = Subsystem && Subsystem->IsShiftCharging();
	const float ChargeAlpha = bCharging ? FMath::Clamp(Subsystem->GetShiftChargeAlpha(), 0.0f, 1.0f) : 0.0f;

	if (Border_DarkModeFrame)
	{
		if (bCharging && ChargeAlpha > 0.01f)
		{
			Border_DarkModeFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
			Border_DarkModeFrame->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			const float VignetteScale = FMath::Lerp(1.06f, 0.96f, ChargeAlpha);
			Border_DarkModeFrame->SetRenderScale(FVector2D(VignetteScale, VignetteScale));
			Border_DarkModeFrame->SetRenderOpacity(FMath::Lerp(0.35f, 1.0f, ChargeAlpha));
		}
		else if (bWasShiftChargingForAudio)
		{
			Border_DarkModeFrame->SetRenderScale(FVector2D(1.0f, 1.0f));
			Border_DarkModeFrame->SetRenderOpacity(1.0f);
			RefreshDarkModeChrome(Subsystem);
		}
	}

	// 二段蓄力达到起势点时瞄准潜在背锅同事（令对应立牌开始发抖！）
	if (bCharging && ChargeAlpha > 0.05f && Subsystem)
	{
		const FShiftReplyChoice& ShiftOpt = Subsystem->GetActiveInteraction().CurrentBranch.ShiftOption;
		const EShiftColleagueId BlameTarget = (ShiftOpt.ColleagueBlameChange > 0) ? ShiftOpt.ColleagueId : EShiftColleagueId::None;
		if (BlameTarget != EShiftColleagueId::None)
		{
			if (AShiftColleagueSpotActor* Spot = FindColleagueSpot(BlameTarget))
			{
				Spot->SetAimedTarget(true);
			}
		}
	}
	else if (bWasShiftChargingForAudio && !bCharging)
	{
		RefreshAllColleagueBadges(Subsystem);
	}

	// 蓄力蓄势低频嗡鸣音效（进入蓄力区间后触发一次）
	if (bCharging && ChargeAlpha >= 0.05f && !bChargeHumPlayedThisHold)
	{
		bChargeHumPlayedThisHold = true;
		if (RuntimeTheme)
		{
			const bool bHasChargeSfx = !RuntimeTheme->SFX_ShiftCharge.IsNull();
			RuntimeTheme->PlaySoundSlot2D(
				this,
				bHasChargeSfx ? RuntimeTheme->SFX_ShiftCharge : RuntimeTheme->SFX_GlobalFlip,
				bHasChargeSfx ? 0.85f : 0.35f,
				bHasChargeSfx ? 1.0f : 0.72f);
		}
	}
	else if (!bCharging)
	{
		bChargeHumPlayedThisHold = false;
	}

	bWasShiftChargingForAudio = bCharging;
}

void UShiftMainWidget::StepStageShake()
{
	// 按反馈分级走不同方向与力度的 2D 震动曲线，彻底告别单一微震
	static const FVector2D MismatchHeadShake[] = {
		FVector2D(-13.0, 0.0), FVector2D(12.0, 0.0), FVector2D(-8.0, 0.0), FVector2D(5.0, 0.0), FVector2D(-2.0, 0.0)
	};
	static const FVector2D KeepSuccessBounce[] = {
		FVector2D(0.0, -10.0), FVector2D(3.0, 6.0), FVector2D(-2.0, -5.0), FVector2D(1.0, 2.0)
	};
	static const FVector2D ShiftImpactPunch[] = {
		FVector2D(-14.0, 6.0), FVector2D(12.0, -5.0), FVector2D(-8.0, 4.0), FVector2D(5.0, -2.0), FVector2D(-2.0, 1.0)
	};
	static const FVector2D BoomHeavyQuake[] = {
		FVector2D(-16.0, 8.0), FVector2D(15.0, -7.0), FVector2D(-11.0, 5.0), FVector2D(8.0, -4.0), FVector2D(-4.0, 2.0), FVector2D(2.0, -1.0)
	};

	const FVector2D* Curve = ShiftImpactPunch;
	int32 CurveLen = UE_ARRAY_COUNT(ShiftImpactPunch);
	if (ActiveShakeCue == EShiftFeedbackCue::MismatchReject)
	{
		Curve = MismatchHeadShake;
		CurveLen = UE_ARRAY_COUNT(MismatchHeadShake);
	}
	else if (ActiveShakeCue == EShiftFeedbackCue::KeepReplyCommit)
	{
		Curve = KeepSuccessBounce;
		CurveLen = UE_ARRAY_COUNT(KeepSuccessBounce);
	}
	else if (ActiveShakeCue == EShiftFeedbackCue::ColleagueBoom)
	{
		Curve = BoomHeavyQuake;
		CurveLen = UE_ARRAY_COUNT(BoomHeavyQuake);
	}

	const bool bHasNext = (ActiveShakeStep < CurveLen);
	const FVector2D Offset = bHasNext ? (Curve[ActiveShakeStep++] * static_cast<double>(ActiveShakeScaleMult)) : FVector2D::ZeroVector;
	const FVector2D SubtleOffset = Offset * 0.45;

	if (ActiveShakeCue == EShiftFeedbackCue::MismatchReject)
	{
		const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		const FVector2D BubbleShakeOffset = (Subsystem && Subsystem->IsMismatchBeatActive())
			? Offset
			: SubtleOffset;
		if (Border_MismatchPopup)  { Border_MismatchPopup->SetRenderTranslation(Offset); }
		if (Panel_SpeechBubble)    { Panel_SpeechBubble->SetRenderTranslation(BubbleShakeOffset); }
		if (Panel_DesktopIM)       { Panel_DesktopIM->SetRenderTranslation(BubbleShakeOffset); }
	}
	else
	{
		if (Panel_SpeechBubble)    { Panel_SpeechBubble->SetRenderTranslation(Offset); }
		if (Panel_DesktopIM)       { Panel_DesktopIM->SetRenderTranslation(Offset); }
		if (Panel_ChoiceDeck)      { Panel_ChoiceDeck->SetRenderTranslation(Offset); }
		if (Border_MismatchPopup)  { Border_MismatchPopup->SetRenderTranslation(Offset); }
	}

	if (!bHasNext)
	{
		ActiveShakeStep = 0;
		ActiveShakeCue = EShiftFeedbackCue::None;
		if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(StageShakeTimerHandle); }
		if (CurrentInspectUIAlpha > 0.01f) { ApplyInspectUIVisuals(); }
	}
}

void UShiftMainWidget::TriggerBackfireWobble()
{
	// 二段霸气反转却被反噬后的喜剧冷汗横向微抖 + 喜剧泄气滑音（仅在仍停留于 ShiftResult 时触发）
	if (const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		Subsystem && Subsystem->GetFlowState() == EShiftFlowState::ShiftResult && Panel_ChoiceDeck)
	{
		if (RuntimeTheme)
		{
			RuntimeTheme->PlaySoundSlot2D(this, RuntimeTheme->SFX_Backfire, 0.95f, 1.0f);
		}
		TriggerStageShake(EShiftFeedbackCue::MismatchReject);
		TriggerWidgetPop(Panel_ChoiceDeck, 0.95f, 1.03f, 0.16f);
	}
}

void UShiftMainWidget::TriggerWidgetPop(UWidget* TargetWidget, float StartScale, float PeakScale, float Duration)
{
	if (UWidget* Prev = PopAnimWidget.Get())
	{
		Prev->SetRenderScale(FVector2D(1.0, 1.0));
	}
	PopAnimWidget = TargetWidget;
	PopAnimElapsed = 0.0f;
	PopAnimDuration = FMath::Max(0.06f, Duration);
	PopAnimStartScale = StartScale;
	PopAnimPeakScale = PeakScale;
	if (TargetWidget)
	{
		TargetWidget->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		TargetWidget->SetRenderScale(FVector2D(StartScale, StartScale));
	}
}

void UShiftMainWidget::UpdateWidgetPopAnim(float InDeltaTime)
{
	UWidget* Target = PopAnimWidget.Get();
	if (!Target || PopAnimDuration <= 0.0f)
	{
		PopAnimWidget.Reset();
		PopAnimDuration = 0.0f;
		return;
	}

	PopAnimElapsed += InDeltaTime;
	const float P = FMath::Clamp(PopAnimElapsed / PopAnimDuration, 0.0f, 1.0f);
	if (P >= 1.0f)
	{
		Target->SetRenderScale(FVector2D(1.0, 1.0));
		PopAnimWidget.Reset();
		PopAnimDuration = 0.0f;
		return;
	}

	const float S = (P < 0.55f)
		? FMath::Lerp(PopAnimStartScale, PopAnimPeakScale, FMath::InterpEaseOut(0.0f, 1.0f, P / 0.55f, 2.0f))
		: FMath::Lerp(PopAnimPeakScale, 1.0f, (P - 0.55f) / 0.45f);
	Target->SetRenderScale(FVector2D(S, S));
}

void UShiftMainWidget::EnsureFlyingReplyBubbleCreated()
{
	if (FlyingReplyBubble && FlyingReplyText)
	{
		return;
	}
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* HostCanvas = nullptr;
	if (Panel_DesktopIM)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_DesktopIM->GetParent());
	}
	if (!HostCanvas && Panel_SpeechBubble)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_SpeechBubble->GetParent());
	}
	if (!HostCanvas)
	{
		HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	}
	if (!HostCanvas)
	{
		return;
	}

	FlyingReplyBubble = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	FlyingReplyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	if (!FlyingReplyBubble || !FlyingReplyText)
	{
		return;
	}

	FlyingReplyText->SetJustification(ETextJustify::Center);
	FlyingReplyBubble->SetContent(FlyingReplyText);
	FlyingReplyBubble->SetVisibility(ESlateVisibility::Collapsed);
	FlyingReplyBubble->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	if (UCanvasPanelSlot* FlySlot = HostCanvas->AddChildToCanvas(FlyingReplyBubble))
	{
		FlySlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		FlySlot->SetAutoSize(true);
		FlySlot->SetAlignment(FVector2D(0.5f, 0.5f));
		FlySlot->SetZOrder(35);
	}
}

void UShiftMainWidget::StartFlyingReplyTransition(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	const FShiftChoiceTimeInteraction& Inter = Subsystem->GetActiveInteraction();
	const FString PlayerSayClean = ShiftPixelWidgetUtils::SanitizePixelString(Inter.ChosenResult.PlayerSay.ToString());
	const bool bTargetIM = bLogicalDesktopIMVisible && (Panel_DesktopIM != nullptr);
	const bool bTargetBubble = !bTargetIM && bLogicalSpeechBubbleVisible && (Panel_SpeechBubble != nullptr);
	if (PlayerSayClean.IsEmpty() || (!bTargetIM && !bTargetBubble))
	{
		return;
	}

	EnsureFlyingReplyBubbleCreated();
	if (!FlyingReplyBubble || !FlyingReplyText)
	{
		return;
	}

	// 发射期间先藏起目标对话区的玩家回话泡，落地瞬间再弹出点亮
	if (bTargetIM)
	{
		Panel_DesktopIM->SetPlayerReplyRevealed(false);
	}
	else if (bTargetBubble)
	{
		Panel_SpeechBubble->SetPlayerReplyRevealed(false);
	}

	FVector2D ViewportLocalSize = GetCachedGeometry().GetLocalSize();
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
	{
		const float DPIScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
		ViewportLocalSize = UWidgetLayoutLibrary::GetViewportSize(this) / static_cast<double>(DPIScale);
	}

	// 起点：底部主角揭晓条中心
	FlyingReplyStartPos = FVector2D(ViewportLocalSize.X * 0.5, ViewportLocalSize.Y * 0.78);
	if (Panel_ChoiceDeck)
	{
		const FGeometry MainGeo = GetCachedGeometry();
		const FGeometry ChoiceGeo = Panel_ChoiceDeck->GetCachedGeometry();
		if (MainGeo.GetLocalSize().X > 4.0 && ChoiceGeo.GetLocalSize().X > 4.0)
		{
			FlyingReplyStartPos = MainGeo.AbsoluteToLocal(
				ChoiceGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.45f)));
		}
	}

	// 终点：左侧桌面职聊窗底沿（发短信入窗）或目标在座同事气泡底沿（向同事回话）
	if (bTargetIM)
	{
		if (const UCanvasPanelSlot* IMSlot = Cast<UCanvasPanelSlot>(Panel_DesktopIM->Slot))
		{
			FlyingReplyEndPos = IMSlot->GetPosition() + FVector2D(0.0, -36.0);
		}
		else
		{
			FlyingReplyEndPos = FVector2D(ViewportLocalSize.X * 0.16, ViewportLocalSize.Y * 0.48);
		}
	}
	else
	{
		const FVector2D BubbleSize = ShiftMainWidgetInternal::ResolveWidgetCanvasSize(
			Panel_SpeechBubble, FVector2D(390.0, 210.0));
		if (const UCanvasPanelSlot* BubbleSlot = Cast<UCanvasPanelSlot>(Panel_SpeechBubble->Slot))
		{
			const double CenterOffsetX = bActiveBubbleTailLeft ? (BubbleSize.X * 0.5) : (-BubbleSize.X * 0.5);
			FlyingReplyEndPos = BubbleSlot->GetPosition() + FVector2D(CenterOffsetX, -28.0);
		}
		else
		{
			FlyingReplyEndPos = FVector2D(
				bActiveBubbleTailLeft ? ViewportLocalSize.X * 0.30 : ViewportLocalSize.X * 0.72,
				ViewportLocalSize.Y * 0.42);
		}
	}

	// 样式：顺着说用淡青蓝泡、当场变脸用暗红紫泡，带精炼前缀模拟发短信/向同事发话
	const bool bShifted = Inter.bChoseShiftFace;
	if (bShifted)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			FlyingReplyBubble,
			RuntimeTheme ? RuntimeTheme->UI_BubbleBoxDark.Get() : nullptr,
			ShiftSliceMargins::BubbleBox,
			ShiftPixelStyle::FromHex(TEXT("#6E1022")),
			FLinearColor::White,
			1.0f);
	}
	else
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			FlyingReplyBubble,
			RuntimeTheme ? RuntimeTheme->UI_BubbleBoxLight.Get() : nullptr,
			ShiftSliceMargins::BubbleBox,
			ShiftPixelStyle::SkyLight(),
			ShiftPixelStyle::SkyLight(),
			1.0f);
	}
	FlyingReplyBubble->SetPadding(FMargin(14.0f, 8.0f, 14.0f, 8.0f));

	FString Snippet = PlayerSayClean;
	if (Snippet.Len() > 18)
	{
		Snippet = Snippet.Left(17) + (ShiftLoc::IsEN() ? TEXT("...") : TEXT("…"));
	}
	FlyingReplyText->SetText(FText::FromString(ShiftLoc::IsEN()
		? FString::Printf(TEXT("\"%s\""), *Snippet)
		: FString::Printf(TEXT("「%s」"), *Snippet)));
	FlyingReplyText->SetColorAndOpacity(FSlateColor(
		bShifted ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::BubbleInk()));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		FlyingReplyText,
		RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr,
		ShiftPixelStyle::FontSizeSM,
		bShifted ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);

	bFlyingReplyActive = true;
	bFlyingReplyTargetIsIM = bTargetIM;
	FlyingReplyTargetColleague = bTargetBubble ? ActiveBubbleSpeakerId : EShiftColleagueId::None;
	FlyingReplyElapsed = 0.0f;
	FlyingReplyDuration = bShifted ? 0.38f : 0.34f;

	FlyingReplyBubble->SetVisibility(ESlateVisibility::HitTestInvisible);
	FlyingReplyBubble->SetRenderOpacity(0.0f);
	FlyingReplyBubble->SetRenderScale(FVector2D(0.78, 0.78));
	if (UCanvasPanelSlot* FlySlot = Cast<UCanvasPanelSlot>(FlyingReplyBubble->Slot))
	{
		FlySlot->SetPosition(FlyingReplyStartPos);
	}
}

namespace ShiftReplyFlightInternal
{
	static bool bDeliveredCurrentFlight = false;
}

void UShiftMainWidget::UpdateFlyingReplyAnim(float InDeltaTime)
{
	if (!bFlyingReplyActive || !FlyingReplyBubble)
	{
		ShiftReplyFlightInternal::bDeliveredCurrentFlight = false;
		return;
	}

	if (FlyingReplyElapsed <= KINDA_SMALL_NUMBER)
	{
		ShiftReplyFlightInternal::bDeliveredCurrentFlight = false;
	}

	FlyingReplyElapsed += InDeltaTime;
	const float SafeDuration = FMath::Max(0.10f, FlyingReplyDuration);
	const float T = FMath::Clamp(FlyingReplyElapsed / SafeDuration, 0.0f, 1.0f);
	// 平滑缓入缓出轨迹，告别生硬起停
	const float Eased = FMath::InterpEaseInOut(0.0f, 1.0f, T, 2.35f);

	FVector2D Pos = FMath::Lerp(FlyingReplyStartPos, FlyingReplyEndPos, Eased);
	Pos.Y -= 44.0 * 4.0 * static_cast<double>(T) * static_cast<double>(1.0f - T);

	// 前 18% 轻盈弹起出现，中段平滑巡航，末 28% 柔和缩小淡入目标气泡
	float Scale = 1.0f;
	float Opacity = 1.0f;
	if (T < 0.18f)
	{
		const float SubT = FMath::InterpEaseOut(0.0f, 1.0f, T / 0.18f, 2.0f);
		Scale = FMath::Lerp(0.78f, 1.03f, SubT);
		Opacity = SubT;
	}
	else if (T < 0.72f)
	{
		const float SubT = (T - 0.18f) / 0.54f;
		Scale = FMath::Lerp(1.03f, 0.94f, SubT);
		Opacity = 1.0f;
	}
	else
	{
		const float SubT = FMath::InterpEaseIn(0.0f, 1.0f, (T - 0.72f) / 0.28f, 1.8f);
		Scale = FMath::Lerp(0.94f, 0.80f, SubT);
		Opacity = FMath::Lerp(1.0f, 0.0f, SubT);
	}

	if (UCanvasPanelSlot* FlySlot = Cast<UCanvasPanelSlot>(FlyingReplyBubble->Slot))
	{
		FlySlot->SetPosition(Pos);
	}
	FlyingReplyBubble->SetRenderScale(FVector2D(Scale, Scale));
	FlyingReplyBubble->SetRenderOpacity(Opacity);

	// 在飞信末段淡入（72%）提前触发目标回复气泡的平滑手风琴展开，实现无缝衔接
	if (T >= 0.72f && !ShiftReplyFlightInternal::bDeliveredCurrentFlight)
	{
		ShiftReplyFlightInternal::bDeliveredCurrentFlight = true;
		RevealDeliveredPlayerReply();
	}

	if (T >= 1.0f)
	{
		bFlyingReplyActive = false;
		FlyingReplyBubble->SetVisibility(ESlateVisibility::Collapsed);
		if (!ShiftReplyFlightInternal::bDeliveredCurrentFlight)
		{
			ShiftReplyFlightInternal::bDeliveredCurrentFlight = true;
			RevealDeliveredPlayerReply();
		}
	}
}

void UShiftMainWidget::RevealDeliveredPlayerReply()
{
	if (bFlyingReplyTargetIsIM)
	{
		if (Panel_DesktopIM)
		{
			Panel_DesktopIM->SetPlayerReplyRevealed(true);
			TriggerWidgetPop(Panel_DesktopIM, 0.986f, 1.016f, 0.22f);
		}
	}
	else
	{
		if (Panel_SpeechBubble)
		{
			Panel_SpeechBubble->SetPlayerReplyRevealed(true);
			TriggerWidgetPop(Panel_SpeechBubble, 0.986f, 1.018f, 0.22f);
		}
		if (AShiftColleagueSpotActor* Spot = FindColleagueSpot(FlyingReplyTargetColleague))
		{
			Spot->TriggerTalkBounce();
		}
	}
	UpdateWorldProjectedWidgets();
}

void UShiftMainWidget::StopFlyingReplyImmediate(bool bRevealPending)
{
	const bool bWasActive = bFlyingReplyActive;
	const bool bAlreadyDelivered = ShiftReplyFlightInternal::bDeliveredCurrentFlight;
	bFlyingReplyActive = false;
	ShiftReplyFlightInternal::bDeliveredCurrentFlight = false;
	if (FlyingReplyBubble)
	{
		FlyingReplyBubble->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (bWasActive && bRevealPending && !bAlreadyDelivered)
	{
		RevealDeliveredPlayerReply();
	}
}

void UShiftMainWidget::ApplyInspectUIVisuals()
{
	const float Alpha = FMath::Clamp(CurrentInspectUIAlpha, 0.0f, 1.0f);
	const float DialogOpacity = FMath::Clamp(1.0f - Alpha * 1.25f, 0.0f, 1.0f);
	const double DialogSlideY = FMath::RoundToDouble(-18.0 * static_cast<double>(Alpha));

	auto ApplyDialogInspect = [this, Alpha, DialogOpacity, DialogSlideY](UWidget* Panel, bool bLogical, ESlateVisibility NormalVis)
	{
		if (!Panel) { return; }
		if (!bLogical) { Panel->SetVisibility(ESlateVisibility::Collapsed); Panel->SetRenderOpacity(1.0f); return; }
		if (DialogOpacity <= 0.01f) { Panel->SetRenderOpacity(0.0f); Panel->SetVisibility(ESlateVisibility::Collapsed); }
		else if (Alpha > 0.05f) { Panel->SetVisibility(ESlateVisibility::HitTestInvisible); Panel->SetRenderOpacity(DialogOpacity); }
		else { Panel->SetVisibility(NormalVis); Panel->SetRenderOpacity(1.0f); }
		if (ActiveShakeStep == 0) { Panel->SetRenderTranslation(FVector2D(0.0, DialogSlideY)); }
	};

	ApplyDialogInspect(Panel_SpeechBubble, bLogicalSpeechBubbleVisible, ESlateVisibility::Visible);
	ApplyDialogInspect(Panel_DesktopIM, bLogicalDesktopIMVisible, ESlateVisibility::Visible);
	ApplyDialogInspect(Panel_ChoiceDeck, bLogicalChoiceDeckVisible, ESlateVisibility::SelfHitTestInvisible);
	ApplyDialogInspect(Border_MismatchPopup, bLogicalMismatchVisible, ESlateVisibility::HitTestInvisible);
	ApplyDialogInspect(ActivePerksBarContainer, bLogicalActivePerksVisible, ESlateVisibility::SelfHitTestInvisible);
	ApplyDialogInspect(Btn_TopMenuToggle, bLogicalTopMenuVisible, ESlateVisibility::Visible);
	{
		ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
		if (UBorder* BackingBoard = Aux.HandTrayBackingBoard.Get())
		{
			if (Aux.bLogicalBackingBoardVisible)
			{
				BackingBoard->SetRenderOpacity(FMath::Lerp(1.0f, 0.16f, Alpha));
				BackingBoard->SetRenderTranslation(FVector2D(0.0, 30.0 * static_cast<double>(Alpha)));
			}
		}
		if (UBorder* DebuffDock = Aux.DebuffDockContainer.Get())
		{
			if (Aux.bLogicalDebuffDockVisible)
			{
				if (Alpha > 0.05f)
				{
					DebuffDock->SetVisibility(ESlateVisibility::HitTestInvisible);
					DebuffDock->SetRenderOpacity(FMath::Lerp(1.0f, 0.16f, Alpha));
					DebuffDock->SetRenderTranslation(FVector2D(0.0, 30.0 * static_cast<double>(Alpha)));
				}
				else
				{
					DebuffDock->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
					DebuffDock->SetRenderOpacity(1.0f);
				}
			}
		}
	}
	if (Alpha > 0.05f && ActivePerkTooltipBorder)
	{
		ActivePerkTooltipBorder->SetVisibility(ESlateVisibility::Collapsed);
		HoveredActivePerkId = NAME_None;
		HoveredActiveDebuffType = EShiftColleagueDebuffType::None;
	}
	if (Panel_HandTray)   { Panel_HandTray->SetInspectBlurAlpha(Alpha); }
	// 巡视环顾时自动同步所有同事铭牌聚光态（移开视线巡视办公室 -> 全部铭牌平滑恢复清晰）
	if (const UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		const bool bSpotlightBadgesActive =
			(Subsystem->GetFlowState() == EShiftFlowState::HandReady) &&
			(Alpha <= 0.05f);
		if (Badge_Li)    { Badge_Li->SetSpotlightContext(bSpotlightBadgesActive, ActiveBubbleSpeakerId == EShiftColleagueId::Li); }
		if (Badge_Zhang) { Badge_Zhang->SetSpotlightContext(bSpotlightBadgesActive, ActiveBubbleSpeakerId == EShiftColleagueId::Zhang); }
		if (Badge_Chen)  { Badge_Chen->SetSpotlightContext(bSpotlightBadgesActive, ActiveBubbleSpeakerId == EShiftColleagueId::Chen); }
	}
	if (Panel_BottomDock)
	{
		Panel_BottomDock->SetInspectTipActive(Alpha > 0.20f);
		Panel_BottomDock->SetRenderOpacity(FMath::Lerp(1.0f, 0.16f, Alpha));
		Panel_BottomDock->SetRenderTranslation(FVector2D(0.0, 30.0 * static_cast<double>(Alpha)));
	}
}

UShiftDailyDraftWidget* UShiftMainWidget::EnsureDailyDraftWidgetCreated()
{
	if (Panel_DailyDraft)
	{
		return Panel_DailyDraft.Get();
	}
	if (RuntimeDailyDraftWidget)
	{
		return RuntimeDailyDraftWidget.Get();
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_ModalOverlay)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_ModalOverlay->GetParent());
	}
	if (!HostCanvas)
	{
		return nullptr;
	}

	APlayerController* OwningPC = GetOwningPlayer();
	RuntimeDailyDraftWidget = OwningPC
		? CreateWidget<UShiftDailyDraftWidget>(OwningPC, UShiftDailyDraftWidget::StaticClass())
		: CreateWidget<UShiftDailyDraftWidget>(GetWorld(), UShiftDailyDraftWidget::StaticClass());
	if (!RuntimeDailyDraftWidget)
	{
		return nullptr;
	}

	RuntimeDailyDraftWidget->InitPanel(RuntimeTheme.Get());
	RuntimeDailyDraftWidget->SetVisibility(ESlateVisibility::Collapsed);

	if (UCanvasPanelSlot* DraftSlot = HostCanvas->AddChildToCanvas(RuntimeDailyDraftWidget))
	{
		DraftSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		DraftSlot->SetOffsets(FMargin(0.0f));
		DraftSlot->SetZOrder(32);
	}

	return RuntimeDailyDraftWidget.Get();
}

void UShiftMainWidget::EnsureActivePerksHudCreated()
{
	ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
	if (ActivePerksBarContainer && ActivePerksRow && ActiveDebuffsRow && ActivePerkTooltipBorder &&
		Aux.HandTrayBackingBoard.IsValid() && Aux.DebuffDockContainer.IsValid() && Aux.SpotlightScrimImage.IsValid() &&
		Aux.bCelebrationPoolsInitialized)
	{
		return;
	}
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_DesktopIM)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_DesktopIM->GetParent());
	}
	if (!HostCanvas)
	{
		return;
	}

	// -1. [V4 B方案] 选卡聚光焦点压暗遮罩（Z=0，位于 3D 背景之上、全部 2D HUD/对话/手牌之下，柔边护住左下显示器与正中白板）
	if (!Aux.SpotlightScrimImage.IsValid())
	{
		if (UImage* ScrimImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_SpotlightScrim")))
		{
			UTexture2D* ScrimTex = RuntimeTheme ? RuntimeTheme->UI_SpotlightScrim.Get() : nullptr;
			if (ScrimTex)
			{
				FSlateBrush ScrimBrush;
				ScrimBrush.SetResourceObject(ScrimTex);
				ScrimBrush.DrawAs = ESlateBrushDrawType::Image;
				ScrimBrush.TintColor = FSlateColor(FLinearColor::White);
				ScrimImg->SetBrush(ScrimBrush);
			}
			else
			{
				FSlateBrush FallbackScrim;
				FallbackScrim.DrawAs = ESlateBrushDrawType::Box;
				FallbackScrim.TintColor = FSlateColor(FLinearColor(0.03f, 0.05f, 0.10f, 0.44f));
				ScrimImg->SetBrush(FallbackScrim);
			}
			ScrimImg->SetVisibility(ESlateVisibility::Collapsed);
			ScrimImg->SetRenderOpacity(0.0f);

			if (UCanvasPanelSlot* ScrimSlot = HostCanvas->AddChildToCanvas(ScrimImg))
			{
				ScrimSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
				ScrimSlot->SetOffsets(FMargin(0.0f));
				ScrimSlot->SetZOrder(0);
			}
			Aux.SpotlightScrimImage = ScrimImg;
		}
	}

	// 0. 底部工位控制台底板（贴地磨砂暗钢板 + 顶边棱线 + 48px 控制台抬头条 + 内凹托盘井，彻底告别笨重黄色包角框）
	if (!Aux.HandTrayBackingBoard.IsValid())
	{
		UBorder* BackingBoard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_HandTrayBackingBoard"));
		UVerticalBox* BoardVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		USizeBox* AccentSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* TopAccent = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		USizeBox* HeaderSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* HeaderBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UHorizontalBox* HeaderHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UHorizontalBox* LeftCleanBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* LeftLedSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* LeftLed = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UTextBlock* LeftLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		USpacer* HeaderCenterSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		UHorizontalBox* RightModeBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UTextBlock* RightLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		USizeBox* RightLedSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* RightLed = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		USizeBox* DividerSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* TopDivider = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		USizeBox* BayRimSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* BayInnerRim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UBorder* CardBay = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());

		if (BackingBoard && BoardVBox && AccentSize && TopAccent && HeaderSize && HeaderBar && HeaderHBox &&
			LeftCleanBox && LeftLedSize && LeftLed && LeftLabel && HeaderCenterSpacer &&
			RightModeBox && RightLabel && RightLedSize && RightLed &&
			DividerSize && TopDivider && BayRimSize && BayInnerRim && CardBay)
		{
			// 顶边 2px 金属棱线
			AccentSize->SetHeightOverride(2.0f);
			AccentSize->SetContent(TopAccent);
			if (UVerticalBoxSlot* S = BoardVBox->AddChildToVerticalBox(AccentSize))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
			}

			// 48px 控制台抬头条（左：常态工位灯，中：留白托住 SHIFT，右：模式状态灯）
			LeftLedSize->SetWidthOverride(7.0f);
			LeftLedSize->SetHeightOverride(7.0f);
			LeftLedSize->SetContent(LeftLed);
			if (UHorizontalBoxSlot* S = LeftCleanBox->AddChildToHorizontalBox(LeftLedSize))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
			}
			if (UHorizontalBoxSlot* S = LeftCleanBox->AddChildToHorizontalBox(LeftLabel))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}
			if (UHorizontalBoxSlot* S = HeaderHBox->AddChildToHorizontalBox(LeftCleanBox))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}

			if (UHorizontalBoxSlot* S = HeaderHBox->AddChildToHorizontalBox(HeaderCenterSpacer))
			{
				S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}

			if (UHorizontalBoxSlot* S = RightModeBox->AddChildToHorizontalBox(RightLabel))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
			}
			RightLedSize->SetWidthOverride(7.0f);
			RightLedSize->SetHeightOverride(7.0f);
			RightLedSize->SetContent(RightLed);
			if (UHorizontalBoxSlot* S = RightModeBox->AddChildToHorizontalBox(RightLedSize))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}
			if (UHorizontalBoxSlot* S = HeaderHBox->AddChildToHorizontalBox(RightModeBox))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}

			HeaderBar->SetPadding(FMargin(16.0f, 0.0f, 16.0f, 0.0f));
			HeaderBar->SetContent(HeaderHBox);
			HeaderSize->SetHeightOverride(42.0f);
			HeaderSize->SetContent(HeaderBar);
			if (UVerticalBoxSlot* S = BoardVBox->AddChildToVerticalBox(HeaderSize))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
			}

			// 2px 深墨分隔缝 + 1px 微亮内缘反光
			DividerSize->SetHeightOverride(2.0f);
			DividerSize->SetContent(TopDivider);
			if (UVerticalBoxSlot* S = BoardVBox->AddChildToVerticalBox(DividerSize))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
			}

			BayRimSize->SetHeightOverride(1.0f);
			BayRimSize->SetContent(BayInnerRim);
			if (UVerticalBoxSlot* S = BoardVBox->AddChildToVerticalBox(BayRimSize))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
			}

			// 下半部内凹卡牌托盘井（撑满剩余高度）
			CardBay->SetPadding(FMargin(6.0f, 4.0f, 6.0f, 0.0f));
			if (UVerticalBoxSlot* S = BoardVBox->AddChildToVerticalBox(CardBay))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
				S->SetVerticalAlignment(VAlign_Fill);
				S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}

			BackingBoard->SetContent(BoardVBox);
			BackingBoard->SetVisibility(ESlateVisibility::Collapsed);
			BackingBoard->SetRenderTransformPivot(FVector2D(0.5f, 1.0f));

			if (UCanvasPanelSlot* BoardSlot = HostCanvas->AddChildToCanvas(BackingBoard))
			{
				BoardSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
				BoardSlot->SetAlignment(FVector2D(0.5f, 1.0f));
				BoardSlot->SetAutoSize(false);
				BoardSlot->SetSize(FVector2D(892.0, 266.0));
				BoardSlot->SetPosition(FVector2D(0.0, 0.0));
				BoardSlot->SetZOrder(5);
			}

			Aux.HandTrayBackingBoard = BackingBoard;
			Aux.BackingTopAccent = TopAccent;
			Aux.BackingHeaderSize = HeaderSize;
			Aux.BackingHeaderBar = HeaderBar;
			Aux.BackingDividerSize = DividerSize;
			Aux.BackingTopDivider = TopDivider;
			Aux.BackingRimSize = BayRimSize;
			Aux.BackingBayInnerRim = BayInnerRim;
			Aux.BackingCardBay = CardBay;
			Aux.HeaderLeftCleanBox = LeftCleanBox;
			Aux.HeaderLeftLed = LeftLed;
			Aux.HeaderLeftLabel = LeftLabel;
			Aux.HeaderRightModeBox = RightModeBox;
			Aux.HeaderRightLed = RightLed;
			Aux.HeaderRightLabel = RightLabel;
			Aux.bBackingModeInitialized = false;

			ShiftMainWidgetInternal::ApplyWorkstationDockChrome(
				Aux,
				false,
				RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr);
		}
	}

	// 0.5 懒初始化 2D 像素庆贺粒子与漂浮收益弹字池（ZOrder=38~39，位于 CutIn 印章下方、全部 HUD 上方）
	ShiftMainWidgetInternal::EnsureCelebrationPoolsCreated(WidgetTree, HostCanvas, Aux);

	// 1. 左上角常驻锦囊徽章栏（专注展示每日下班获得的常驻被动）
	if (!ActivePerksBarContainer || !ActivePerksRow)
	{
		ActivePerksBarContainer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_ActivePerksBar"));
		ActivePerksRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Box_ActivePerksRow"));
		if (ActivePerksBarContainer && ActivePerksRow)
		{
			ActivePerksBarContainer->SetContent(ActivePerksRow);
			ActivePerksBarContainer->SetVisibility(ESlateVisibility::Collapsed);
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				ActivePerksBarContainer,
				nullptr,
				FMargin(0.0f),
				FLinearColor::Transparent);
			ActivePerksBarContainer->SetPadding(FMargin(0.0f));

			if (UCanvasPanelSlot* BarSlot = HostCanvas->AddChildToCanvas(ActivePerksBarContainer))
			{
				BarSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
				BarSlot->SetAutoSize(true);
				BarSlot->SetAlignment(FVector2D(0.0f, 0.0f));
				BarSlot->SetPosition(FVector2D(20.0, 16.0));
				BarSlot->SetZOrder(8);
			}
		}
	}

	// 2. 底部卡牌底板上的高对比「负面」怨念警戒栏（独立容器，带放大缩小弹入动效）
	if (!Aux.DebuffDockContainer.IsValid() || !ActiveDebuffsRow)
	{
		UBorder* DebuffDock = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_ActiveDebuffDock"));
		ActiveDebuffsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Box_ActiveDebuffsRow"));
		if (DebuffDock && ActiveDebuffsRow)
		{
			DebuffDock->SetContent(ActiveDebuffsRow);
			DebuffDock->SetVisibility(ESlateVisibility::Collapsed);
			DebuffDock->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				DebuffDock,
				nullptr,
				FMargin(0.0f),
				FLinearColor::Transparent);
			DebuffDock->SetPadding(FMargin(0.0f));

			if (UCanvasPanelSlot* DebuffSlot = HostCanvas->AddChildToCanvas(DebuffDock))
			{
				DebuffSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
				DebuffSlot->SetAutoSize(true);
				DebuffSlot->SetAlignment(FVector2D(0.0f, 1.0f));
				// 上移至 -306px，给悬停抬升后的手牌顶部留足呼吸间隙避免顶撞
				DebuffSlot->SetPosition(FVector2D(-440.0, -306.0));
				DebuffSlot->SetZOrder(8);
			}

			Aux.DebuffDockContainer = DebuffDock;
		}
	}

	// 3. 像素风悬停详情浮窗（悬停锦囊时开在左上，悬停底板负面时自动开在负面栏正上方）
	if (!ActivePerkTooltipBorder)
	{
		ActivePerkTooltipBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_ActivePerkTooltip"));
		USizeBox* TipSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UVerticalBox* TipVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Txt_PerkTooltipTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Txt_PerkTooltipStatus = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Txt_PerkTooltipDesc = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Txt_PerkTooltipFlavor = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (ActivePerkTooltipBorder && TipSizeBox && TipVBox && Txt_PerkTooltipTitle && Txt_PerkTooltipStatus && Txt_PerkTooltipDesc && Txt_PerkTooltipFlavor)
		{
			TipSizeBox->SetMaxDesiredWidth(380.0f);
			TipSizeBox->SetContent(TipVBox);

			Txt_PerkTooltipTitle->SetAutoWrapText(true);
			Txt_PerkTooltipStatus->SetAutoWrapText(true);
			Txt_PerkTooltipDesc->SetAutoWrapText(true);
			Txt_PerkTooltipFlavor->SetAutoWrapText(true);

			if (UVerticalBoxSlot* S = TipVBox->AddChildToVerticalBox(Txt_PerkTooltipTitle))
			{
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
			}
			if (UVerticalBoxSlot* S = TipVBox->AddChildToVerticalBox(Txt_PerkTooltipStatus))
			{
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
			}
			if (UVerticalBoxSlot* S = TipVBox->AddChildToVerticalBox(Txt_PerkTooltipDesc))
			{
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
			}
			TipVBox->AddChildToVerticalBox(Txt_PerkTooltipFlavor);

			ActivePerkTooltipBorder->SetContent(TipSizeBox);
			ActivePerkTooltipBorder->SetVisibility(ESlateVisibility::Collapsed);

			if (UCanvasPanelSlot* TipSlot = HostCanvas->AddChildToCanvas(ActivePerkTooltipBorder))
			{
				TipSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
				TipSlot->SetAutoSize(true);
				TipSlot->SetAlignment(FVector2D(0.0f, 0.0f));
				TipSlot->SetPosition(FVector2D(20.0, 64.0));
				TipSlot->SetZOrder(9);
			}
		}
	}
}

void UShiftMainWidget::RefreshActivePerksBar(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	EnsureActivePerksHudCreated();

	ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
	const TArray<FShiftActivePerkRuntime>& ActivePerks = Subsystem->GetActivePerks();
	const TArray<FShiftActiveColleagueDebuff>& ActiveDebuffs = Subsystem->GetActiveColleagueDebuffs();
	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const bool bHideForOverlay = (
		FlowState == EShiftFlowState::TitleScreen ||
		FlowState == EShiftFlowState::MorningStory ||
		FlowState == EShiftFlowState::ModalPopup ||
		FlowState == EShiftFlowState::DailyDraft);
	const bool bHasPerks = !ActivePerks.IsEmpty();
	const bool bHasDebuffs = !ActiveDebuffs.IsEmpty();

	bLogicalActivePerksVisible = (bHasPerks && !bHideForOverlay);
	Aux.bLogicalDebuffDockVisible = (bHasDebuffs && !bHideForOverlay);

	// 追踪新增负面位掩码：一旦新增负面立刻触发「放大后缩小」弹入动效
	uint32 NewDebuffMask = 0;
	for (const FShiftActiveColleagueDebuff& Debuff : ActiveDebuffs)
	{
		NewDebuffMask |= (1u << static_cast<uint32>(Debuff.SourceColleague));
	}
	if ((NewDebuffMask & ~Aux.PrevDebuffBitmask) != 0)
	{
		Aux.DebuffPopRemaining = 0.96f;
	}
	Aux.PrevDebuffBitmask = NewDebuffMask;

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const UObject* FontAsset = RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr;

	// --- 1. 左上角常驻锦囊栏 ---
	ActivePerkBadgeEntries.Reset();
	if (ActivePerksBarContainer && ActivePerksRow && WidgetTree)
	{
		ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, ActivePerksRow);
		if (bLogicalActivePerksVisible)
		{
			ShiftPixelWidgetUtils::AppendPixelChipPill(
				WidgetTree,
				ActivePerksRow,
				RuntimeTheme.Get(),
				ShiftLoc::Str(TEXT("PERKS"), TEXT("锦囊")),
				ShiftPixelStyle::PillPurple(),
				FMargin(8.0f, 4.0f, 8.0f, 4.0f),
				6.0f,
				ShiftPixelStyle::FontSizeXS,
				ShiftPixelStyle::BrassHighlight());

			for (const FShiftActivePerkRuntime& Active : ActivePerks)
			{
				FShiftPerkDefinition Def;
				if (!GameData || !GameData->GetPerkDefinition(Active.PerkId, Def))
				{
					continue;
				}

				const bool bHasDailyLimit = (Def.DailyCharges > 0);
				const bool bSpentToday = (bHasDailyLimit && Active.RemainingChargesToday <= 0);

				UBorder* BadgeBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
				UHorizontalBox* BadgeInner = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
				UImage* IconImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
				UTextBlock* NameTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				UTextBlock* ChargeTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				if (!BadgeBorder || !BadgeInner || !IconImg || !NameTxt || !ChargeTxt)
				{
					continue;
				}

				UTexture2D* BadgeTex = RuntimeTheme ? RuntimeTheme->UI_BadgeNormal.Get() : nullptr;
				ShiftPixelWidgetUtils::ApplyNineSliceBorder(
					BadgeBorder,
					BadgeTex,
					ShiftSliceMargins::Badge,
					ShiftPixelStyle::PanelBg(),
					bSpentToday ? FLinearColor(0.68f, 0.70f, 0.76f, 1.0f) : FLinearColor::White,
					1.0f);
				BadgeBorder->SetPadding(FMargin(10.0f, 6.0f, 12.0f, 7.0f));
				BadgeBorder->SetRenderOpacity(bSpentToday ? 0.58f : 1.0f);
				BadgeBorder->SetVisibility(ESlateVisibility::Visible);
				BadgeBorder->SetContent(BadgeInner);

				UTexture2D* IconTex = RuntimeTheme ? RuntimeTheme->ResolvePerkIcon(Def.IconType) : nullptr;
				ShiftPixelWidgetUtils::ApplyCrispImage(IconImg, IconTex, FVector2D(22.0f, 22.0f));
				if (UHorizontalBoxSlot* S = BadgeInner->AddChildToHorizontalBox(IconImg))
				{
					S->SetVerticalAlignment(VAlign_Center);
					S->SetPadding(FMargin(0.0f, 0.0f, 5.0f, 0.0f));
				}

				NameTxt->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Def.Title.ToString())));
				NameTxt->SetColorAndOpacity(FSlateColor(
					bSpentToday ? ShiftPixelStyle::Muted() : ShiftPixelStyle::PaperCream()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(NameTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
				if (UHorizontalBoxSlot* S = BadgeInner->AddChildToHorizontalBox(NameTxt))
				{
					S->SetVerticalAlignment(VAlign_Center);
					S->SetPadding(FMargin(0.0f, 0.0f, 5.0f, 0.0f));
				}

				if (bHasDailyLimit)
				{
					ChargeTxt->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"), Active.RemainingChargesToday, Def.DailyCharges)));
					ChargeTxt->SetColorAndOpacity(FSlateColor(
						bSpentToday ? ShiftPixelStyle::Muted() : ShiftPixelStyle::Lime()));
				}
				else
				{
					ChargeTxt->SetText(FText::FromString(ShiftLoc::Pick(TEXT("PASSIVE"), TEXT("常驻"))));
					ChargeTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassGold()));
				}
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(ChargeTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
				if (UHorizontalBoxSlot* S = BadgeInner->AddChildToHorizontalBox(ChargeTxt))
				{
					S->SetVerticalAlignment(VAlign_Center);
				}

				if (UHorizontalBoxSlot* BarItemSlot = ActivePerksRow->AddChildToHorizontalBox(BadgeBorder))
				{
					BarItemSlot->SetVerticalAlignment(VAlign_Center);
					BarItemSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
				}

				FActivePerkBadgeEntry Entry;
				Entry.BadgeBorder = BadgeBorder;
				Entry.PerkId = Active.PerkId;
				ActivePerkBadgeEntries.Add(Entry);
			}

			ActivePerksBarContainer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			ActivePerksBarContainer->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// --- 2. 底部卡牌底板上的高对比「负面」怨念警戒栏（更大字体 + 警示红金粗框 + 28x28 同事头像） ---
	ActiveDebuffBadgeEntries.Reset();
	if (UBorder* DebuffDock = Aux.DebuffDockContainer.Get(); DebuffDock && ActiveDebuffsRow && WidgetTree)
	{
		ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, ActiveDebuffsRow);
		if (Aux.bLogicalDebuffDockVisible)
		{
			// 左侧醒目亮红「负面」警示头牌（带 18x18 感叹号图标 + 12pt 亮白字）
			UBorder* TagBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			UHorizontalBox* TagInner = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			UImage* WarnIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			UTextBlock* TagTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			if (TagBorder && TagInner && WarnIcon && TagTxt)
			{
				FSlateBrush TagBrush;
				TagBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
				TagBrush.TintColor = FSlateColor(ShiftPixelStyle::Red());
				TagBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::BrassHighlight());
				TagBrush.OutlineSettings.Width = 2.0f;
				TagBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
				TagBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
				TagBrush.OutlineSettings.bUseBrushTransparency = false;
				TagBorder->SetBrush(TagBrush);
				TagBorder->SetBrushColor(FLinearColor::White);
				TagBorder->SetPadding(FMargin(9.0f, 6.0f, 10.0f, 6.0f));
				TagBorder->SetContent(TagInner);

				UTexture2D* WarnTex = RuntimeTheme ? RuntimeTheme->Icon_BoomWarn.Get() : nullptr;
				ShiftPixelWidgetUtils::ApplyCrispImage(WarnIcon, WarnTex, FVector2D(18.0f, 18.0f));
				if (UHorizontalBoxSlot* S = TagInner->AddChildToHorizontalBox(WarnIcon))
				{
					S->SetVerticalAlignment(VAlign_Center);
					S->SetPadding(FMargin(0.0f, 0.0f, 4.0f, 0.0f));
				}

				TagTxt->SetText(FText::FromString(ShiftLoc::Pick(TEXT("DEBUFF"), TEXT("负面"))));
				TagTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(TagTxt, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
				if (UHorizontalBoxSlot* S = TagInner->AddChildToHorizontalBox(TagTxt))
				{
					S->SetVerticalAlignment(VAlign_Center);
				}

				if (UHorizontalBoxSlot* BarItemSlot = ActiveDebuffsRow->AddChildToHorizontalBox(TagBorder))
				{
					BarItemSlot->SetVerticalAlignment(VAlign_Center);
					BarItemSlot->SetPadding(FMargin(0.0f, 0.0f, 7.0f, 0.0f));
				}
			}

			for (const FShiftActiveColleagueDebuff& Debuff : ActiveDebuffs)
			{
				UBorder* BadgeBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
				UHorizontalBox* BadgeInner = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
				UImage* IconImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
				UTextBlock* NameTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				UTextBlock* EffectTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				if (!BadgeBorder || !BadgeInner || !IconImg || !NameTxt || !EffectTxt)
				{
					continue;
				}

				// 高饱和深绯红底 + 明亮黄铜金粗描边，在深色卡牌底板上极其醒目
				FSlateBrush DebuffBrush;
				DebuffBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
				DebuffBrush.TintColor = FSlateColor(ShiftPixelStyle::FromHex(TEXT("#7A1024")));
				DebuffBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::BrassGold());
				DebuffBrush.OutlineSettings.Width = 2.5f;
				DebuffBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
				DebuffBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
				DebuffBrush.OutlineSettings.bUseBrushTransparency = false;
				BadgeBorder->SetBrush(DebuffBrush);
				BadgeBorder->SetBrushColor(FLinearColor::White);
				BadgeBorder->SetPadding(FMargin(10.0f, 5.0f, 12.0f, 5.0f));
				BadgeBorder->SetVisibility(ESlateVisibility::Visible);
				BadgeBorder->SetContent(BadgeInner);

				UTexture2D* AvatarTex = RuntimeTheme ? RuntimeTheme->GetColleagueAvatar(Debuff.SourceColleague, true) : nullptr;
				ShiftPixelWidgetUtils::ApplyCrispImage(IconImg, AvatarTex, FVector2D(26.0f, 26.0f));
				if (UHorizontalBoxSlot* S = BadgeInner->AddChildToHorizontalBox(IconImg))
				{
					S->SetVerticalAlignment(VAlign_Center);
					S->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
				}

				const FString TitleStr = ShiftPixelWidgetUtils::SanitizePixelString(
					Subsystem->ResolveColleagueDebuffTitle(Debuff.DebuffType).ToString());
				NameTxt->SetText(FText::FromString(TitleStr));
				NameTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(NameTxt, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
				if (UHorizontalBoxSlot* S = BadgeInner->AddChildToHorizontalBox(NameTxt))
				{
					S->SetVerticalAlignment(VAlign_Center);
					S->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
				}

				const FString ShortRule = ShiftPixelWidgetUtils::SanitizePixelString(
					Subsystem->ResolveColleagueDebuffShortRule(Debuff.DebuffType).ToString());
				EffectTxt->SetText(FText::FromString(ShortRule));
				EffectTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(EffectTxt, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
				if (UHorizontalBoxSlot* S = BadgeInner->AddChildToHorizontalBox(EffectTxt))
				{
					S->SetVerticalAlignment(VAlign_Center);
				}

				if (UHorizontalBoxSlot* BarItemSlot = ActiveDebuffsRow->AddChildToHorizontalBox(BadgeBorder))
				{
					BarItemSlot->SetVerticalAlignment(VAlign_Center);
					BarItemSlot->SetPadding(FMargin(0.0f, 0.0f, 7.0f, 0.0f));
				}

				FActiveDebuffBadgeEntry Entry;
				Entry.BadgeBorder = BadgeBorder;
				Entry.SourceColleague = Debuff.SourceColleague;
				Entry.DebuffType = Debuff.DebuffType;
				ActiveDebuffBadgeEntries.Add(Entry);
			}

			DebuffDock->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			DebuffDock->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	HoveredActivePerkId = NAME_None;
	HoveredActiveDebuffType = EShiftColleagueDebuffType::None;
	if (ActivePerkTooltipBorder)
	{
		ActivePerkTooltipBorder->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftMainWidget::UpdateActivePerkTooltipHover()
{
	if (!ActivePerkTooltipBorder)
	{
		return;
	}

	const ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	const bool bAnyBarVisible = bLogicalActivePerksVisible || Aux.bLogicalDebuffDockVisible;
	if (!Subsystem || !bAnyBarVisible || CurrentInspectUIAlpha > 0.05f)
	{
		if (ActivePerkTooltipBorder->IsVisible())
		{
			ActivePerkTooltipBorder->SetVisibility(ESlateVisibility::Collapsed);
			HoveredActivePerkId = NAME_None;
			HoveredActiveDebuffType = EShiftColleagueDebuffType::None;
		}
		return;
	}

	FName NewHoveredPerkId = NAME_None;
	if (bLogicalActivePerksVisible)
	{
		for (const FActivePerkBadgeEntry& Entry : ActivePerkBadgeEntries)
		{
			if (const UBorder* Badge = Entry.BadgeBorder.Get(); Badge && Badge->IsHovered())
			{
				NewHoveredPerkId = Entry.PerkId;
				break;
			}
		}
	}

	EShiftColleagueDebuffType NewHoveredDebuff = EShiftColleagueDebuffType::None;
	if (NewHoveredPerkId.IsNone() && Aux.bLogicalDebuffDockVisible)
	{
		for (const FActiveDebuffBadgeEntry& Entry : ActiveDebuffBadgeEntries)
		{
			if (const UBorder* Badge = Entry.BadgeBorder.Get(); Badge && Badge->IsHovered())
			{
				NewHoveredDebuff = Entry.DebuffType;
				break;
			}
		}
	}

	if (NewHoveredPerkId == HoveredActivePerkId && NewHoveredDebuff == HoveredActiveDebuffType)
	{
		return;
	}
	HoveredActivePerkId = NewHoveredPerkId;
	HoveredActiveDebuffType = NewHoveredDebuff;

	if (NewHoveredPerkId.IsNone() && NewHoveredDebuff == EShiftColleagueDebuffType::None)
	{
		ActivePerkTooltipBorder->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const UObject* FontAsset = RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr;

	// A. 悬停在底板同事怨念负面徽章上：浮窗自动就近开在底板负面栏正上方
	if (NewHoveredDebuff != EShiftColleagueDebuffType::None)
	{
		if (UCanvasPanelSlot* TipSlot = Cast<UCanvasPanelSlot>(ActivePerkTooltipBorder->Slot))
		{
			if (const UBorder* DebuffDock = Aux.DebuffDockContainer.Get())
			{
				if (const UCanvasPanelSlot* DockSlot = Cast<UCanvasPanelSlot>(DebuffDock->Slot))
				{
					TipSlot->SetAnchors(DockSlot->GetAnchors());
					TipSlot->SetAlignment(FVector2D(DockSlot->GetAlignment().X, 1.0f));
					TipSlot->SetPosition(DockSlot->GetPosition() + FVector2D(0.0, -40.0));
				}
			}
		}

		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			ActivePerkTooltipBorder,
			RuntimeTheme ? (RuntimeTheme->UI_DialogFrame_Dark ? RuntimeTheme->UI_DialogFrame_Dark.Get() : RuntimeTheme->UI_DialogFrame.Get()) : nullptr,
			ShiftSliceMargins::DialogFrame,
			ShiftPixelStyle::TargetedBadgeBg(),
			FLinearColor::White,
			1.0f);
		ActivePerkTooltipBorder->SetPadding(FMargin(26.0f, 22.0f, 26.0f, 24.0f));

		if (Txt_PerkTooltipTitle)
		{
			Txt_PerkTooltipTitle->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(
				Subsystem->ResolveColleagueDebuffTitle(NewHoveredDebuff).ToString())));
			Txt_PerkTooltipTitle->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Red()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_PerkTooltipTitle, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
		}
		if (Txt_PerkTooltipStatus)
		{
			Txt_PerkTooltipStatus->SetText(FText::FromString(ShiftLoc::Pick(
				TEXT("Teammate Grudge - Clears after 1 trigger"),
				TEXT("同事甩锅负面 · 单次触发后解除"))));
			Txt_PerkTooltipStatus->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_PerkTooltipStatus, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		}
		if (Txt_PerkTooltipDesc)
		{
			Txt_PerkTooltipDesc->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(
				Subsystem->ResolveColleagueDebuffDesc(NewHoveredDebuff).ToString())));
			Txt_PerkTooltipDesc->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_PerkTooltipDesc, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
			Txt_PerkTooltipDesc->SetLineHeightPercentage(1.28f);
		}
		if (Txt_PerkTooltipFlavor)
		{
			// 仅当正处于二段交锋（ShiftChoosing）且当前 SHIFT 选项确实能安抚该同事（消其黑锅）时才显示安抚提示，
			// 避免结算态或无安抚选项时误导玩家按 SHIFT 消除怨念
			bool bCanShiftSootheNow = false;
			if (Subsystem->GetFlowState() == EShiftFlowState::ShiftChoosing)
			{
				const FShiftReplyChoice& ShiftOpt = Subsystem->GetActiveInteraction().CurrentBranch.ShiftOption;
				const EShiftColleagueId TargetCol =
					(NewHoveredDebuff == EShiftColleagueDebuffType::Li_DoubleEnergyLoss) ? EShiftColleagueId::Li :
					(NewHoveredDebuff == EShiftColleagueDebuffType::Zhang_ReduceKPIGain) ? EShiftColleagueId::Zhang :
					(NewHoveredDebuff == EShiftColleagueDebuffType::Chen_ExtraBlameGain) ? EShiftColleagueId::Chen :
					EShiftColleagueId::None;
				bCanShiftSootheNow = (TargetCol != EShiftColleagueId::None &&
					ShiftOpt.ColleagueId == TargetCol &&
					ShiftOpt.ColleagueBlameChange < 0);
			}

			if (bCanShiftSootheNow)
			{
				Txt_PerkTooltipFlavor->SetVisibility(ESlateVisibility::HitTestInvisible);
				Txt_PerkTooltipFlavor->SetText(FText::FromString(ShiftLoc::Pick(
					TEXT("Tip: Press [SHIFT] to apologize & clear this debuff now!"),
					TEXT("提示：当前可按 SHIFT 赔笑安抚，提前化解该怨念！"))));
				Txt_PerkTooltipFlavor->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Lime()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_PerkTooltipFlavor, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D::ZeroVector);
			}
			else
			{
				Txt_PerkTooltipFlavor->SetText(FText::GetEmpty());
				Txt_PerkTooltipFlavor->SetVisibility(ESlateVisibility::Collapsed);
			}
		}

		ActivePerkTooltipBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
		return;
	}

	// B. 悬停在左上角常驻锦囊徽章上：浮窗开在锦囊栏下方
	if (UCanvasPanelSlot* TipSlot = Cast<UCanvasPanelSlot>(ActivePerkTooltipBorder->Slot))
	{
		TipSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		TipSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		TipSlot->SetPosition(FVector2D(20.0, 64.0));
	}

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	FShiftPerkDefinition Def;
	if (!GameData || !GameData->GetPerkDefinition(NewHoveredPerkId, Def))
	{
		ActivePerkTooltipBorder->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	int32 RemainingCharges = 0;
	for (const FShiftActivePerkRuntime& Active : Subsystem->GetActivePerks())
	{
		if (Active.PerkId == NewHoveredPerkId)
		{
			RemainingCharges = Active.RemainingChargesToday;
			break;
		}
	}

	ShiftPixelWidgetUtils::ApplyNineSliceBorder(
		ActivePerkTooltipBorder,
		RuntimeTheme ? RuntimeTheme->UI_DialogFrame.Get() : nullptr,
		ShiftSliceMargins::DialogFrame,
		ShiftPixelStyle::PanelBg(),
		FLinearColor::White,
		1.0f);
	ActivePerkTooltipBorder->SetPadding(FMargin(26.0f, 22.0f, 26.0f, 24.0f));

	if (Txt_PerkTooltipTitle)
	{
		Txt_PerkTooltipTitle->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Def.Title.ToString())));
		Txt_PerkTooltipTitle->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_PerkTooltipTitle, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
	}
	if (Txt_PerkTooltipStatus)
	{
		const bool bHasLimit = (Def.DailyCharges > 0);
		const bool bSpent = (bHasLimit && RemainingCharges <= 0);
		const FString StatusStr = bHasLimit
			? (ShiftLoc::IsEN()
				? FString::Printf(TEXT("Passive Perk - Uses Today: %d/%d"), RemainingCharges, Def.DailyCharges)
				: FString::Printf(TEXT("常驻被动 · 今日可用 %d/%d"), RemainingCharges, Def.DailyCharges))
			: ShiftLoc::Str(TEXT("Passive Perk - Always Active"), TEXT("常驻被动 · 全程生效"));
		Txt_PerkTooltipStatus->SetText(FText::FromString(StatusStr));
		Txt_PerkTooltipStatus->SetColorAndOpacity(FSlateColor(
			bSpent ? ShiftPixelStyle::Muted() : (bHasLimit ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassGold())));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_PerkTooltipStatus, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	}
	if (Txt_PerkTooltipDesc)
	{
		Txt_PerkTooltipDesc->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Def.EffectDesc.ToString())));
		Txt_PerkTooltipDesc->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_PerkTooltipDesc, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		Txt_PerkTooltipDesc->SetLineHeightPercentage(1.28f);
	}
	if (Txt_PerkTooltipFlavor)
	{
		const FString FlavorClean = ShiftPixelWidgetUtils::SanitizePixelString(Def.FlavorText.ToString());
		if (FlavorClean.IsEmpty())
		{
			Txt_PerkTooltipFlavor->SetText(FText::GetEmpty());
			Txt_PerkTooltipFlavor->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Txt_PerkTooltipFlavor->SetVisibility(ESlateVisibility::HitTestInvisible);
			Txt_PerkTooltipFlavor->SetText(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("\"%s\""), *FlavorClean)
				: FString::Printf(TEXT("「%s」"), *FlavorClean)));
			Txt_PerkTooltipFlavor->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::QuotePink()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_PerkTooltipFlavor, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D::ZeroVector);
		}
	}

	ActivePerkTooltipBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
}

bool UShiftMainWidget::IsAnyActivePerkBadgeHovered() const
{
	const ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
	if (bLogicalActivePerksVisible)
	{
		for (const FActivePerkBadgeEntry& Entry : ActivePerkBadgeEntries)
		{
			if (const UBorder* Badge = Entry.BadgeBorder.Get(); Badge && Badge->IsHovered())
			{
				return true;
			}
		}
	}
	if (Aux.bLogicalDebuffDockVisible)
	{
		for (const FActiveDebuffBadgeEntry& Entry : ActiveDebuffBadgeEntries)
		{
			if (const UBorder* Badge = Entry.BadgeBorder.Get(); Badge && Badge->IsHovered())
			{
				return true;
			}
		}
	}
	return false;
}

UShiftTitleOverlayWidget* UShiftMainWidget::EnsureTitleOverlayWidgetCreated()
{
	if (RuntimeTitleOverlayWidget)
	{
		return RuntimeTitleOverlayWidget.Get();
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_ModalOverlay)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_ModalOverlay->GetParent());
	}
	if (!HostCanvas)
	{
		return nullptr;
	}

	APlayerController* OwningPC = GetOwningPlayer();
	RuntimeTitleOverlayWidget = OwningPC
		? CreateWidget<UShiftTitleOverlayWidget>(OwningPC, UShiftTitleOverlayWidget::StaticClass())
		: CreateWidget<UShiftTitleOverlayWidget>(GetWorld(), UShiftTitleOverlayWidget::StaticClass());
	if (!RuntimeTitleOverlayWidget)
	{
		return nullptr;
	}

	RuntimeTitleOverlayWidget->InitPanel(RuntimeTheme.Get());
	RuntimeTitleOverlayWidget->OnOpenManualRequested.AddUObject(this, &UShiftMainWidget::HandleTitleOpenManual);
	RuntimeTitleOverlayWidget->OnOpenSettingsRequested.AddUObject(this, &UShiftMainWidget::HandleTitleOpenSettings);
	RuntimeTitleOverlayWidget->SetVisibility(ESlateVisibility::Collapsed);

	if (UCanvasPanelSlot* TitleSlot = HostCanvas->AddChildToCanvas(RuntimeTitleOverlayWidget))
	{
		TitleSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		TitleSlot->SetOffsets(FMargin(0.0f));
		TitleSlot->SetZOrder(30);
	}

	return RuntimeTitleOverlayWidget.Get();
}

UShiftSystemOverlayWidget* UShiftMainWidget::EnsureSystemOverlayWidgetCreated()
{
	if (RuntimeSystemOverlayWidget)
	{
		return RuntimeSystemOverlayWidget.Get();
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_ModalOverlay)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_ModalOverlay->GetParent());
	}
	if (!HostCanvas)
	{
		return nullptr;
	}

	APlayerController* OwningPC = GetOwningPlayer();
	RuntimeSystemOverlayWidget = OwningPC
		? CreateWidget<UShiftSystemOverlayWidget>(OwningPC, UShiftSystemOverlayWidget::StaticClass())
		: CreateWidget<UShiftSystemOverlayWidget>(GetWorld(), UShiftSystemOverlayWidget::StaticClass());
	if (!RuntimeSystemOverlayWidget)
	{
		return nullptr;
	}

	RuntimeSystemOverlayWidget->InitPanel(RuntimeTheme.Get());
	RuntimeSystemOverlayWidget->SetVisibility(ESlateVisibility::Collapsed);

	if (UCanvasPanelSlot* SysSlot = HostCanvas->AddChildToCanvas(RuntimeSystemOverlayWidget))
	{
		SysSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		SysSlot->SetOffsets(FMargin(0.0f));
		SysSlot->SetZOrder(45);
	}

	return RuntimeSystemOverlayWidget.Get();
}

void UShiftMainWidget::EnsureTopMenuButtonCreated()
{
	if (Btn_TopMenuToggle && Txt_TopMenuLabel)
	{
		return;
	}
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_DesktopIM)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_DesktopIM->GetParent());
	}
	if (!HostCanvas)
	{
		return;
	}

	Btn_TopMenuToggle = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_TopRightSystemMenu"));
	Txt_TopMenuLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TopRightSystemMenu"));
	if (!Btn_TopMenuToggle || !Txt_TopMenuLabel)
	{
		return;
	}

	Txt_TopMenuLabel->SetText(FText::FromString(ShiftLoc::Pick(TEXT("MENU [P]"), TEXT("菜单 [P]"))));
	Txt_TopMenuLabel->SetJustification(ETextJustify::Center);
	Btn_TopMenuToggle->SetContent(Txt_TopMenuLabel);
	Btn_TopMenuToggle->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnTopMenuToggleClicked);
	Btn_TopMenuToggle->SetVisibility(ESlateVisibility::Collapsed);

	if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_TopMenuToggle->GetContentSlot()))
	{
		BSlot->SetHorizontalAlignment(HAlign_Center);
		BSlot->SetVerticalAlignment(VAlign_Center);
		BSlot->SetPadding(FMargin(0.0f));
	}

	if (UCanvasPanelSlot* MenuSlot = HostCanvas->AddChildToCanvas(Btn_TopMenuToggle))
	{
		MenuSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		MenuSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		MenuSlot->SetAutoSize(true);
		MenuSlot->SetPosition(FVector2D(-20.0, 16.0));
		MenuSlot->SetZOrder(12);
	}

	RefreshTopMenuButtonChrome(false);
}

void UShiftMainWidget::RefreshTopMenuButtonChrome(bool bDarkMode)
{
	if (!Btn_TopMenuToggle || !Txt_TopMenuLabel)
	{
		return;
	}

	UTexture2D* BadgeTex = RuntimeTheme
		? (bDarkMode ? RuntimeTheme->UI_BadgeTarget.Get() : RuntimeTheme->UI_BadgeNormal.Get())
		: nullptr;
	const FLinearColor BaseCol = bDarkMode ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::PanelBg();
	ShiftPixelWidgetUtils::ApplyNineSliceButton(
		Btn_TopMenuToggle,
		BadgeTex,
		ShiftSliceMargins::Badge,
		BaseCol,
		bDarkMode ? ShiftPixelStyle::CrimsonDark() : ShiftPixelStyle::PanelLight(),
		ShiftPixelStyle::BgDark(),
		1.0f);
	ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_TopMenuToggle, FMargin(16.0f, 8.0f, 16.0f, 10.0f), 1.0f);

	Txt_TopMenuLabel->SetText(FText::FromString(ShiftLoc::Pick(TEXT("MENU [P]"), TEXT("菜单 [P]"))));
	Txt_TopMenuLabel->SetColorAndOpacity(FSlateColor(
		bDarkMode ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PaperCream()));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_TopMenuLabel,
		RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr,
		ShiftPixelStyle::FontSizeSM,
		FVector2D(1.0f, 1.0f));
}

void UShiftMainWidget::EnsureComboBadgeCreated()
{
	if (Border_ComboBadge && Txt_ComboBadge)
	{
		return;
	}
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_DesktopIM)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_DesktopIM->GetParent());
	}
	if (!HostCanvas)
	{
		return;
	}

	Border_ComboBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_ComboStreakBadge"));
	Txt_ComboBadge = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_ComboStreakBadge"));
	if (!Border_ComboBadge || !Txt_ComboBadge)
	{
		return;
	}

	Txt_ComboBadge->SetJustification(ETextJustify::Center);
	Border_ComboBadge->SetContent(Txt_ComboBadge);
	Border_ComboBadge->SetVisibility(ESlateVisibility::Collapsed);
	Border_ComboBadge->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	if (UCanvasPanelSlot* ComboSlot = HostCanvas->AddChildToCanvas(Border_ComboBadge))
	{
		ComboSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		ComboSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		ComboSlot->SetAutoSize(true);
		ComboSlot->SetPosition(FVector2D(-138.0, 16.0));
		ComboSlot->SetZOrder(14);
	}
}

void UShiftMainWidget::RefreshComboBadge(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	const EShiftFlowState Flow = Subsystem->GetFlowState();
	const int32 Combo = Subsystem->GetCurrentComboStreak();
	const int32 RewardRev = Subsystem->GetComboRewardRevision();
	const bool bShowNow = (Combo >= 2) &&
		(Flow == EShiftFlowState::HandReady || Flow == EShiftFlowState::ShiftChoosing || Flow == EShiftFlowState::ShiftResult) &&
		!Subsystem->IsGamePaused();

	if (RewardRev != LastObservedComboRewardRevision)
	{
		LastObservedComboRewardRevision = RewardRev;
		const FString RewardText = Subsystem->GetLastComboRewardText().ToString();
		if (!RewardText.IsEmpty() && RewardRev > 0)
		{
			if (RuntimeTheme)
			{
				const bool bHasComboSfx = !RuntimeTheme->SFX_ComboBonus.IsNull();
				RuntimeTheme->PlaySoundSlot2D(
					this,
					bHasComboSfx ? RuntimeTheme->SFX_ComboBonus : RuntimeTheme->SFX_UIConfirm,
					0.96f,
					bHasComboSfx ? 1.0f : 1.18f);
			}

			ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
			FVector2D ViewportLocalSize = GetCachedGeometry().GetLocalSize();
			if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
			{
				const float DPIScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
				ViewportLocalSize = UWidgetLayoutLibrary::GetViewportSize(this) / static_cast<double>(DPIScale);
			}
			const FVector2D BonusOrigin(ViewportLocalSize.X * 0.5, ViewportLocalSize.Y * 0.30);
			const FShiftStateAttribute ZeroDelta;
			ShiftMainWidgetInternal::SpawnFloatingGainPopups(
				Aux,
				Subsystem,
				RuntimeTheme.Get(),
				BonusOrigin,
				false,
				RewardText,
				&ZeroDelta);
			const TArray<FLinearColor> ComboPalette = {
				ShiftPixelStyle::BrassHighlight(),
				ShiftPixelStyle::BrassGold(),
				ShiftPixelStyle::Orange(),
				ShiftPixelStyle::Lime(),
				ShiftPixelStyle::PureWhite()
			};
			ShiftMainWidgetInternal::SpawnPixelSparkBurst(Aux, BonusOrigin, 16, ComboPalette, 220.0f, 520.0f, 180.0f, 0.72f, 1.25f);
		}
	}

	if (!bShowNow)
	{
		if (Border_ComboBadge)
		{
			Border_ComboBadge->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Combo < 2)
		{
			LastDisplayedComboCount = Combo;
		}
		return;
	}

	EnsureComboBadgeCreated();
	if (!Border_ComboBadge || !Txt_ComboBadge)
	{
		return;
	}

	if (Combo > LastDisplayedComboCount)
	{
		ComboBadgePopRemaining = 0.34f;
	}
	LastDisplayedComboCount = Combo;

	const bool bHighTier = (Combo >= 5);
	const bool bMidTier = (Combo >= 3);
	const FString BadgeText = bHighTier
		? (ShiftLoc::IsEN() ? FString::Printf(TEXT("* %dx ACE!"), Combo) : FString::Printf(TEXT("★ %d连影帝!"), Combo))
		: (bMidTier
			? (ShiftLoc::IsEN() ? FString::Printf(TEXT("* %dx STREAK!"), Combo) : FString::Printf(TEXT("★ %d连顺风!"), Combo))
			: (ShiftLoc::IsEN() ? FString::Printf(TEXT("* %dx COMBO"), Combo) : FString::Printf(TEXT("★ %d连拿捏"), Combo)));

	FSlateBrush ComboBrush;
	ComboBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	ComboBrush.TintColor = FSlateColor(bHighTier
		? ShiftPixelStyle::FromHex(TEXT("#6A0D25"))
		: (bMidTier ? ShiftPixelStyle::FromHex(TEXT("#6E2D08")) : ShiftPixelStyle::FromHex(TEXT("#4A320A"))));
	ComboBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
	ComboBrush.OutlineSettings.Color = FSlateColor(bHighTier
		? ShiftPixelStyle::Red()
		: (bMidTier ? ShiftPixelStyle::OrangeLight() : ShiftPixelStyle::BrassGold()));
	ComboBrush.OutlineSettings.Width = 3.0f;
	ComboBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	ComboBrush.OutlineSettings.bUseBrushTransparency = false;

	Border_ComboBadge->SetBrush(ComboBrush);
	Border_ComboBadge->SetBrushColor(FLinearColor::White);
	Border_ComboBadge->SetPadding(FMargin(14.0f, 7.0f, 14.0f, 8.0f));
	Border_ComboBadge->SetVisibility(ESlateVisibility::HitTestInvisible);

	Txt_ComboBadge->SetText(FText::FromString(BadgeText));
	Txt_ComboBadge->SetColorAndOpacity(FSlateColor(
		bHighTier ? ShiftPixelStyle::BrassHighlight() : (bMidTier ? ShiftPixelStyle::PureWhite() : ShiftPixelStyle::BrassHighlight())));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_ComboBadge,
		RuntimeTheme ? RuntimeTheme->GetActivePixelFont() : nullptr,
		ShiftPixelStyle::FontSizeSM,
		FVector2D(1.0f, 1.0f));
}

void UShiftMainWidget::UpdateComboBadgeAnim(float InDeltaTime)
{
	if (!Border_ComboBadge || !Border_ComboBadge->IsVisible())
	{
		return;
	}

	const double NowSec = GetWorld() ? GetWorld()->GetRealTimeSeconds() : FPlatformTime::Seconds();
	float Scale = 1.0f + 0.035f * static_cast<float>(FMath::Sin(NowSec * 5.2));
	float AngleDeg = static_cast<float>(FMath::Sin(NowSec * 3.8)) * 1.6f;

	if (ComboBadgePopRemaining > 0.0f)
	{
		ComboBadgePopRemaining = FMath::Max(0.0f, ComboBadgePopRemaining - InDeltaTime);
		const float Norm = 1.0f - FMath::Clamp(ComboBadgePopRemaining / 0.34f, 0.0f, 1.0f);
		const float Pop = (Norm < 0.40f)
			? FMath::Lerp(0.75f, 1.36f, FMath::InterpEaseOut(0.0f, 1.0f, Norm / 0.40f, 2.2f))
			: FMath::Lerp(1.36f, 1.0f, (Norm - 0.40f) / 0.60f);
		Scale = Pop;
		AngleDeg = FMath::Sin(Norm * PI * 2.0f) * 6.0f * (1.0f - Norm);
	}

	Border_ComboBadge->SetRenderScale(FVector2D(Scale, Scale));
	Border_ComboBadge->SetRenderTransformAngle(AngleDeg);
}

void UShiftMainWidget::HandleSubsystemPauseStateChanged(bool bIsPaused)
{
	if (bIsPaused)
	{
		ShiftPixelWidgetUtils::PlayUISound(this, RuntimeTheme.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.02f);
		if (UShiftSystemOverlayWidget* SysOverlay = EnsureSystemOverlayWidgetCreated())
		{
			SysOverlay->OpenPauseMenu();
		}
	}
	else if (RuntimeSystemOverlayWidget && RuntimeSystemOverlayWidget->IsOverlayOpen())
	{
		ShiftPixelWidgetUtils::PlayUISound(this, RuntimeTheme.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel, 0.85f, 1.0f);
		RuntimeSystemOverlayWidget->CloseOverlay();
	}
}

void UShiftMainWidget::HandleSubsystemSettingsChanged()
{
	if (RuntimeSystemOverlayWidget && RuntimeSystemOverlayWidget->IsOverlayOpen())
	{
		RuntimeSystemOverlayWidget->RefreshActiveOverlay();
	}

	const bool bCurrentEN = ShiftLoc::IsEN();
	ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);
	if (!Aux.bSettingsLanguageInitialized || Aux.bLastSettingsEnglish != bCurrentEN)
	{
		Aux.bSettingsLanguageInitialized = true;
		Aux.bLastSettingsEnglish = bCurrentEN;
		RefreshAllUI();
	}
}

void UShiftMainWidget::OnTopMenuToggleClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ToggleGamePaused();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftMainWidget::HandleTitleOpenManual()
{
	if (UShiftSystemOverlayWidget* SysOverlay = EnsureSystemOverlayWidgetCreated())
	{
		SysOverlay->OpenManual(false);
	}
}

void UShiftMainWidget::HandleTitleOpenSettings()
{
	if (UShiftSystemOverlayWidget* SysOverlay = EnsureSystemOverlayWidgetCreated())
	{
		SysOverlay->OpenSettings(false);
	}
}

UShiftMorningStoryWidget* UShiftMainWidget::EnsureMorningStoryWidgetCreated()
{
	if (RuntimeMorningStoryWidget)
	{
		return RuntimeMorningStoryWidget.Get();
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_ModalOverlay)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_ModalOverlay->GetParent());
	}
	if (!HostCanvas)
	{
		return nullptr;
	}

	APlayerController* OwningPC = GetOwningPlayer();
	RuntimeMorningStoryWidget = OwningPC
		? CreateWidget<UShiftMorningStoryWidget>(OwningPC, UShiftMorningStoryWidget::StaticClass())
		: CreateWidget<UShiftMorningStoryWidget>(GetWorld(), UShiftMorningStoryWidget::StaticClass());
	if (!RuntimeMorningStoryWidget)
	{
		return nullptr;
	}

	RuntimeMorningStoryWidget->InitPanel(RuntimeTheme.Get());
	RuntimeMorningStoryWidget->SetVisibility(ESlateVisibility::Collapsed);

	if (UCanvasPanelSlot* StorySlot = HostCanvas->AddChildToCanvas(RuntimeMorningStoryWidget))
	{
		StorySlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		StorySlot->SetOffsets(FMargin(0.0f));
		StorySlot->SetZOrder(32);
	}

	return RuntimeMorningStoryWidget.Get();
}

UShiftTutorialOverlayWidget* UShiftMainWidget::EnsureTutorialOverlayWidgetCreated()
{
	if (RuntimeTutorialOverlayWidget)
	{
		return RuntimeTutorialOverlayWidget.Get();
	}

	UCanvasPanel* HostCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!HostCanvas && Panel_ModalOverlay)
	{
		HostCanvas = Cast<UCanvasPanel>(Panel_ModalOverlay->GetParent());
	}
	if (!HostCanvas)
	{
		return nullptr;
	}

	APlayerController* OwningPC = GetOwningPlayer();
	RuntimeTutorialOverlayWidget = OwningPC
		? CreateWidget<UShiftTutorialOverlayWidget>(OwningPC, UShiftTutorialOverlayWidget::StaticClass())
		: CreateWidget<UShiftTutorialOverlayWidget>(GetWorld(), UShiftTutorialOverlayWidget::StaticClass());
	if (!RuntimeTutorialOverlayWidget)
	{
		return nullptr;
	}

	RuntimeTutorialOverlayWidget->InitPanel(RuntimeTheme.Get());
	RuntimeTutorialOverlayWidget->SetVisibility(ESlateVisibility::Collapsed);

	if (UCanvasPanelSlot* TutSlot = HostCanvas->AddChildToCanvas(RuntimeTutorialOverlayWidget))
	{
		TutSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		TutSlot->SetOffsets(FMargin(0.0f));
		TutSlot->SetZOrder(42);
	}

	return RuntimeTutorialOverlayWidget.Get();
}

void UShiftMainWidget::HandleSubsystemTutorialNudge(const FText& NudgeText)
{
	if (UShiftTutorialOverlayWidget* TutOverlay = EnsureTutorialOverlayWidgetCreated())
	{
		TutOverlay->TriggerNudgeFeedback(NudgeText);
	}
}

void UShiftMainWidget::UpdateTutorialOverlay(float InDeltaTime)
{
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	const bool bBlockedBySystemUI =
		!Subsystem ||
		Subsystem->IsGamePaused() ||
		Subsystem->GetFlowState() == EShiftFlowState::TitleScreen ||
		Subsystem->GetFlowState() == EShiftFlowState::MorningStory ||
		Subsystem->GetFlowState() == EShiftFlowState::ModalPopup ||
		(RuntimeSystemOverlayWidget && RuntimeSystemOverlayWidget->IsOverlayOpen());

	if (bBlockedBySystemUI)
	{
		if (RuntimeTutorialOverlayWidget)
		{
			RuntimeTutorialOverlayWidget->HideOverlay();
		}
		return;
	}

	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const bool bShowDraftBanner = Subsystem->IsTutorialDailyDraftTipActive();
	const bool bShowSoftTargetBanner =
		!bShowDraftBanner &&
		Subsystem->IsSoftTargetTipActive() &&
		(FlowState == EShiftFlowState::ShiftResult || FlowState == EShiftFlowState::HandReady);
	const bool bShowSpotlight = Subsystem->IsTutorialSpotlightActive() &&
		(FlowState == EShiftFlowState::HandReady ||
			FlowState == EShiftFlowState::ShiftChoosing);

	if (!bShowSpotlight && !bShowDraftBanner && !bShowSoftTargetBanner)
	{
		if (RuntimeTutorialOverlayWidget)
		{
			RuntimeTutorialOverlayWidget->HideOverlay();
		}
		return;
	}

	UShiftTutorialOverlayWidget* TutOverlay = EnsureTutorialOverlayWidgetCreated();
	if (!TutOverlay)
	{
		return;
	}

	const FGeometry MainGeo = GetCachedGeometry();
	FVector2D ViewportLocalSize = MainGeo.GetLocalSize();
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
	{
		const float DPIScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
		ViewportLocalSize = UWidgetLayoutLibrary::GetViewportSize(this) / static_cast<double>(DPIScale);
	}
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
	{
		return;
	}

	auto GetWidgetLocalBounds = [&MainGeo](const UWidget* Target, FVector2D& OutMin, FVector2D& OutMax, double PadX = 8.0, double PadY = 8.0) -> bool
	{
		if (!Target || !Target->IsVisible())
		{
			return false;
		}
		const FGeometry TargetGeo = Target->GetCachedGeometry();
		const FVector2D AbsSize = TargetGeo.GetAbsoluteSize();
		if (AbsSize.X < 4.0 || AbsSize.Y < 4.0)
		{
			return false;
		}
		const FVector2D AbsPos = TargetGeo.GetAbsolutePosition();
		const FVector2D LocalTL = MainGeo.AbsoluteToLocal(AbsPos);
		const FVector2D LocalBR = MainGeo.AbsoluteToLocal(AbsPos + AbsSize);
		OutMin = FVector2D(FMath::Min(LocalTL.X, LocalBR.X) - PadX, FMath::Min(LocalTL.Y, LocalBR.Y) - PadY);
		OutMax = FVector2D(FMath::Max(LocalTL.X, LocalBR.X) + PadX, FMath::Max(LocalTL.Y, LocalBR.Y) + PadY);
		return (OutMax.X - OutMin.X) > 4.0 && (OutMax.Y - OutMin.Y) > 4.0;
	};

	auto GetActiveDialogueBounds = [this, &GetWidgetLocalBounds](FVector2D& OutMin, FVector2D& OutMax, double PadX = 3.0, double PadY = 3.0) -> bool
	{
		if (bLogicalSpeechBubbleVisible && Panel_SpeechBubble && Panel_SpeechBubble->IsVisible())
		{
			const UWidget* BubbleCore = Panel_SpeechBubble->Border_BubbleFrame
				? static_cast<const UWidget*>(Panel_SpeechBubble->Border_BubbleFrame.Get())
				: static_cast<const UWidget*>(Panel_SpeechBubble.Get());
			return GetWidgetLocalBounds(BubbleCore, OutMin, OutMax, PadX, PadY);
		}
		if (bLogicalDesktopIMVisible && Panel_DesktopIM && Panel_DesktopIM->IsVisible())
		{
			const UWidget* IMCore = Panel_DesktopIM->Border_IMWindow
				? static_cast<const UWidget*>(Panel_DesktopIM->Border_IMWindow.Get())
				: static_cast<const UWidget*>(Panel_DesktopIM.Get());
			return GetWidgetLocalBounds(IMCore, OutMin, OutMax, PadX, PadY);
		}
		return false;
	};

	auto GetWhiteboardBounds = [this, &ViewportLocalSize](FVector2D& OutMin, FVector2D& OutMax) -> bool
	{
		const APlayerController* PC = GetOwningPlayer();
		const AShiftOfficeStageActor* StageActor = CachedStageActor.Get();
		if (PC && StageActor && StageActor->WhiteboardWidgetComp)
		{
			const UWidgetComponent* WBComp = StageActor->WhiteboardWidgetComp;
			const FTransform WorldXform = WBComp->GetComponentTransform();
			const FVector2D DrawSize = WBComp->GetDrawSize();
			const double HalfW = FMath::Max(60.0, static_cast<double>(DrawSize.X) * 0.5);
			const double HalfH = FMath::Max(40.0, static_cast<double>(DrawSize.Y) * 0.5);

			const FVector LocalCorners[4] = {
				FVector(0.0, -HalfW, -HalfH),
				FVector(0.0,  HalfW, -HalfH),
				FVector(0.0, -HalfW,  HalfH),
				FVector(0.0,  HalfW,  HalfH)
			};

			FVector2D MinPt(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
			FVector2D MaxPt(-TNumericLimits<double>::Max(), -TNumericLimits<double>::Max());
			int32 ValidCount = 0;
			for (const FVector& LC : LocalCorners)
			{
				FVector2D CanvasPt = FVector2D::ZeroVector;
				if (ShiftPixelWidgetUtils::ProjectWorldToCanvasPosition(PC, WorldXform.TransformPosition(LC), CanvasPt))
				{
					MinPt.X = FMath::Min(MinPt.X, CanvasPt.X);
					MinPt.Y = FMath::Min(MinPt.Y, CanvasPt.Y);
					MaxPt.X = FMath::Max(MaxPt.X, CanvasPt.X);
					MaxPt.Y = FMath::Max(MaxPt.Y, CanvasPt.Y);
					++ValidCount;
				}
			}
			if (ValidCount >= 3 && (MaxPt.X - MinPt.X) > 40.0 && (MaxPt.Y - MinPt.Y) > 30.0)
			{
				OutMin = MinPt - FVector2D(12.0, 12.0);
				OutMax = MaxPt + FVector2D(12.0, 12.0);
				return true;
			}
		}

		// 回退兜底：正中后景白板经验区域
		OutMin = FVector2D(ViewportLocalSize.X * 0.34, ViewportLocalSize.Y * 0.12);
		OutMax = FVector2D(ViewportLocalSize.X * 0.66, ViewportLocalSize.Y * 0.44);
		return true;
	};

	const EShiftTutorialStep Step = Subsystem->GetTutorialStep();
	const bool bIsDraggingCardNow = FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping();
	const ShiftMainWidgetInternal::FMainWidgetDockAuxState& Aux = ShiftMainWidgetInternal::GetDockAuxState(this);

	FShiftTutorialSpotlightLayout Layout;
	Layout.bShowSpotlight = bShowSpotlight;
	Layout.bShowDailyDraftBanner = bShowDraftBanner || bShowSoftTargetBanner;
	Layout.bTopTipIsSoftTarget = bShowSoftTargetBanner;
	if (bShowSoftTargetBanner)
	{
		Layout.TopTipTitle = ShiftLoc::Str(
			TEXT("HR Brenda - Pushover Inertia Alert!"),
			TEXT("HR姐姐 · 【软柿子惯性】规则提醒"));
		Layout.TopTipBody = ShiftLoc::Str(
			TEXT("Playing Polite cards 3+ turns in a row triggers [Pushover Inertia]: sudden [SHIFT] flips cost extra SAN & Blame, and Flow Streaks pause! Flip a card to DARK side ([SHIFT] / RMB) and play it to break free immediately."),
			TEXT("连续 3 次只打正面牌会触发【软柿子惯性】：二段临时按 [SHIFT] 变脸会额外扣精力与黑锅，且暂停顺风连准！主动按 [SHIFT] 或右键翻到背面出牌即可立刻破除~"));
	}
	Layout.bIsCognitiveBeat = Subsystem->IsTutorialCognitiveBeatActive();
	Layout.bIsDraggingCardNow = bIsDraggingCardNow;
	Layout.ViewportSize = ViewportLocalSize;
	Layout.Step = Step;

	// 计算底部手牌/抉择控制台顶沿，供 HR 指引卡优先避让、绝不压住手牌或贴底被裁切
	{
		FVector2D DockMin, DockMax;
		if (Panel_BottomDock && Panel_BottomDock->IsVisible() && GetWidgetLocalBounds(Panel_BottomDock.Get(), DockMin, DockMax, 0.0, 0.0))
		{
			Layout.PreferredCardMaxBottomY = DockMin.Y - 12.0;
		}
		else if (Panel_HandTray && Panel_HandTray->IsVisible() && GetWidgetLocalBounds(Panel_HandTray.Get(), DockMin, DockMax, 0.0, 0.0))
		{
			Layout.PreferredCardMaxBottomY = DockMin.Y - 12.0;
		}
		else if (Panel_ChoiceDeck && Panel_ChoiceDeck->IsVisible() && GetWidgetLocalBounds(Panel_ChoiceDeck.Get(), DockMin, DockMax, 0.0, 0.0))
		{
			Layout.PreferredCardMaxBottomY = DockMin.Y - 12.0;
		}
	}

	auto GetHandCardFaceBounds = [&GetWidgetLocalBounds](const UShiftCardWidget* Card, FVector2D& OutMin, FVector2D& OutMax, double PadX = 4.0, double PadY = 4.0) -> bool
	{
		if (!Card) { return false; }
		const UWidget* FaceTarget = Card->Border_CardFace
			? static_cast<const UWidget*>(Card->Border_CardFace.Get())
			: static_cast<const UWidget*>(Card);
		return GetWidgetLocalBounds(FaceTarget, OutMin, OutMax, PadX, PadY);
	};

	if (bShowSpotlight)
	{
		switch (Step)
		{
		case EShiftTutorialStep::P1_DragCard:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 1/3 - PLAY CARDS"), TEXT("入职培新 1/3 · 切题出牌"));
			Layout.bUseAngryHR = false;
			if (bIsDraggingCardNow)
			{
				Layout.bPassThroughAllInput = true;
				Layout.bHasPrimaryHole = GetActiveDialogueBounds(Layout.PrimaryMin, Layout.PrimaryMax, 12.0, 12.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("Drop above the hand tray to play!"),
					TEXT("拖到上方事件区松手即可打出！"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("Release above the tray (outside the red cancel box) to reply. Drop inside the red box to return it."),
					TEXT("越过手牌区在红框外任意上方位置松手即正式回复；拖进红色取消区松手可反悔归位。"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT(">> Move above the lit zone & release"),
					TEXT("● 移至亮起区域上方松手出牌"));
			}
			else
			{
				const UShiftCardWidget* TargetCard = Panel_HandTray
					? Panel_HandTray->FindCardWidgetByCardId(Subsystem->GetTutorialTargetCardId())
					: nullptr;
				Layout.bHasPrimaryHole = TargetCard
					? GetHandCardFaceBounds(TargetCard, Layout.PrimaryMin, Layout.PrimaryMax, 4.0, 4.0)
					: GetWidgetLocalBounds(Panel_HandTray.Get(), Layout.PrimaryMin, Layout.PrimaryMax, 6.0, 6.0);
				Layout.bShowFocusArrow = !(TargetCard && TargetCard->IsCardHovered());
				Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 3.0, 3.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("Welcome aboard! Handle Director Vance's ping first"),
					TEXT("欢迎入职！先看王总监发来的交付任务"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("Top-left IM popped a [PUSH] task. Lesson 1: drag the lit matching card [Debug Prod Outage] up to play it!"),
					TEXT("左上角电脑职聊弹出了【稳步推进】事件。入职第一课：把亮起的切题牌【排查线上故障】用鼠标向上拖出打出！"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT("^ Drag the lit card up into the IM window"),
					TEXT("▲ 按住亮起卡牌，向上拖进上方职聊区"));
			}
			break;

		case EShiftTutorialStep::P1_ShiftReverse:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 1/3 - SHIFT FACE!"), TEXT("入职培新 1/3 · 当场变脸"));
			Layout.bUseAngryHR = true;
			Layout.bHasPrimaryHole = GetWidgetLocalBounds(
				(Panel_BottomDock && Panel_BottomDock->Size_ShiftKeycap) ? static_cast<const UWidget*>(Panel_BottomDock->Size_ShiftKeycap.Get()) : static_cast<const UWidget*>(Panel_BottomDock.Get()),
				Layout.PrimaryMin, Layout.PrimaryMax, 8.0, 8.0);
			Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 3.0, 3.0);
			Layout.TitleText = ShiftLoc::Str(
				TEXT("Hold on! Director Vance is pinning this on you!"),
				TEXT("慢着！王总监准备把责任人填你名字了！"));
			Layout.BodyText = ShiftLoc::Str(
				TEXT("Playing the card is only Round 1! He's about to log your name on the outage -- press [SHIFT] to pull gateway logs and pass it to Hank!"),
				TEXT("出牌只是上半场！看他这口径是打算把事故记录算你头上……此时按 [SHIFT] 把网关日志根因摆出来，精准转交老张！"));
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT("[!] Press [SHIFT] or click the lit keycap to flip!"),
				TEXT("⚡ 按键盘 [SHIFT] 或点击亮起键帽，摆日志反转！"));
			break;

		case EShiftTutorialStep::P1_Beat_Colleague:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 1/3 - BLAME POTS"), TEXT("入职培新 1/3 · 锅槽与怨念"));
			Layout.bUseAngryHR = true;
			Layout.bHasPrimaryHole = GetWidgetLocalBounds(Badge_Zhang.Get(), Layout.PrimaryMin, Layout.PrimaryMax, 10.0, 10.0);
			if (Aux.bLogicalDebuffDockVisible && Aux.DebuffDockContainer.IsValid())
			{
				Layout.bHasSecondaryHole = GetWidgetLocalBounds(Aux.DebuffDockContainer.Get(), Layout.SecondaryMin, Layout.SecondaryMax, 8.0, 6.0);
			}
			Layout.TitleText = ShiftLoc::Str(
				TEXT("...You really pinned it on Hank! Mind the pot meter"),
				TEXT("……你真把锅甩给了老张！记住控温法则"));
			Layout.BodyText = ShiftLoc::Str(
				TEXT("1-3 pots force teammates into [Cover Shift] after hours to absorb penalties, but 4/4 triggers BOIL OVER -- blowups or quits! Blamed peers also apply 1 [Debuff]."),
				TEXT("同事背 1~3 格锅下班会被迫替你【顶班】挡刀消罚，但满 4 格会当场破防反噬甚至离职！此外被甩锅的同事会挂 1 次【怨念】负面。"));
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT(">> Click anywhere or press [Space / SHIFT]"),
				TEXT("▶ 点击任意处 或 按 [Space / SHIFT] 继续"));
			break;

		case EShiftTutorialStep::P1_Beat_Whiteboard:
		{
			const int32 TodayKPITarget = Subsystem->GetCurrentDailyKPITarget();
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 1/3 - DAILY KPI"), TEXT("入职培新 1/3 · 每日 KPI"));
			Layout.bUseAngryHR = false;
			Layout.bHasPrimaryHole = GetWhiteboardBounds(Layout.PrimaryMin, Layout.PrimaryMax);
			Layout.TitleText = ShiftLoc::IsEN()
				? FString::Printf(TEXT("Check the whiteboard: hit KPI %d/%d today!"), TodayKPITarget, TodayKPITarget)
				: FString::Printf(TEXT("抬头看正中白板：今天要攒满 KPI %d/%d！"), TodayKPITarget, TodayKPITarget);
			Layout.BodyText = ShiftLoc::IsEN()
				? FString::Printf(
					TEXT("The board tracks shift slots & daily KPI (now %d/%d). Starting Tuesday, KPI goals & Boss audits climb -- miss quota and face overtime or Blame!"),
					Subsystem->GetKPI(),
					TodayKPITarget)
				: FString::Printf(
					TEXT("白板实时展示班次进度与今日 KPI（当前 %d/%d）。周二起 KPI 目标与老板黑锅审查会逐日升级，下班未达标将强制加班甚至加锅！"),
					Subsystem->GetKPI(),
					TodayKPITarget);
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT(">> Click anywhere or press [Space / SHIFT] for next slot"),
				TEXT("▶ 点击任意处 或 按 [Space / SHIFT] 进入下一时段"));
			break;
		}

		case EShiftTutorialStep::P2_FlipDark:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 2/3 - FLIP CARDS"), TEXT("入职培新 2/3 · 表里翻面"));
			Layout.bUseAngryHR = false;
			Layout.bHasPrimaryHole = GetWidgetLocalBounds(
				(Panel_BottomDock && Panel_BottomDock->Size_ShiftKeycap) ? static_cast<const UWidget*>(Panel_BottomDock->Size_ShiftKeycap.Get()) : static_cast<const UWidget*>(Panel_BottomDock.Get()),
				Layout.PrimaryMin, Layout.PrimaryMax, 8.0, 8.0);
			Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 4.0, 4.0);
			Layout.TitleText = ShiftLoc::Str(
				TEXT("PM Chad just flipped the spec! Check the back side"),
				TEXT("座位上的陈哥推翻需求了！试试翻开背面"));
			Layout.BodyText = ShiftLoc::Str(
				TEXT("Desk teammates pop speech bubbles directly. Every card has a [Polite / Own It] front and [Shady / Blame] back -- press [SHIFT] to flip your whole hand!"),
				TEXT("在座同事会直接在工位冒出漫画气泡。每张手牌都有【表·认怂自扛】和【里·腹黑甩锅】两面——按 [SHIFT] 即可全局翻面！"));
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT("[!] Press [SHIFT] or click the lit keycap to flip"),
				TEXT("⚡ 按键盘 [SHIFT] 或点击亮起键帽，切到腹黑背面"));
			break;

		case EShiftTutorialStep::P2_DragBlameCard:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 2/3 - BLAME BACK"), TEXT("入职培新 2/3 · 背面甩锅"));
			Layout.bUseAngryHR = true;
			if (bIsDraggingCardNow)
			{
				Layout.bPassThroughAllInput = true;
				Layout.bHasPrimaryHole = GetActiveDialogueBounds(Layout.PrimaryMin, Layout.PrimaryMax, 12.0, 12.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("Drop to pin the spec creep right back on Chad!"),
					TEXT("松手把需求变更锅甩回给陈哥！"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("Release above the tray outside the red cancel box to play."),
					TEXT("越过手牌区在红框外松手即可出牌。"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT(">> Move over the lit bubble & release"),
					TEXT("● 移至亮起气泡上方松手甩锅"));
			}
			else
			{
				const UShiftCardWidget* TargetCard = Panel_HandTray
					? Panel_HandTray->FindCardWidgetByCardId(Subsystem->GetTutorialTargetCardId())
					: nullptr;
				Layout.bHasPrimaryHole = TargetCard
					? GetHandCardFaceBounds(TargetCard, Layout.PrimaryMin, Layout.PrimaryMax, 4.0, 4.0)
					: GetWidgetLocalBounds(Panel_HandTray.Get(), Layout.PrimaryMin, Layout.PrimaryMax, 6.0, 6.0);
				Layout.bShowFocusArrow = !(TargetCard && TargetCard->IsCardHovered());
				Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 4.0, 4.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("Back side saves SAN & dumps Blame -- aim at Chad!"),
					TEXT("背面省精力还能消锅，甩给陈哥试试！"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("Shady backs target a peer directly (their desk badge flashes a crosshair on hover). Drag the lit [Spec Mismatch Fix] back up to clap back at Chad!"),
					TEXT("腹黑背面能把锅直接甩给指定同事（悬停时对方铭牌会亮准星）。把亮起的背面【需求理解偏差】拖上去回怼陈哥！（我什么都没看见…）"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT("^ Drag the lit [Spec Mismatch Fix] back upward"),
					TEXT("▲ 拖动亮起的背面【需求理解偏差】向上打出"));
			}
			break;

		case EShiftTutorialStep::P2_ShiftDefuse:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 2/3 - DEFUSE"), TEXT("入职培新 2/3 · 赔笑拆弹"));
			Layout.bUseAngryHR = true;
			Layout.bHasPrimaryHole = GetWidgetLocalBounds(
				(Panel_BottomDock && Panel_BottomDock->Size_ShiftKeycap) ? static_cast<const UWidget*>(Panel_BottomDock->Size_ShiftKeycap.Get()) : static_cast<const UWidget*>(Panel_BottomDock.Get()),
				Layout.PrimaryMin, Layout.PrimaryMax, 8.0, 8.0);
			Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 4.0, 4.0);
			Layout.TitleText = ShiftLoc::Str(
				TEXT("Uh oh! Chad pulled meeting receipts to verify with Vance!"),
				TEXT("糟了！陈哥翻出会议录音要找王总核对！"));
			Layout.BodyText = ShiftLoc::Str(
				TEXT("Never double down when they hold receipts! Press [SHIFT] to give an out -- keep Round 1 gains, clear 1 pot on Chad, and wipe his grudge!"),
				TEXT("对方手里有凭证时千万别硬顶！再按一次 [SHIFT] 顺势给个台阶——保住一段收益，还能帮陈哥消 1 格锅并当场化解怨念！"));
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT("[!] Press [SHIFT] or click the lit keycap to defuse!"),
				TEXT("⚡ 按键盘 [SHIFT] 或点击亮起键帽，给台阶拆弹！"));
			break;

		case EShiftTutorialStep::P3_TryMismatch:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 3/3 - READ THE ROOM"), TEXT("入职培新 3/3 · 辨别切题"));
			Layout.bUseAngryHR = false;
			if (bIsDraggingCardNow)
			{
				Layout.bPassThroughAllInput = true;
				Layout.bHasPrimaryHole = GetActiveDialogueBounds(Layout.PrimaryMin, Layout.PrimaryMax, 12.0, 12.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("Release to test an [OFF-TOPIC!] bounce!"),
					TEXT("松手体验一次「答非所问」退牌！"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("Monday retries are free -- drop this [PUSH] card into the [NOISE] ping and see what happens~"),
					TEXT("周一全程无损，大胆把这张【推进】牌丢进【横事】对话里看看会发生什么~"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT(">> Release over the lit zone to test bounce"),
					TEXT("● 移至亮起区域松手体验退牌"));
			}
			else
			{
				const UShiftCardWidget* TargetCard = Panel_HandTray
					? Panel_HandTray->FindCardWidgetByCardId(Subsystem->GetTutorialTargetCardId())
					: nullptr;
				Layout.bHasPrimaryHole = TargetCard
					? GetHandCardFaceBounds(TargetCard, Layout.PrimaryMin, Layout.PrimaryMax, 4.0, 4.0)
					: GetWidgetLocalBounds(Panel_HandTray.Get(), Layout.PrimaryMin, Layout.PrimaryMax, 6.0, 6.0);
				Layout.bShowFocusArrow = !(TargetCard && TargetCard->IsCardHovered());
				Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 3.0, 3.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("My turn to test you! Try playing off-topic first"),
					TEXT("最后一关由我出题！先试试「答非所问」"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("Top-left shows my [NOISE] audit ping, while lit [Core Tech Refactor] is tagged [PUSH]. Monday bounces are free -- drag it up once to see!"),
					TEXT("看左上角我发的是【横事】考勤核查，而亮起的【底层架构赋能】标着【推进】——周一答偏无损，先故意拖上去试一次！"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT("^ Drag [Core Tech Refactor] up to test a bounce"),
					TEXT("▲ 把亮起的【底层架构赋能】向上拖出体验退牌"));
			}
			break;

		case EShiftTutorialStep::P3_Beat_Mismatch:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 3/3 - TYPES & ANY"), TEXT("入职培新 3/3 · 切题与通用牌"));
			Layout.bUseAngryHR = true;
			Layout.bHasPrimaryHole = GetActiveDialogueBounds(Layout.PrimaryMin, Layout.PrimaryMax, 6.0, 6.0);
			Layout.bHasSecondaryHole = GetWidgetLocalBounds(
				(Panel_HandTray && Panel_HandTray->Box_HandArea) ? static_cast<const UWidget*>(Panel_HandTray->Box_HandArea.Get()) : static_cast<const UWidget*>(Panel_HandTray.Get()),
				Layout.SecondaryMin, Layout.SecondaryMax, 6.0, 6.0);
			Layout.TitleText = ShiftLoc::Str(
				TEXT("See? Off-topic cards bounce right back!"),
				TEXT("就是这样！对不上诉求就会被原路退回"));
			Layout.BodyText = ShiftLoc::Str(
				TEXT("Events fall into [PUSH / FIRE / NOISE], while [ANY] cards fit every slot! Monday shows tags with free retries; from Tuesday on, tags vanish and misfires cost Blame~"),
				TEXT("职场事件分【推进 / 翻车 / 横事】三类，标着【通用】的牌随时能出！周一帮你贴着事项备忘贴且答偏无损，周二起撤贴就要看清群消息应对，答偏会记过作废哦~"));
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT(">> Click anywhere or press [Space / SHIFT] for RMB flip"),
				TEXT("▶ 点击任意处 或 按 [Space / SHIFT] 学右键单张翻牌"));
			break;

		case EShiftTutorialStep::P3_RightClickFlip:
		{
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 3/3 - RMB FLIP"), TEXT("入职培新 3/3 · 右键单翻"));
			Layout.bUseAngryHR = false;
			const UShiftCardWidget* TargetCard = Panel_HandTray
				? Panel_HandTray->FindCardWidgetByCardId(Subsystem->GetTutorialTargetCardId())
				: nullptr;
			Layout.bHasPrimaryHole = TargetCard
				? GetHandCardFaceBounds(TargetCard, Layout.PrimaryMin, Layout.PrimaryMax, 4.0, 4.0)
				: GetWidgetLocalBounds(Panel_HandTray.Get(), Layout.PrimaryMin, Layout.PrimaryMax, 6.0, 6.0);
			Layout.bShowFocusArrow = !(TargetCard && TargetCard->IsCardHovered());
			Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 3.0, 3.0);
			Layout.TitleText = ShiftLoc::Str(
				TEXT("Want to flip just one card? Try [Right-Click]!"),
				TEXT("不想整手一起翻？试试右键单张翻牌！"));
			Layout.BodyText = ShiftLoc::Str(
				TEXT("Besides flipping your whole hand with [SHIFT], [Right-Click] any card to flip it solo and compare front vs back stats before you play!"),
				TEXT("除了按 [SHIFT] 全手翻面，对任意手牌点【鼠标右键】还能单独翻开这一张，方便随时对比正反收益再决定怎么出！"));
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT("Right-click the lit [HR Compliance Form] to single-flip"),
				TEXT("右键点击亮起的【应对人事抽查】，体验单张翻面"));
			break;
		}

		case EShiftTutorialStep::P3_FreeRelevant:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 3/3 - LIVE MATCH"), TEXT("入职培新 3/3 · 切题实战"));
			if (Subsystem->IsMismatchBeatActive())
			{
				Layout.bPassThroughAllInput = true;
				Layout.bUseAngryHR = true;
				Layout.bHasPrimaryHole = GetActiveDialogueBounds(Layout.PrimaryMin, Layout.PrimaryMax, 8.0, 8.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("Off-topic! Try a [NOISE] or [ANY] card instead"),
					TEXT("答非所问啦！换张【横事】或【通用】牌吧"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("Monday misfires bounce free with a clue; Tuesday onward without tags, wrong plays void and add Blame~"),
					TEXT("周一答偏会无损退回原牌并给线索，周二起撤掉便签答偏就会真扣黑锅啦~"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT("... Wait for bounce, then play a matching or ANY card"),
					TEXT("… 稍候退回原牌后，换张切题或通用牌再试"));
			}
			else if (bIsDraggingCardNow)
			{
				Layout.bPassThroughAllInput = true;
				Layout.bUseAngryHR = false;
				Layout.bHasPrimaryHole = GetActiveDialogueBounds(Layout.PrimaryMin, Layout.PrimaryMax, 12.0, 12.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("Release to submit your reply!"),
					TEXT("松手提交你的应对！"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("You can even press [SHIFT] mid-drag to flip sides in midair!"),
					TEXT("拖动途中也能随时按 [SHIFT] 空中翻面调整态度！"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT(">> Release above the tray to play"),
					TEXT("● 移至上方区域松手出牌"));
			}
			else
			{
				Layout.bUseAngryHR = false;
				FVector2D HandMin, HandMax, DockMin, DockMax;
				const bool bHasHand = GetWidgetLocalBounds(
					(Panel_HandTray && Panel_HandTray->Box_HandArea) ? static_cast<const UWidget*>(Panel_HandTray->Box_HandArea.Get()) : static_cast<const UWidget*>(Panel_HandTray.Get()),
					HandMin, HandMax, 6.0, 6.0);
				const bool bHasDock = GetWidgetLocalBounds(Panel_BottomDock.Get(), DockMin, DockMax, 6.0, 6.0);
				if (bHasHand && bHasDock)
				{
					Layout.bHasPrimaryHole = true;
					Layout.PrimaryMin = FVector2D(FMath::Min(HandMin.X, DockMin.X), FMath::Min(HandMin.Y, DockMin.Y));
					Layout.PrimaryMax = FVector2D(FMath::Max(HandMax.X, DockMax.X), FMath::Max(HandMax.Y, DockMax.Y));
				}
				else if (bHasHand)
				{
					Layout.bHasPrimaryHole = true;
					Layout.PrimaryMin = HandMin;
					Layout.PrimaryMax = HandMax;
				}
				Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 3.0, 3.0);
				Layout.TitleText = ShiftLoc::Str(
					TEXT("Nice! Now pick a [NOISE] or [ANY] card to respond"),
					TEXT("学会啦！现在选张【横事】或【通用】牌应对吧"));
				Layout.BodyText = ShiftLoc::Str(
					TEXT("Flip with [SHIFT] or [RMB] anytime, then drag [HR Compliance Form] or an [ANY] card up to reply!"),
					TEXT("按 [SHIFT] 整手翻或【右键】单翻任意手牌，挑一张【应对人事抽查】或【通用】牌向上拖出应对！"));
				Layout.ActionHintText = ShiftLoc::Str(
					TEXT("^ Drag a [NOISE] or [ANY] card upward"),
					TEXT("▲ 挑一张【横事】或【通用】牌，向上拖出应对"));
			}
			break;

		case EShiftTutorialStep::P3_ReadToneKeep:
			Layout.StepPillText = ShiftLoc::Str(TEXT("ONBOARDING 3/3 - READ THE TONE"), TEXT("入职培新 3/3 · 察言观色"));
			Layout.bUseAngryHR = false;
			Layout.bPassThroughAllInput = true; // P3 放开自由抉择，允许点顺着说或试错按 SHIFT
			Layout.bHasPrimaryHole = GetWidgetLocalBounds(
				(Panel_ChoiceDeck && Panel_ChoiceDeck->Btn_KeepOption) ? static_cast<const UWidget*>(Panel_ChoiceDeck->Btn_KeepOption.Get()) : static_cast<const UWidget*>(Panel_ChoiceDeck.Get()),
				Layout.PrimaryMin, Layout.PrimaryMax, 8.0, 8.0);
			Layout.bHasSecondaryHole = GetActiveDialogueBounds(Layout.SecondaryMin, Layout.SecondaryMax, 3.0, 3.0);
			Layout.TitleText = ShiftLoc::Str(
				TEXT("Wait! Read her tone -- don't mash [SHIFT] blindly!"),
				TEXT("慢着！读准语气，千万别无脑按 SHIFT！"));
			Layout.BodyText = ShiftLoc::Str(
				TEXT("Look at the reply above: she's happy or playing right along! Click [PLAY ALONG] to lock the reward; blind [SHIFT] flips backfire!"),
				TEXT("仔细看上方回复：对方现在很受用或已顺着你的话接招，这时选【顺着说】才能稳拿奖励；乱按 SHIFT 反而会撞枪口！"));
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT("[OK] Click [PLAY ALONG] or press [Space] to claim reward"),
				TEXT("✓ 点击亮起【顺着说】按钮 或 按 [Space] 稳拿奖励"));
			break;

		case EShiftTutorialStep::P4_Beat_Slacking:
		{
			const int32 TodayKPITarget = Subsystem->GetCurrentDailyKPITarget();
			Layout.StepPillText = ShiftLoc::Str(TEXT("GRADUATED - SLACK OFF PASS"), TEXT("培新结业 · 摸鱼大法"));
			Layout.bUseAngryHR = false;
			Layout.bHasPrimaryHole = GetWidgetLocalBounds(
				(Panel_HandTray && Panel_HandTray->Size_EndCard) ? static_cast<const UWidget*>(Panel_HandTray->Size_EndCard.Get()) : static_cast<const UWidget*>(Panel_HandTray ? Panel_HandTray->Btn_EndPhase.Get() : nullptr),
				Layout.PrimaryMin, Layout.PrimaryMax, 8.0, 8.0);
			Layout.TitleText = ShiftLoc::Str(
				TEXT("Training done! Remember [SLACK OFF] on the right"),
				TEXT("入职培新结业！记住右侧【摸鱼】逃生口"));
			Layout.BodyText = ShiftLoc::IsEN()
				? FString::Printf(
					TEXT("Low on SAN or stuck with bricked cards? Click [SLACK OFF] (or press [Space]) to recover SAN & redraw (adds +1 Blame from Wed). Go hit KPI %d/%d!"),
					TodayKPITarget,
					TodayKPITarget)
				: FString::Printf(
					TEXT("精力见底或手牌卡手时，点右侧【摸鱼】（或按 [Space]）可回精力并整手重洗新牌（周三起高压冲刺摸鱼会多背1锅）！冲刺今日 KPI %d/%d 吧~"),
					TodayKPITarget,
					TodayKPITarget);
			Layout.ActionHintText = ShiftLoc::Str(
				TEXT(">> Click anywhere or press [Space / SHIFT] to start work!"),
				TEXT("▶ 点击任意处 或 按 [Space / SHIFT] 正式自由上班！"));
			break;
		}

		default:
			Layout.bShowSpotlight = false;
			break;
		}
	}

	TutOverlay->SyncSpotlightLayout(Layout, InDeltaTime);
}
