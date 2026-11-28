#include "UI/ShiftSystemOverlayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Core/ShiftPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "GameFramework/GameUserSettings.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"

namespace ShiftSystemOverlayInternal
{
	static const FIntPoint SupportedResolutions[] = {
		FIntPoint(1280, 720),
		FIntPoint(1600, 900),
		FIntPoint(1920, 1080),
		FIntPoint(2560, 1440)
	};

	static const float SupportedEdgeDelays[] = { 0.2f, 0.5f, 0.8f, -1.0f };

	static FLinearColor ScaleRGB(const FLinearColor& Col, float Factor)
	{
		return FLinearColor(Col.R * Factor, Col.G * Factor, Col.B * Factor, Col.A);
	}

	static FString WindowModeToLabel(EWindowMode::Type Mode)
	{
		switch (Mode)
		{
		case EWindowMode::Fullscreen:         return ShiftLoc::Str(TEXT("FULLSCREEN"), TEXT("独占全屏"));
		case EWindowMode::WindowedFullscreen: return ShiftLoc::Str(TEXT("BORDERLESS"), TEXT("无边框窗口"));
		case EWindowMode::Windowed:
		default:                              return ShiftLoc::Str(TEXT("WINDOWED"), TEXT("窗口模式"));
		}
	}

	static FString EdgeDelayToLabel(float DelaySec)
	{
		if (DelaySec < 0.0f) { return ShiftLoc::Str(TEXT("OFF"), TEXT("已关闭")); }
		if (DelaySec <= 0.35f) { return ShiftLoc::Str(TEXT("0.2s (FAST)"), TEXT("0.2 秒（灵敏）")); }
		if (DelaySec <= 0.65f) { return ShiftLoc::Str(TEXT("0.5s (NORMAL)"), TEXT("0.5 秒（标准）")); }
		return ShiftLoc::Str(TEXT("0.8s (CALM)"), TEXT("0.8 秒（防误触）"));
	}

	static void ApplyRowCardBrush(UBorder* Border, bool bDarkTheme)
	{
		if (!Border) { return; }
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(bDarkTheme ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::PanelMid());
		Brush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		Brush.OutlineSettings.Color = FSlateColor(bDarkTheme ? ShiftPixelStyle::CrimsonDark() : ShiftPixelStyle::PanelLight());
		Brush.OutlineSettings.Width = 2.0f;
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.bUseBrushTransparency = false;
		Border->SetBrush(Brush);
		Border->SetBrushColor(FLinearColor::White);
	}
}

TSharedRef<SWidget> UShiftSystemOverlayWidget::RebuildWidget()
{
	EnsureWidgetTreeBuilt();
	return Super::RebuildWidget();
}

void UShiftSystemOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTreeBuilt();

	if (Btn_CloseFooter)
	{
		Btn_CloseFooter->OnClicked.AddUniqueDynamic(this, &UShiftSystemOverlayWidget::OnPrimaryCloseClicked);
	}
}

void UShiftSystemOverlayWidget::NativeDestruct()
{
	ShiftPixelWidgetUtils::ClearTrackedHoverButtons(this);
	if (Btn_CloseFooter)
	{
		Btn_CloseFooter->OnClicked.RemoveDynamic(this, &UShiftSystemOverlayWidget::OnPrimaryCloseClicked);
	}
	Super::NativeDestruct();
}

FReply UShiftSystemOverlayWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (IsOverlayOpen() && InKeyEvent.GetKey() == EKeys::Escape)
	{
		const UWorld* World = GetWorld();
		if (!World || !World->IsPlayInEditor())
		{
			OnPrimaryCloseClicked();
			return FReply::Handled();
		}
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UShiftSystemOverlayWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	EnsureWidgetTreeBuilt();
	if (IsOverlayOpen())
	{
		RebuildContentForCurrentMode();
	}
}

void UShiftSystemOverlayWidget::OpenManual(bool bReturnToPauseWhenClosed)
{
	EnsureWidgetTreeBuilt();
	bReturnToPauseOnClose = bReturnToPauseWhenClosed;
	CurrentMode = EShiftSystemOverlayMode::Manual;
	RebuildContentForCurrentMode();
	SetVisibility(ESlateVisibility::Visible);
}

void UShiftSystemOverlayWidget::OpenSettings(bool bReturnToPauseWhenClosed)
{
	EnsureWidgetTreeBuilt();
	bReturnToPauseOnClose = bReturnToPauseWhenClosed;
	CurrentMode = EShiftSystemOverlayMode::Settings;
	RebuildContentForCurrentMode();
	SetVisibility(ESlateVisibility::Visible);
}

void UShiftSystemOverlayWidget::OpenPauseMenu()
{
	EnsureWidgetTreeBuilt();
	bReturnToPauseOnClose = false;
	CurrentMode = EShiftSystemOverlayMode::Pause;
	RebuildContentForCurrentMode();
	SetVisibility(ESlateVisibility::Visible);
}

void UShiftSystemOverlayWidget::CloseOverlay()
{
	CurrentMode = EShiftSystemOverlayMode::None;
	bReturnToPauseOnClose = false;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UShiftSystemOverlayWidget::RefreshActiveOverlay()
{
	if (!IsOverlayOpen())
	{
		return;
	}
	if (CurrentMode == EShiftSystemOverlayMode::Settings && bLastBuiltEnglish == ShiftLoc::IsEN())
	{
		RefreshSettingsValueLabels();
	}
	else
	{
		RebuildContentForCurrentMode();
	}
}

void UShiftSystemOverlayWidget::EnsureWidgetTreeBuilt()
{
	if (bTreeBuilt || !WidgetTree)
	{
		return;
	}
	bTreeBuilt = true;

	UOverlay* RootOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Overlay_SystemRoot"));
	WidgetTree->RootWidget = RootOverlay;

	// 半透明全屏点击吸收暗幕
	Border_Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_SystemBackdrop"));
	if (Border_Backdrop)
	{
		FSlateBrush DimBrush;
		DimBrush.DrawAs = ESlateBrushDrawType::Box;
		DimBrush.TintColor = FSlateColor(FLinearColor::White);
		Border_Backdrop->SetBrush(DimBrush);
		Border_Backdrop->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.07f, 0.72f));
		Border_Backdrop->SetVisibility(ESlateVisibility::Visible);
		if (UOverlaySlot* S = RootOverlay->AddChildToOverlay(Border_Backdrop))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetVerticalAlignment(VAlign_Fill);
		}
	}

	Size_ModalBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_SystemModalBox"));
	Border_ModalFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_SystemModalFrame"));
	UVerticalBox* ModalVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Border_Header = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_SystemHeader"));
	Txt_HeaderTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_SystemHeaderTitle"));
	Border_Divider = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_SystemDivider"));
	Size_BodyScrollWrap = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_SystemBodyScrollWrap"));
	Scroll_BodyContent = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("Scroll_SystemBody"));
	Box_BodyContent = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VBox_SystemBody"));
	Btn_CloseFooter = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_SystemCloseFooter"));
	Txt_CloseFooterLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_SystemCloseFooter"));

	if (Size_ModalBox && Border_ModalFrame && ModalVBox && Border_Header && Txt_HeaderTitle &&
		Border_Divider && Size_BodyScrollWrap && Scroll_BodyContent && Box_BodyContent && Btn_CloseFooter && Txt_CloseFooterLabel)
	{
		Txt_HeaderTitle->SetJustification(ETextJustify::Center);
		Border_Header->SetContent(Txt_HeaderTitle);
		if (UVerticalBoxSlot* S = ModalVBox->AddChildToVerticalBox(Border_Header))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		}

		USizeBox* DivSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (DivSize)
		{
			DivSize->SetHeightOverride(8.0f);
			DivSize->SetContent(Border_Divider);
			if (UVerticalBoxSlot* S = ModalVBox->AddChildToVerticalBox(DivSize))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
			}
		}

		Scroll_BodyContent->SetAlwaysShowScrollbar(false);
		Scroll_BodyContent->SetConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible);
		Scroll_BodyContent->SetAnimateWheelScrolling(true);
		if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(Scroll_BodyContent->AddChild(Box_BodyContent)))
		{
			ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
			ScrollSlot->SetPadding(FMargin(0.0f));
		}

		Size_BodyScrollWrap->SetMaxDesiredHeight(620.0f);
		Size_BodyScrollWrap->SetContent(Scroll_BodyContent);
		if (UVerticalBoxSlot* S = ModalVBox->AddChildToVerticalBox(Size_BodyScrollWrap))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
		}

		Txt_CloseFooterLabel->SetJustification(ETextJustify::Center);
		Btn_CloseFooter->SetContent(Txt_CloseFooterLabel);
		if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_CloseFooter->GetContentSlot()))
		{
			BSlot->SetHorizontalAlignment(HAlign_Center);
			BSlot->SetVerticalAlignment(VAlign_Center);
			BSlot->SetPadding(FMargin(0.0f));
		}
		if (UVerticalBoxSlot* S = ModalVBox->AddChildToVerticalBox(Btn_CloseFooter))
		{
			S->SetHorizontalAlignment(HAlign_Center);
		}

		Border_ModalFrame->SetContent(ModalVBox);
		Size_ModalBox->SetWidthOverride(700.0f);
		Size_ModalBox->SetMaxDesiredHeight(824.0f);
		Size_ModalBox->SetContent(Border_ModalFrame);
		if (UOverlaySlot* S = RootOverlay->AddChildToOverlay(Size_ModalBox))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(24.0f, 16.0f, 24.0f, 16.0f));
		}
	}

	SetVisibility(ESlateVisibility::Collapsed);
}

void UShiftSystemOverlayWidget::RebuildContentForCurrentMode()
{
	if (!WidgetTree || !Box_BodyContent)
	{
		return;
	}

	bLastBuiltEnglish = ShiftLoc::IsEN();
	const bool bDarkTheme = IsDarkThemeActive();
	const bool bIsSettings = (CurrentMode == EShiftSystemOverlayMode::Settings);
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	// 1. 外框与标题横幅样式
	if (Size_ModalBox)
	{
		const float Width = (CurrentMode == EShiftSystemOverlayMode::Pause) ? 476.0f : 780.0f;
		Size_ModalBox->SetWidthOverride(Width);
		Size_ModalBox->SetMaxDesiredHeight(824.0f);
	}
	if (Border_ModalFrame)
	{
		UTexture2D* FrameTex = ThemeAsset
			? ((bDarkTheme && ThemeAsset->UI_DialogFrame_Dark) ? ThemeAsset->UI_DialogFrame_Dark.Get() : ThemeAsset->UI_DialogFrame.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_ModalFrame, FrameTex, ShiftSliceMargins::DialogFrame,
			bDarkTheme ? ShiftPixelStyle::PlumDeep() : ShiftPixelStyle::PanelBg());
		Border_ModalFrame->SetPadding(bIsSettings
			? FMargin(24.0f, 16.0f, 24.0f, 16.0f)
			: FMargin(28.0f, 20.0f, 28.0f, 22.0f));
	}
	if (Border_Header)
	{
		UTexture2D* HeaderTex = ThemeAsset
			? (bDarkTheme ? ThemeAsset->UI_ModalHeader_Danger.Get() : ThemeAsset->UI_ModalHeader.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_Header, HeaderTex, ShiftSliceMargins::ModalHeader,
			bDarkTheme ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::PanelMid());
		Border_Header->SetPadding(bIsSettings
			? FMargin(36.0f, 8.0f, 36.0f, 10.0f)
			: FMargin(44.0f, 12.0f, 44.0f, 14.0f));
	}
	if (Size_BodyScrollWrap)
	{
		Size_BodyScrollWrap->SetMaxDesiredHeight(CurrentMode == EShiftSystemOverlayMode::Pause ? 520.0f : 620.0f);
	}
	if (Scroll_BodyContent)
	{
		Scroll_BodyContent->ScrollToStart();
	}
	ShiftPixelWidgetUtils::ApplyBrassDivider(Border_Divider, ThemeAsset.Get());

	if (Txt_HeaderTitle)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_HeaderTitle, FontAsset, ShiftPixelStyle::FontSizeLG, FVector2D(2.0f, 2.0f));
		Txt_HeaderTitle->SetColorAndOpacity(FSlateColor(bDarkTheme ? ShiftPixelStyle::PureWhite() : ShiftPixelStyle::BrassHighlight()));
	}

	// 2. 清空旧内容并按模式重建（同步重置按钮悬停音效追踪表）
	ShiftPixelWidgetUtils::ClearTrackedHoverButtons(this);
	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_BodyContent);
	if (Btn_CloseFooter)
	{
		ShiftPixelWidgetUtils::RegisterTrackedHoverButton(this, Btn_CloseFooter, 0.94f);
	}
	Txt_ValLanguage.Reset();
	Txt_ValWindowMode.Reset();
	Txt_ValResolution.Reset();
	Txt_ValMouseLock.Reset();
	Txt_ValEdgeDelay.Reset();
	Txt_ValVolumePct.Reset();
	Box_VolumePips.Reset();
	Txt_ValFrameRate.Reset();
	Txt_ValOnboarding.Reset();
	Txt_ValMorningStory.Reset();

	if (Btn_CloseFooter)
	{
		UTexture2D* ConfirmTex = ThemeAsset ? ThemeAsset->UI_BtnConfirm.Get() : nullptr;
		const FLinearColor BaseCol = ShiftPixelStyle::BrassGold();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_CloseFooter, ConfirmTex, ShiftSliceMargins::ConfirmBtn,
			BaseCol, ShiftSystemOverlayInternal::ScaleRGB(BaseCol, 1.22f), ShiftSystemOverlayInternal::ScaleRGB(BaseCol, 0.80f), 1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_CloseFooter, FMargin(32.0f, 8.5f, 32.0f, 11.5f), 2.0f);
		Btn_CloseFooter->SetVisibility(CurrentMode == EShiftSystemOverlayMode::Pause ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (Txt_CloseFooterLabel)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_CloseFooterLabel, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D::ZeroVector);
		Txt_CloseFooterLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}

	switch (CurrentMode)
	{
	case EShiftSystemOverlayMode::Manual:
		if (Txt_HeaderTitle)
		{
			Txt_HeaderTitle->SetText(FText::FromString(bDarkTheme
				? ShiftLoc::Pick(TEXT("BLAME GUIDE - 4 SURVIVAL RULES"), TEXT("甩锅秘籍 · 全栈生存四要诀"))
				: ShiftLoc::Pick(TEXT("HANDBOOK - FULL-STACK ONBOARDING"), TEXT("职场手册 · 超级全栈入职须知"))));
		}
		if (Txt_CloseFooterLabel)
		{
			Txt_CloseFooterLabel->SetText(FText::FromString(bReturnToPauseOnClose
				? ShiftLoc::Pick(TEXT("BACK TO PAUSE"), TEXT("返回暂停菜单"))
				: (bDarkTheme
					? ShiftLoc::Pick(TEXT("GOT IT, PASS THAT BUCK!"), TEXT("记下了，开甩！"))
					: ShiftLoc::Pick(TEXT("GOT IT!"), TEXT("明白了！")))));
		}
		BuildManualContent(bDarkTheme);
		break;

	case EShiftSystemOverlayMode::Settings:
		if (Txt_HeaderTitle)
		{
			Txt_HeaderTitle->SetText(FText::FromString(bDarkTheme
				? ShiftLoc::Pick(TEXT("SLACK SPECS - DESK TUNING"), TEXT("摸鱼参数 · 工位环境调校"))
				: ShiftLoc::Pick(TEXT("SETTINGS - DISPLAY & CONTROLS"), TEXT("工位配置 · 画面与操作设置"))));
		}
		if (Txt_CloseFooterLabel)
		{
			Txt_CloseFooterLabel->SetText(FText::FromString(bReturnToPauseOnClose
				? ShiftLoc::Pick(TEXT("SAVE & BACK"), TEXT("保存并返回菜单"))
				: ShiftLoc::Pick(TEXT("SAVE & CLOSE"), TEXT("保存并返回"))));
		}
		BuildSettingsContent(bDarkTheme);
		break;

	case EShiftSystemOverlayMode::Pause:
		if (Txt_HeaderTitle)
		{
			Txt_HeaderTitle->SetText(FText::FromString(bDarkTheme
				? ShiftLoc::Pick(TEXT("ON BREAK - CATCH A BREATH"), TEXT("摸鱼暂停中 · 喘口气"))
				: ShiftLoc::Pick(TEXT("DESK MENU - STEPPED AWAY"), TEXT("工位菜单 · 暂离工位"))));
		}
		BuildPauseContent(bDarkTheme);
		break;

	default:
		break;
	}
}

void UShiftSystemOverlayWidget::BuildManualContent(bool bDarkTheme)
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	struct FGuideSection
	{
		UTexture2D* Icon;
		const TCHAR* Title;
		const TCHAR* Desc;
		FLinearColor Accent;
	};

	const FGuideSection Sections[] = {
		{
			ThemeAsset ? ThemeAsset->Icon_KPI.Get() : nullptr,
			ShiftLoc::Pick(TEXT("1. Read the 3 Event Types & Match Your Cards"), TEXT("1. 看清三类事件，拖牌切题应对")),
			ShiftLoc::Pick(
				TEXT("Events fall into [PUSH / FIRE / NOISE], while [ANY] cards work anytime. Monday shows type tags and bounces wrong plays for free; Tuesday onward, read the subtext or misfires cost Blame."),
				TEXT("事件分为【推进 / 翻车 / 横事】三类，【通用】牌随时能出；周一自带分类便签且答偏无损退回，周二起需靠读潜台词应对，答非所问会记过作废。")),
			ShiftPixelStyle::SkyLight()
		},
		{
			ThemeAsset ? ThemeAsset->Icon_ShiftArrow.Get() : nullptr,
			ShiftLoc::Pick(TEXT("2. [SHIFT] Flip Hand / RMB Flip + Charge"), TEXT("2. [SHIFT] 整手翻 / 右键单翻 + 蓄力变脸")),
			ShiftLoc::Pick(
				TEXT("Press [SHIFT] to flip your hand (even mid-drag!), or [RMB] a card to compare sides. On Phase 2 follow-ups, tap or hold [SHIFT] to slam back! Every 3 accurate plays grant +1 SAN (or -1 BLAME at max SAN)."),
				TEXT("按 [SHIFT] 可整手翻面（拖拽途中也生效），鼠标【右键】可单独翻开某张牌对比正反收益；二段交锋时点按或长按蓄力松手 [SHIFT] 拍桌变脸！连准每满 3 连获精力+1（满精转黑锅-1）。")),
			ShiftPixelStyle::BrassGold()
		},
		{
			ThemeAsset ? ThemeAsset->Icon_Slacking.Get() : nullptr,
			ShiftLoc::Pick(TEXT("3. Slack Off to Refresh + Pick Perks"), TEXT("3. 摸鱼回血重洗 + 下班锦囊三选一")),
			ShiftLoc::Pick(
				TEXT("Low on SAN or stuck with bad cards? Click SLACK OFF or press [Space] to recover SAN and redraw a fresh hand. After each shift, pick 1 of 3 workplace perks!"),
				TEXT("精力见底或手牌卡手时，点击右侧「摸鱼」或按 Space 恢复精力并整手重洗新牌；每日下班还可三选一领取职场锦囊！")),
			ShiftPixelStyle::Lime()
		},
		{
			ThemeAsset ? ThemeAsset->Icon_BoomWarn.Get() : nullptr,
			ShiftLoc::Pick(TEXT("4. Share Blame Wisely, Avoid Meltdowns"), TEXT("4. 科学分锅叫顶班，谨防同事破防")),
			ShiftLoc::Pick(
				TEXT("Loading 1-3 Blame onto Leo / Hank / Chad triggers an after-hours [Cover Shift] that absorbs penalties; hit 4/4 and they BOIL OVER, strike back, or quit!"),
				TEXT("给小李 / 老张 / 陈哥分摊 1~3 格黑锅可触发下班「顶班」免罚或消锅；但锅槽放满会令其当场破防反噬甚至离职！")),
			ShiftPixelStyle::TitlePink()
		}
	};

	for (int32 Idx = 0; Idx < UE_ARRAY_COUNT(Sections); ++Idx)
	{
		const FGuideSection& Sec = Sections[Idx];
		UBorder* CardBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* IconWrap = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UImage* IconImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		UVerticalBox* TextCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* TitleTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		UTextBlock* DescTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (!CardBorder || !Row || !IconWrap || !IconImg || !TextCol || !TitleTxt || !DescTxt) { continue; }

		ShiftSystemOverlayInternal::ApplyRowCardBrush(CardBorder, bDarkTheme);
		CardBorder->SetPadding(FMargin(16.0f, 12.0f, 18.0f, 12.0f));

		IconWrap->SetWidthOverride(40.0f);
		IconWrap->SetHeightOverride(40.0f);
		ShiftPixelWidgetUtils::ApplyCrispImage(IconImg, Sec.Icon, FVector2D(36.0f, 36.0f));
		IconWrap->SetContent(IconImg);
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(IconWrap))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
		}

		TitleTxt->SetText(FText::FromString(Sec.Title));
		TitleTxt->SetColorAndOpacity(FSlateColor(Sec.Accent));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(TitleTxt, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
		if (UVerticalBoxSlot* S = TextCol->AddChildToVerticalBox(TitleTxt))
		{
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
		}

		DescTxt->SetText(FText::FromString(Sec.Desc));
		DescTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
		DescTxt->SetAutoWrapText(true);
		DescTxt->SetLineHeightPercentage(1.30f);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(DescTxt, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		if (UVerticalBoxSlot* S = TextCol->AddChildToVerticalBox(DescTxt))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
		}

		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(TextCol))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetVerticalAlignment(VAlign_Center);
		}

		CardBorder->SetContent(Row);
		if (UVerticalBoxSlot* S = Box_BodyContent->AddChildToVerticalBox(CardBorder))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 11.0f));
		}
	}

	UTextBlock* TipTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	if (TipTxt)
	{
		TipTxt->SetText(FText::FromString(ShiftLoc::Pick(
			TEXT("Tip: Rest cursor near screen edges to glance around, [MMB]/[C] to center, [P] or MENU to open Settings."),
			TEXT("小贴士：光标停靠屏幕边缘可环顾办公室，中键/[C] 回正；按 [P] 或点右上角【菜单】可随时调设置。"))));
		TipTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
		TipTxt->SetJustification(ETextJustify::Center);
		TipTxt->SetAutoWrapText(true);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(TipTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		if (UVerticalBoxSlot* S = Box_BodyContent->AddChildToVerticalBox(TipTxt))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(4.0f, 6.0f, 4.0f, 0.0f));
		}
	}
}

void UShiftSystemOverlayWidget::BuildSettingsContent(bool bDarkTheme)
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const UObject* CjkCapableFont = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : FontAsset;

	auto AppendCycleRow = [this, FontAsset, CjkCapableFont, bDarkTheme](
		const TCHAR* TitleStr,
		const TCHAR* SubStr,
		TWeakObjectPtr<UTextBlock>& OutValText,
		FName CallbackFuncName,
		bool bUseCjkTitleFont = false)
	{
		UBorder* RowBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UHorizontalBox* RowHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UVerticalBox* LeftCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* TitleTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		UTextBlock* SubTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		USizeBox* BtnSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UButton* CycleBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* ValTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (!RowBorder || !RowHBox || !LeftCol || !TitleTxt || !SubTxt || !BtnSize || !CycleBtn || !ValTxt) { return; }

		ShiftSystemOverlayInternal::ApplyRowCardBrush(RowBorder, bDarkTheme);
		RowBorder->SetPadding(FMargin(16.0f, 6.0f, 16.0f, 6.0f));

		TitleTxt->SetText(FText::FromString(TitleStr));
		TitleTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
		if (bUseCjkTitleFont && CjkCapableFont)
		{
			if (const UFont* FontObj = Cast<UFont>(CjkCapableFont))
			{
				FSlateFontInfo TitleFont = TitleTxt->GetFont();
				TitleFont.FontObject = FontObj;
				TitleFont.CompositeFont.Reset();
				TitleFont.Size = ShiftPixelStyle::FontSizeMD;
				TitleTxt->SetFont(TitleFont);
				TitleTxt->SetShadowOffset(FVector2D(1.0f, 1.0f));
				TitleTxt->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
			}
			else
			{
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(TitleTxt, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
			}
		}
		else
		{
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(TitleTxt, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
		}
		LeftCol->AddChildToVerticalBox(TitleTxt);

		SubTxt->SetText(FText::FromString(SubStr));
		SubTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(SubTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		if (UVerticalBoxSlot* S = LeftCol->AddChildToVerticalBox(SubTxt))
		{
			S->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
		}

		if (UHorizontalBoxSlot* S = RowHBox->AddChildToHorizontalBox(LeftCol))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetVerticalAlignment(VAlign_Center);
		}

		UTexture2D* BtnTex = ThemeAsset ? ThemeAsset->UI_ChoiceKeep.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			CycleBtn, BtnTex, ShiftSliceMargins::ChoiceBtn,
			ShiftPixelStyle::PanelLight(), ShiftPixelStyle::SteelLight(), ShiftPixelStyle::PanelBg(), 1.0f);
		// UI_ChoiceKeep 配合 Zpix 像素字体视觉基线，采用紧凑 5.5/8.5 保持垂直正中
		ShiftPixelWidgetUtils::SetButtonContentPadding(CycleBtn, FMargin(14.0f, 5.5f, 14.0f, 8.5f), 2.0f);

		ValTxt->SetJustification(ETextJustify::Center);
		ValTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(ValTxt, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		CycleBtn->SetContent(ValTxt);
		if (UButtonSlot* BSlot = Cast<UButtonSlot>(CycleBtn->GetContentSlot()))
		{
			BSlot->SetHorizontalAlignment(HAlign_Center);
			BSlot->SetVerticalAlignment(VAlign_Center);
			BSlot->SetPadding(FMargin(0.0f));
		}

		FScriptDelegate Del;
		Del.BindUFunction(this, CallbackFuncName);
		CycleBtn->OnClicked.Add(Del);

		BtnSize->SetWidthOverride(228.0f);
		BtnSize->SetHeightOverride(36.0f);
		BtnSize->SetContent(CycleBtn);
		if (UHorizontalBoxSlot* S = RowHBox->AddChildToHorizontalBox(BtnSize))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		RowBorder->SetContent(RowHBox);
		if (UVerticalBoxSlot* S = Box_BodyContent->AddChildToVerticalBox(RowBorder))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		}

		OutValText = ValTxt;
	};

	AppendCycleRow(
		TEXT("Language / 语言"),
		ShiftLoc::Pick(TEXT("Switch UI & narrative language (English / Simplified Chinese)"), TEXT("切换全界面、卡牌与剧情语言（English / 简体中文）")),
		Txt_ValLanguage,
		GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnToggleLanguageClicked),
		true);
	AppendCycleRow(
		ShiftLoc::Pick(TEXT("Display Mode"), TEXT("显示模式")),
		ShiftLoc::Pick(TEXT("Click to cycle: Fullscreen / Borderless / Windowed"), TEXT("点击切换：全屏 / 无边框窗口 / 窗口模式")),
		Txt_ValWindowMode,
		GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnCycleWindowModeClicked));
	AppendCycleRow(
		ShiftLoc::Pick(TEXT("Resolution"), TEXT("画面分辨率")),
		ShiftLoc::Pick(TEXT("Click to cycle: 1280x720 / 1600x900 / 1920x1080 / 2560x1440"), TEXT("点击切换：1280x720 / 1600x900 / 1920x1080 / 2560x1440")),
		Txt_ValResolution,
		GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnCycleResolutionClicked));
	AppendCycleRow(
		ShiftLoc::Pick(TEXT("Mouse Lock"), TEXT("鼠标锁定工位")),
		ShiftLoc::Pick(TEXT("Keep cursor inside the window during gameplay"), TEXT("局内将光标稳稳锁在窗口内，防止边缘滑出切窗")),
		Txt_ValMouseLock,
		GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnToggleMouseLockClicked));
	AppendCycleRow(
		ShiftLoc::Pick(TEXT("Edge-Pan Delay"), TEXT("边缘转头容错")),
		ShiftLoc::Pick(TEXT("Hover delay at screen edges before turning camera (or Off)"), TEXT("鼠标停靠边缘触发环顾办公室的等待时长（可关闭）")),
		Txt_ValEdgeDelay,
		GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnCycleEdgeDelayClicked));

	// 第 5 行：办公室音量（像素格步进条 0% ~ 100%）
	{
		UBorder* RowBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UHorizontalBox* RowHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UVerticalBox* LeftCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* TitleTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		UTextBlock* SubTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		UHorizontalBox* RightCtrl = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UButton* BtnDown = CreateStyledActionButton(TEXT("-"), false, false, 34.0f, 34.0f);
		UHorizontalBox* PipsBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UButton* BtnUp = CreateStyledActionButton(TEXT("+"), false, false, 34.0f, 34.0f);
		UTextBlock* PctTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());

		if (RowBorder && RowHBox && LeftCol && TitleTxt && SubTxt && RightCtrl && BtnDown && PipsBox && BtnUp && PctTxt)
		{
			ShiftSystemOverlayInternal::ApplyRowCardBrush(RowBorder, bDarkTheme);
			RowBorder->SetPadding(FMargin(16.0f, 6.0f, 16.0f, 6.0f));

			TitleTxt->SetText(FText::FromString(ShiftLoc::Pick(TEXT("Office Volume"), TEXT("办公室音量"))));
			TitleTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(TitleTxt, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
			LeftCol->AddChildToVerticalBox(TitleTxt);

			SubTxt->SetText(FText::FromString(ShiftLoc::Pick(TEXT("Adjust card flip, draw, and desk-slam SFX"), TEXT("调整翻牌、发牌与逆转拍桌音效大小"))));
			SubTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(SubTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
			if (UVerticalBoxSlot* S = LeftCol->AddChildToVerticalBox(SubTxt))
			{
				S->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
			}

			if (UHorizontalBoxSlot* S = RowHBox->AddChildToHorizontalBox(LeftCol))
			{
				S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				S->SetVerticalAlignment(VAlign_Center);
			}

			BtnDown->OnClicked.AddUniqueDynamic(this, &UShiftSystemOverlayWidget::OnVolumeDownClicked);
			BtnUp->OnClicked.AddUniqueDynamic(this, &UShiftSystemOverlayWidget::OnVolumeUpClicked);

			if (UHorizontalBoxSlot* S = RightCtrl->AddChildToHorizontalBox(BtnDown))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
			}
			if (UHorizontalBoxSlot* S = RightCtrl->AddChildToHorizontalBox(PipsBox))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
			}
			if (UHorizontalBoxSlot* S = RightCtrl->AddChildToHorizontalBox(BtnUp))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
			}

			USizeBox* PctSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			PctTxt->SetJustification(ETextJustify::Right);
			PctTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(PctTxt, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
			if (PctSize)
			{
				PctSize->SetWidthOverride(44.0f);
				PctSize->SetContent(PctTxt);
				if (UHorizontalBoxSlot* S = RightCtrl->AddChildToHorizontalBox(PctSize))
				{
					S->SetVerticalAlignment(VAlign_Center);
				}
			}

			if (UHorizontalBoxSlot* S = RowHBox->AddChildToHorizontalBox(RightCtrl))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}

			RowBorder->SetContent(RowHBox);
			if (UVerticalBoxSlot* S = Box_BodyContent->AddChildToVerticalBox(RowBorder))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
			}

			Box_VolumePips = PipsBox;
			Txt_ValVolumePct = PctTxt;
		}
	}

	// 第 6 行：帧率上限（直连 AShiftPlayerController 的 60/120/不限 预设）
	AppendCycleRow(
		ShiftLoc::Pick(TEXT("Frame Rate Cap"), TEXT("帧率上限")),
		ShiftLoc::Pick(TEXT("60 VSync / 120 Smooth / Unlimited (or press [F9])"), TEXT("60节能含垂直同步 / 120流畅 / 不限帧（亦可按 F9 切换）")),
		Txt_ValFrameRate,
		GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnCycleFrameRateClicked));

	// 第 7 行：周一入职培新引导开关（首通/跳过后自动关闭，可随时重新开启重温）
	AppendCycleRow(
		ShiftLoc::Pick(TEXT("Onboarding Guide"), TEXT("入职培新引导")),
		ShiftLoc::Pick(TEXT("Show HR Brenda spotlight tips on first 3 Monday slots"), TEXT("新局周一前 3 时段是否开启 HR 姐姐聚光灯引导")),
		Txt_ValOnboarding,
		GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnToggleOnboardingClicked));

	// 第 8 行：每日早会小剧场开关（可随时切换开启或自动跳过）
	AppendCycleRow(
		ShiftLoc::Pick(TEXT("Morning Standup"), TEXT("每日早会剧情")),
		ShiftLoc::Pick(TEXT("Play the 09:00 standup & banter skit each morning"), TEXT("每天 09:00 打卡进工位时是否播放早会小剧场与局势吐槽")),
		Txt_ValMorningStory,
		GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnToggleMorningStoryClicked));

	const int32 BodyChildCount = Box_BodyContent ? Box_BodyContent->GetChildrenCount() : 0;
	if (BodyChildCount > 0)
	{
		if (UVerticalBoxSlot* LastSlot = Cast<UVerticalBoxSlot>(Box_BodyContent->GetChildAt(BodyChildCount - 1)->Slot))
		{
			LastSlot->SetPadding(FMargin(0.0f));
		}
	}

	RefreshSettingsValueLabels();
}

void UShiftSystemOverlayWidget::BuildPauseContent(bool /*bDarkTheme*/)
{
	auto AddPauseBtn = [this](const FString& Label, bool bPrimaryBrass, bool bDangerCrimson, FName CallbackName, bool bAddBottomGap)
	{
		UButton* Btn = CreateStyledActionButton(Label, bPrimaryBrass, bDangerCrimson, 324.0f, 54.0f);
		if (!Btn) { return; }
		FScriptDelegate Del;
		Del.BindUFunction(this, CallbackName);
		Btn->OnClicked.Add(Del);

		if (UVerticalBoxSlot* S = Box_BodyContent->AddChildToVerticalBox(Btn))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, bAddBottomGap ? 12.0f : 2.0f));
		}
	};

	AddPauseBtn(ShiftLoc::Str(TEXT("RESUME WORK"), TEXT("继续上班")),  true,  false, GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnPauseResumeClicked),     true);
	AddPauseBtn(ShiftLoc::Str(TEXT("SETTINGS"), TEXT("工位配置")),     false, false, GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnPauseSettingsClicked),   true);
	AddPauseBtn(ShiftLoc::Str(TEXT("HANDBOOK"), TEXT("职场手册")),     false, false, GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnPauseManualClicked),     true);
	AddPauseBtn(ShiftLoc::Str(TEXT("RESTART WEEK"), TEXT("重开本周")), false, false, GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnPauseRestartClicked),    true);
	AddPauseBtn(ShiftLoc::Str(TEXT("TITLE SCREEN"), TEXT("返回大厅")), false, true,  GET_FUNCTION_NAME_CHECKED(UShiftSystemOverlayWidget, OnPauseReturnTitleClicked), false);
}

void UShiftSystemOverlayWidget::RefreshSettingsValueLabels()
{
	using namespace ShiftSystemOverlayInternal;

	if (UTextBlock* LangTxt = Txt_ValLanguage.Get())
	{
		LangTxt->SetText(FText::FromString(ShiftLoc::IsEN() ? TEXT("ENGLISH") : TEXT("简体中文")));
		LangTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
	}

	if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
	{
		if (UTextBlock* WinTxt = Txt_ValWindowMode.Get())
		{
			WinTxt->SetText(FText::FromString(WindowModeToLabel(GUS->GetFullscreenMode())));
		}
		if (UTextBlock* ResTxt = Txt_ValResolution.Get())
		{
			const FIntPoint Res = GUS->GetScreenResolution();
			ResTxt->SetText(FText::FromString(FString::Printf(TEXT("%dx%d"), Res.X, Res.Y)));
		}
	}

	if (const UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		const FShiftUserSettings& Settings = GS->GetUserSettings();
		if (UTextBlock* LockTxt = Txt_ValMouseLock.Get())
		{
			LockTxt->SetText(FText::FromString(Settings.bLockMouseToViewport
				? ShiftLoc::Pick(TEXT("LOCKED"), TEXT("已开启"))
				: ShiftLoc::Pick(TEXT("OFF"), TEXT("已关闭"))));
			LockTxt->SetColorAndOpacity(FSlateColor(Settings.bLockMouseToViewport ? ShiftPixelStyle::Lime() : ShiftPixelStyle::Muted()));
		}
		if (UTextBlock* EdgeTxt = Txt_ValEdgeDelay.Get())
		{
			EdgeTxt->SetText(FText::FromString(EdgeDelayToLabel(Settings.EdgePanHoverDelay)));
			EdgeTxt->SetColorAndOpacity(FSlateColor(Settings.EdgePanHoverDelay < 0.0f ? ShiftPixelStyle::Muted() : ShiftPixelStyle::BrassHighlight()));
		}

		const int32 FilledPips = FMath::Clamp(FMath::RoundToInt(Settings.SFXVolume * 10.0f), 0, 10);
		if (UTextBlock* PctTxt = Txt_ValVolumePct.Get())
		{
			PctTxt->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FilledPips * 10)));
		}
		if (UHorizontalBox* PipsBox = Box_VolumePips.Get(); PipsBox && WidgetTree)
		{
			UTexture2D* PipOn = ThemeAsset ? ThemeAsset->UI_Pip_KPI.Get() : nullptr;
			UTexture2D* PipOff = ThemeAsset ? ThemeAsset->UI_Pip_Empty.Get() : nullptr;
			if (PipOn && PipOff)
			{
				TArray<UTexture2D*> Sprites;
				Sprites.Reserve(10);
				for (int32 i = 0; i < 10; ++i)
				{
					Sprites.Add(i < FilledPips ? PipOn : PipOff);
				}
				ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, PipsBox, Sprites, FVector2D(10.0f, 16.0f), 2.0f);
			}
			else
			{
				TArray<FLinearColor> Colors;
				Colors.Reserve(10);
				for (int32 i = 0; i < 10; ++i)
				{
					Colors.Add(i < FilledPips ? ShiftPixelStyle::Green() : ShiftPixelStyle::BarTrackBg());
				}
				ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, PipsBox, Colors, FVector2D(10.0f, 16.0f), 2.0f);
			}
		}
	}

	if (UTextBlock* FpsTxt = Txt_ValFrameRate.Get())
	{
		if (const AShiftPlayerController* ShiftPC = Cast<AShiftPlayerController>(GetOwningPlayer()))
		{
			FpsTxt->SetText(ShiftPC->GetCurrentFrameRatePresetLabel());
		}
		else
		{
			FpsTxt->SetText(FText::FromString(TEXT("60 FPS")));
		}
	}

	if (UTextBlock* OnboardTxt = Txt_ValOnboarding.Get())
	{
		const UShiftGameSubsystem* GS = GetShiftSubsystem();
		const bool bEnabledNextRun = !GS || !GS->IsOnboardingCompleted();
		OnboardTxt->SetText(FText::FromString(bEnabledNextRun
			? ShiftLoc::Pick(TEXT("ON (NEXT RUN)"), TEXT("下局开启"))
			: ShiftLoc::Pick(TEXT("OFF"), TEXT("已关闭"))));
		OnboardTxt->SetColorAndOpacity(FSlateColor(bEnabledNextRun ? ShiftPixelStyle::Lime() : ShiftPixelStyle::Muted()));
	}

	if (UTextBlock* StoryTxt = Txt_ValMorningStory.Get())
	{
		const UShiftGameSubsystem* GS = GetShiftSubsystem();
		const bool bStoryEnabled = !GS || GS->IsMorningStoryEnabled();
		StoryTxt->SetText(FText::FromString(bStoryEnabled
			? ShiftLoc::Pick(TEXT("ON"), TEXT("已开启"))
			: ShiftLoc::Pick(TEXT("AUTO SKIP"), TEXT("自动跳过"))));
		StoryTxt->SetColorAndOpacity(FSlateColor(bStoryEnabled ? ShiftPixelStyle::Lime() : ShiftPixelStyle::Muted()));
	}
}

UButton* UShiftSystemOverlayWidget::CreateStyledActionButton(
	const FString& Label,
	bool bPrimaryBrass,
	bool bDangerCrimson,
	float MinWidth,
	float Height)
{
	if (!WidgetTree) { return nullptr; }

	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	USizeBox* InnerSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	if (!Btn || !InnerSize || !Txt) { return nullptr; }

	UTexture2D* Tex = nullptr;
	FMargin SliceMargin = ShiftSliceMargins::ChoiceBtn;
	FLinearColor FallbackCol = ShiftPixelStyle::PanelMid();
	FLinearColor TxtCol = ShiftPixelStyle::PaperCream();
	FVector2D ShadowOff(1.0f, 1.0f);

	if (bPrimaryBrass)
	{
		Tex = ThemeAsset ? ThemeAsset->UI_BtnConfirm.Get() : nullptr;
		SliceMargin = ShiftSliceMargins::ConfirmBtn;
		FallbackCol = ShiftPixelStyle::BrassGold();
		TxtCol = ShiftPixelStyle::InkDark();
		ShadowOff = FVector2D::ZeroVector;
	}
	else if (bDangerCrimson)
	{
		Tex = ThemeAsset ? ThemeAsset->UI_ChoiceShift.Get() : nullptr;
		SliceMargin = ShiftSliceMargins::ChoiceBtn;
		FallbackCol = ShiftPixelStyle::CrimsonDark();
		TxtCol = ShiftPixelStyle::BrassHighlight();
	}
	else
	{
		Tex = ThemeAsset ? ThemeAsset->UI_ChoiceKeep.Get() : nullptr;
		SliceMargin = ShiftSliceMargins::ChoiceBtn;
	}

	ShiftPixelWidgetUtils::ApplyNineSliceButton(
		Btn, Tex, SliceMargin,
		FallbackCol,
		ShiftSystemOverlayInternal::ScaleRGB(FallbackCol, 1.24f),
		ShiftSystemOverlayInternal::ScaleRGB(FallbackCol, 0.80f),
		1.0f);
	const bool bCompactSquare = (MinWidth <= 48.0f);
	const FMargin BtnPad = bCompactSquare
		? ((Height <= 36.0f) ? FMargin(4.0f, 5.5f, 4.0f, 8.5f) : FMargin(4.0f, 7.5f, 4.0f, 10.5f))
		: FMargin(16.0f, bPrimaryBrass ? 9.0f : 9.5f, 16.0f, bPrimaryBrass ? 13.0f : 12.5f);
	ShiftPixelWidgetUtils::SetButtonContentPadding(Btn, BtnPad, 2.0f);

	Txt->SetText(FText::FromString(Label));
	Txt->SetJustification(ETextJustify::Center);
	Txt->SetColorAndOpacity(FSlateColor(TxtCol));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt,
		ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
		ShiftPixelStyle::FontSizeMD,
		ShadowOff);

	InnerSize->SetMinDesiredWidth(FMath::Max(16.0f, MinWidth - (BtnPad.Left + BtnPad.Right)));
	InnerSize->SetMinDesiredHeight(FMath::Max(16.0f, Height - (BtnPad.Top + BtnPad.Bottom)));
	InnerSize->SetContent(Txt);
	if (USizeBoxSlot* TxtSlot = Cast<USizeBoxSlot>(Txt->Slot))
	{
		TxtSlot->SetHorizontalAlignment(HAlign_Center);
		TxtSlot->SetVerticalAlignment(VAlign_Center);
		TxtSlot->SetPadding(FMargin(0.0f));
	}

	Btn->SetContent(InnerSize);
	if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn->GetContentSlot()))
	{
		BSlot->SetHorizontalAlignment(HAlign_Center);
		BSlot->SetVerticalAlignment(VAlign_Center);
		BSlot->SetPadding(FMargin(0.0f));
	}
	ShiftPixelWidgetUtils::RegisterTrackedHoverButton(
		this,
		Btn,
		bPrimaryBrass ? 1.06f : (bDangerCrimson ? 0.92f : 1.0f));
	return Btn;
}

void UShiftSystemOverlayWidget::OnPrimaryCloseClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel, 0.88f, 1.0f);
	if (bReturnToPauseOnClose)
	{
		OpenPauseMenu();
	}
	else
	{
		const bool bWasPause = (CurrentMode == EShiftSystemOverlayMode::Pause);
		CloseOverlay();
		if (bWasPause)
		{
			if (UShiftGameSubsystem* GS = GetShiftSubsystem())
			{
				GS->SetGamePaused(false);
			}
		}
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnCycleWindowModeClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.0f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
		{
			const EWindowMode::Type Cur = GUS->GetFullscreenMode();
			EWindowMode::Type Next = EWindowMode::WindowedFullscreen;
			if (Cur == EWindowMode::Fullscreen)               { Next = EWindowMode::WindowedFullscreen; }
			else if (Cur == EWindowMode::WindowedFullscreen)  { Next = EWindowMode::Windowed; }
			else                                              { Next = EWindowMode::Fullscreen; }
			GS->ApplyDisplaySettings(Next, GUS->GetScreenResolution());
		}
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnCycleResolutionClicked()
{
	using namespace ShiftSystemOverlayInternal;
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.02f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
		{
			const FIntPoint Cur = GUS->GetScreenResolution();
			int32 NextIdx = 0;
			for (int32 i = 0; i < UE_ARRAY_COUNT(SupportedResolutions); ++i)
			{
				if (SupportedResolutions[i] == Cur)
				{
					NextIdx = (i + 1) % UE_ARRAY_COUNT(SupportedResolutions);
					break;
				}
			}
			GS->ApplyDisplaySettings(GUS->GetFullscreenMode(), SupportedResolutions[NextIdx]);
		}
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnToggleMouseLockClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 0.98f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->SetLockMouseToViewport(!GS->GetUserSettings().bLockMouseToViewport);
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnCycleEdgeDelayClicked()
{
	using namespace ShiftSystemOverlayInternal;
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.04f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		const float Cur = GS->GetUserSettings().EdgePanHoverDelay;
		int32 CurIdx = 1;
		for (int32 i = 0; i < UE_ARRAY_COUNT(SupportedEdgeDelays); ++i)
		{
			if (FMath::IsNearlyEqual(SupportedEdgeDelays[i], Cur, 0.08f))
			{
				CurIdx = i;
				break;
			}
		}
		const int32 NextIdx = (CurIdx + 1) % UE_ARRAY_COUNT(SupportedEdgeDelays);
		GS->SetEdgePanHoverDelaySetting(SupportedEdgeDelays[NextIdx]);
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnVolumeDownClicked()
{
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		const int32 Step = FMath::Clamp(FMath::RoundToInt(GS->GetSFXVolume() * 10.0f) - 1, 0, 10);
		GS->SetSFXVolume(static_cast<float>(Step) * 0.1f);
		if (Step > 0)
		{
			ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.95f, 0.90f);
		}
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnVolumeUpClicked()
{
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		const int32 Step = FMath::Clamp(FMath::RoundToInt(GS->GetSFXVolume() * 10.0f) + 1, 0, 10);
		GS->SetSFXVolume(static_cast<float>(Step) * 0.1f);
		ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.95f, 1.08f);
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnCycleFrameRateClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.03f);
	if (AShiftPlayerController* ShiftPC = Cast<AShiftPlayerController>(GetOwningPlayer()))
	{
		ShiftPC->CycleFrameRatePreset();
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnToggleOnboardingClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 0.99f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->SetOnboardingCompleted(!GS->IsOnboardingCompleted());
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnToggleMorningStoryClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.01f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->SetEnableMorningStory(!GS->IsMorningStoryEnabled());
	}
	RefreshSettingsValueLabels();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnToggleLanguageClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.06f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->ToggleLanguage();
	}
	RefreshActiveOverlay();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnPauseResumeClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Confirm, 0.85f, 1.04f);
	CloseOverlay();
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->SetGamePaused(false);
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnPauseSettingsClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.0f);
	OpenSettings(true);
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnPauseManualClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.0f);
	OpenManual(true);
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnPauseRestartClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::ClockPunch, 0.90f, 1.0f);
	CloseOverlay();
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->StartNewGame(false);
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftSystemOverlayWidget::OnPauseReturnTitleClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel, 0.90f, 0.94f);
	CloseOverlay();
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->EnterTitleScreen();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

UShiftGameSubsystem* UShiftSystemOverlayWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}

bool UShiftSystemOverlayWidget::IsDarkThemeActive() const
{
	const UShiftGameSubsystem* GS = GetShiftSubsystem();
	return GS && GS->IsDarkFaceMode();
}
