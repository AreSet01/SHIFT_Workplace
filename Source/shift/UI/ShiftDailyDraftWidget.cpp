#include "UI/ShiftDailyDraftWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"

namespace ShiftDailyDraftInternal
{
	static FLinearColor ScaleRGBPreserveAlpha(const FLinearColor& Color, float Factor)
	{
		return FLinearColor(Color.R * Factor, Color.G * Factor, Color.B * Factor, Color.A);
	}
}

TSharedRef<SWidget> UShiftDailyDraftWidget::RebuildWidget()
{
	EnsureWidgetTreeBuilt();
	return Super::RebuildWidget();
}

void UShiftDailyDraftWidget::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureWidgetTreeBuilt();
	ApplyStaticChromeAndTypography();
}

void UShiftDailyDraftWidget::NativeDestruct()
{
	if (CardSlots[0].Button) { CardSlots[0].Button->OnClicked.RemoveDynamic(this, &UShiftDailyDraftWidget::OnChoice0Clicked); }
	if (CardSlots[1].Button) { CardSlots[1].Button->OnClicked.RemoveDynamic(this, &UShiftDailyDraftWidget::OnChoice1Clicked); }
	if (CardSlots[2].Button) { CardSlots[2].Button->OnClicked.RemoveDynamic(this, &UShiftDailyDraftWidget::OnChoice2Clicked); }

	Super::NativeDestruct();
}

void UShiftDailyDraftWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!IsVisible())
	{
		return;
	}

	for (int32 i = 0; i < MaxDraftSlots; ++i)
	{
		FDraftCardSlotWidgets& SlotW = CardSlots[i];
		const bool bActive = SlotW.Button && SlotW.SizeBox && SlotW.SizeBox->IsVisible() && SlotW.Button->GetIsEnabled();
		ShiftPixelWidgetUtils::TrackButtonHoverSFX(
			this,
			ThemeAsset.Get(),
			SlotW.Button,
			bActive,
			0.96f + static_cast<float>(i) * 0.06f,
			true);
		const bool bPressed = bActive && SlotW.Button->IsPressed();
		const float TargetHover = (bActive && SlotW.Button->IsHovered() && !bPressed) ? 1.0f : 0.0f;

		bool bDirty = false;
		if (bPressed != SlotW.bLastPressed)
		{
			SlotW.bLastPressed = bPressed;
			bDirty = true;
		}
		if (!FMath::IsNearlyEqual(SlotW.HoverAlpha, TargetHover, 0.002f))
		{
			const float Speed = (TargetHover > SlotW.HoverAlpha) ? 18.0f : 13.0f;
			SlotW.HoverAlpha = FMath::FInterpTo(SlotW.HoverAlpha, TargetHover, InDeltaTime, Speed);
			if (FMath::Abs(SlotW.HoverAlpha - TargetHover) < 0.004f)
			{
				SlotW.HoverAlpha = TargetHover;
			}
			bDirty = true;
		}
		if (bDirty)
		{
			UpdateCardHoverVisuals(i);
		}
	}
}

void UShiftDailyDraftWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	EnsureWidgetTreeBuilt();
	ApplyStaticChromeAndTypography();
}

void UShiftDailyDraftWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	EnsureWidgetTreeBuilt();
	ApplyStaticChromeAndTypography();

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const TArray<FName>& DraftIds = Subsystem->GetPendingDraftPerkIds();
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	if (Txt_Title)
	{
		const FString DayName = ShiftPixelWidgetUtils::SanitizePixelString(Subsystem->GetDayNameText().ToString());
		Txt_Title->SetText(FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("%s Wrap-Up - Pick 1 After-Hours Perk"), *DayName)
			: FString::Printf(TEXT("%s复盘 · 选择一项下班锦囊"), *DayName)));
		Txt_Title->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
	}

	if (Txt_Subtitle)
	{
		Txt_Subtitle->SetText(FText::GetEmpty());
		Txt_Subtitle->SetVisibility(ESlateVisibility::Collapsed);
	}

	int32 ShownCount = 0;
	for (int32 i = 0; i < MaxDraftSlots; ++i)
	{
		FDraftCardSlotWidgets& SlotW = CardSlots[i];
		if (!SlotW.SizeBox || !SlotW.Button)
		{
			continue;
		}

		FShiftPerkDefinition Def;
		const bool bHasPerk = DraftIds.IsValidIndex(i) && GameData && GameData->GetPerkDefinition(DraftIds[i], Def);
		if (!bHasPerk)
		{
			SlotW.SizeBox->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}

		++ShownCount;
		SlotW.SizeBox->SetVisibility(ESlateVisibility::Visible);
		SlotW.Button->SetIsEnabled(true);
		SlotW.HoverAlpha = 0.0f;
		SlotW.bLastPressed = false;

		const bool bIsInstant = (Def.Category == EShiftPerkCategory::Instant);
		const bool bIsDarkPassive = (!bIsInstant && Def.bUseDarkCardStyle);

		// 1. 卡片 9-Slice 底图：常驻暖米 / 常驻暗紫 / 即时青绿打卡票
		UTexture2D* BaseTex = nullptr;
		UTexture2D* HoverTex = nullptr;
		FLinearColor FallbackBase = ShiftPixelStyle::CardFrontBg();
		if (bIsInstant)
		{
			BaseTex = ThemeAsset ? ThemeAsset->UI_EndCardSafe.Get() : nullptr;
			HoverTex = ThemeAsset ? ThemeAsset->UI_EndCardSafe_Hover.Get() : nullptr;
			FallbackBase = ShiftPixelStyle::EndCardSafeBg();
		}
		else if (bIsDarkPassive)
		{
			BaseTex = ThemeAsset ? ThemeAsset->UI_CardBack.Get() : nullptr;
			HoverTex = ThemeAsset ? ThemeAsset->UI_CardBack_Hover.Get() : nullptr;
			FallbackBase = ShiftPixelStyle::CardBackBg();
		}
		else
		{
			BaseTex = ThemeAsset ? ThemeAsset->UI_CardFront.Get() : nullptr;
			HoverTex = ThemeAsset ? ThemeAsset->UI_CardFront_Hover.Get() : nullptr;
			FallbackBase = ShiftPixelStyle::CardFrontBg();
		}

		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			SlotW.Button,
			BaseTex,
			ShiftSliceMargins::CardFrame,
			FallbackBase,
			ShiftDailyDraftInternal::ScaleRGBPreserveAlpha(FallbackBase, 1.15f),
			ShiftDailyDraftInternal::ScaleRGBPreserveAlpha(FallbackBase, 0.85f),
			1.0f,
			HoverTex);

		// 按底图实际 2x 顶栏像素带精确对齐（CardFront/Back 顶栏 y=4..28px；EndCardSafe 顶栏 y=2..26px；右侧+4px补偿像素投影实现水平严丝合缝居中）
		const FMargin CardPadding = BaseTex
			? (bIsInstant ? FMargin(12.0f, 2.0f, 16.0f, 16.0f) : FMargin(12.0f, 4.0f, 16.0f, 16.0f))
			: FMargin(12.0f, 8.0f, 12.0f, 12.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(SlotW.Button, CardPadding, 2.0f);
		if (UButtonSlot* BtnSlot = Cast<UButtonSlot>(SlotW.Button->GetContentSlot()))
		{
			BtnSlot->SetHorizontalAlignment(HAlign_Fill);
			BtnSlot->SetVerticalAlignment(VAlign_Fill);
			BtnSlot->SetPadding(FMargin(0.0f));
		}

		// 2. 顶部类别条文案（落在卡框顶部的彩色标题带内）
		if (SlotW.TxtHeaderTag)
		{
			const FString CatTag = bIsInstant
				? ShiftLoc::Str(TEXT("INSTANT"), TEXT("即时补给"))
				: ShiftLoc::Str(TEXT("PASSIVE"), TEXT("常驻被动"));
			const FString SubTag = ShiftPixelWidgetUtils::SanitizePixelString(Def.TagLabel.ToString());
			const FString HeaderStr = SubTag.IsEmpty()
				? CatTag
				: (ShiftLoc::IsEN()
					? FString::Printf(TEXT("%s - %s"), *CatTag, *SubTag)
					: FString::Printf(TEXT("%s · %s"), *CatTag, *SubTag));
			SlotW.TxtHeaderTag->SetText(FText::FromString(HeaderStr));
			SlotW.TxtHeaderTag->SetColorAndOpacity(FSlateColor(
				bIsDarkPassive ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::PureWhite()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				SlotW.TxtHeaderTag, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		}

		// 3. [V5] 中央 64x64 专属职场道具像素图标 + 细框（1:1 严格原生倍率）
		if (SlotW.BorderIconFrame)
		{
			UTexture2D* PortraitTex = ThemeAsset
				? (bIsDarkPassive ? ThemeAsset->UI_PortraitBox_Dark.Get() : ThemeAsset->UI_PortraitBox_Normal.Get())
				: nullptr;
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				SlotW.BorderIconFrame,
				PortraitTex,
				ShiftSliceMargins::PortraitBox,
				bIsDarkPassive ? ShiftPixelStyle::PlumDeep() : ShiftPixelStyle::SlotDarkBg(),
				FLinearColor::White,
				1.0f);
			SlotW.BorderIconFrame->SetPadding(FMargin(6.0f));
			SlotW.BorderIconFrame->SetClipping(EWidgetClipping::ClipToBounds);
		}

		if (SlotW.ImgIcon)
		{
			UTexture2D* IconTex = ThemeAsset ? ThemeAsset->ResolvePerkIconById(Def.PerkId, Def.IconType) : nullptr;
			ShiftPixelWidgetUtils::ApplyCrispImage(SlotW.ImgIcon, IconTex, FVector2D(64.0f, 64.0f));
		}

		// 4. 锦囊名称
		if (SlotW.TxtTitle)
		{
			const FString TitleClean = ShiftPixelWidgetUtils::SanitizePixelString(Def.Title.ToString());
			SlotW.TxtTitle->SetText(FText::FromString(TitleClean));
			SlotW.TxtTitle->SetColorAndOpacity(FSlateColor(
				bIsDarkPassive ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::InkDark()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				SlotW.TxtTitle,
				FontAsset,
				ShiftPixelStyle::FontSizeMD,
				bIsDarkPassive ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
		}

		// 5. 清晰规则说明框
		if (SlotW.BorderDescBox)
		{
			FSlateBrush DescBrush;
			DescBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
			DescBrush.TintColor = FSlateColor(bIsDarkPassive
				? FLinearColor(0.08f, 0.04f, 0.14f, 0.72f)
				: FLinearColor(0.99f, 0.97f, 0.91f, 0.85f));
			DescBrush.OutlineSettings.Color = FSlateColor(bIsDarkPassive
				? ShiftPixelStyle::VioletDark()
				: ShiftPixelStyle::PaperDark());
			DescBrush.OutlineSettings.Width = 2.0f;
			DescBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
			DescBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
			DescBrush.OutlineSettings.bUseBrushTransparency = false;
			SlotW.BorderDescBox->SetBrush(DescBrush);
			SlotW.BorderDescBox->SetBrushColor(FLinearColor::White);
			SlotW.BorderDescBox->SetPadding(FMargin(9.0f, 10.0f, 9.0f, 10.0f));
		}

		if (SlotW.TxtEffectDesc)
		{
			const FString DescClean = ShiftPixelWidgetUtils::SanitizePixelString(Def.EffectDesc.ToString());
			const FString DescBalanced = ShiftPixelWidgetUtils::FormatBalancedLines(DescClean, 12.5f);
			SlotW.TxtEffectDesc->SetText(FText::FromString(DescBalanced));
			SlotW.TxtEffectDesc->SetJustification(ETextJustify::Center);
			SlotW.TxtEffectDesc->SetColorAndOpacity(FSlateColor(
				bIsDarkPassive ? ShiftPixelStyle::PaperCream() : ShiftPixelStyle::InkDark()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				SlotW.TxtEffectDesc,
				FontAsset,
				ShiftPixelStyle::FontSizeSM,
				bIsDarkPassive ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
			SlotW.TxtEffectDesc->SetLineHeightPercentage(1.30f);
		}

		// 6. 职场吐槽副文案
		if (SlotW.TxtFlavor)
		{
			const FString FlavorClean = ShiftPixelWidgetUtils::SanitizePixelString(Def.FlavorText.ToString());
			const FString FlavorQuoted = FlavorClean.IsEmpty()
				? FString()
				: (ShiftLoc::IsEN()
					? FString::Printf(TEXT("\"%s\""), *FlavorClean)
					: FString::Printf(TEXT("「%s」"), *FlavorClean));
			const FString FlavorBalanced = ShiftPixelWidgetUtils::FormatBalancedLines(FlavorQuoted, 16.5f);
			SlotW.TxtFlavor->SetText(FText::FromString(FlavorBalanced));
			SlotW.TxtFlavor->SetColorAndOpacity(FSlateColor(
				bIsDarkPassive ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::CoffeeMid()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				SlotW.TxtFlavor,
				FontAsset,
				ShiftPixelStyle::FontSizeXS,
				FVector2D::ZeroVector);
			SlotW.TxtFlavor->SetLineHeightPercentage(1.25f);
		}

		// 7. 底部快捷键胶囊提示
		if (SlotW.BorderKeyPill)
		{
			const FLinearColor PillColor = bIsInstant
				? ShiftPixelStyle::PillGreen()
				: (bIsDarkPassive ? ShiftPixelStyle::PillPurple() : ShiftPixelStyle::PillSky());
			ShiftPixelWidgetUtils::ApplyChipPill(
				SlotW.BorderKeyPill,
				ThemeAsset.Get(),
				PillColor,
				FMargin(12.0f, 4.0f, 12.0f, 4.0f));
		}

		if (SlotW.TxtKeyHint)
		{
			const TCHAR* ChargeNote = (Def.Category == EShiftPerkCategory::Passive && Def.DailyCharges > 0)
				? ShiftLoc::Pick(TEXT("1/Day"), TEXT("每日限1次"))
				: (bIsInstant
					? ShiftLoc::Pick(TEXT("One-Time"), TEXT("一次性"))
					: ShiftLoc::Pick(TEXT("Always On"), TEXT("全程常驻")));
			SlotW.TxtKeyHint->SetText(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("[%d] PICK - %s"), i + 1, ChargeNote)
				: FString::Printf(TEXT("[%d] 选取 · %s"), i + 1, ChargeNote)));
			SlotW.TxtKeyHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				SlotW.TxtKeyHint, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		}

		UpdateCardHoverVisuals(i);
	}

	BP_OnDraftOpened(Subsystem->GetDayIndex(), ShownCount);
}

void UShiftDailyDraftWidget::OnChoice0Clicked() { HandleChoiceClicked(0); }
void UShiftDailyDraftWidget::OnChoice1Clicked() { HandleChoiceClicked(1); }
void UShiftDailyDraftWidget::OnChoice2Clicked() { HandleChoiceClicked(2); }

void UShiftDailyDraftWidget::HandleChoiceClicked(int32 ChoiceIndex)
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->SelectDailyPerk(ChoiceIndex);
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

UShiftGameSubsystem* UShiftDailyDraftWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}

void UShiftDailyDraftWidget::EnsureWidgetTreeBuilt()
{
	if (bTreeBuilt || !WidgetTree)
	{
		return;
	}
	bTreeBuilt = true;

	// 全屏根叠层：底层 GPU 高斯模糊 + 轻透深暗压底遮罩（无重型外弹窗框，经典肉鸽三张悬浮卡质感）
	UOverlay* RootOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Overlay_DraftRoot"));
	WidgetTree->RootWidget = RootOverlay;

	if (UBackgroundBlur* BgBlur = WidgetTree->ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass(), TEXT("Blur_DraftBackdrop")))
	{
		BgBlur->SetBlurStrength(10.0f);
		BgBlur->SetApplyAlphaToBlur(true);
		BgBlur->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UOverlaySlot* BlurSlot = RootOverlay->AddChildToOverlay(BgBlur))
		{
			BlurSlot->SetHorizontalAlignment(HAlign_Fill);
			BlurSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}

	Border_Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_DraftBackdrop"));
	Border_Backdrop->SetBrushColor(FLinearColor(0.03f, 0.04f, 0.09f, 0.48f));
	Border_Backdrop->SetHorizontalAlignment(HAlign_Center);
	Border_Backdrop->SetVerticalAlignment(VAlign_Center);
	Border_Backdrop->SetPadding(FMargin(24.0f));
	if (UOverlaySlot* BackdropSlot = RootOverlay->AddChildToOverlay(Border_Backdrop))
	{
		BackdropSlot->SetHorizontalAlignment(HAlign_Fill);
		BackdropSlot->SetVerticalAlignment(VAlign_Fill);
	}

	// 居中悬浮内容区（940px 宽，无外框束缚，3 张 268px 锦囊卡之间留出 32px 舒展呼吸距）
	Size_ModalBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_DraftModalBox"));
	Size_ModalBox->SetWidthOverride(940.0f);
	Border_Backdrop->SetContent(Size_ModalBox);

	Border_ModalFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_DraftModalFrame"));
	Size_ModalBox->SetContent(Border_ModalFrame);

	UVerticalBox* RootVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VBox_DraftRoot"));
	Border_ModalFrame->SetContent(RootVBox);

	// 顶部居中悬浮黄铜标题横幅（收窄至 560px 独立悬浮于三卡正上方，去大外框与虚线）
	Border_Header = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_DraftHeader"));
	if (USizeBox* HeaderSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_DraftHeader")))
	{
		HeaderSizeBox->SetWidthOverride(560.0f);
		HeaderSizeBox->SetContent(Border_Header);
		if (UVerticalBoxSlot* HeaderSlot = RootVBox->AddChildToVerticalBox(HeaderSizeBox))
		{
			HeaderSlot->SetHorizontalAlignment(HAlign_Center);
			HeaderSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 26.0f));
		}
	}

	UVerticalBox* HeaderVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VBox_DraftHeader"));
	Border_Header->SetContent(HeaderVBox);

	Txt_Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_DraftTitle"));
	Txt_Title->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* TitleSlot = HeaderVBox->AddChildToVerticalBox(Txt_Title))
	{
		TitleSlot->SetHorizontalAlignment(HAlign_Center);
		TitleSlot->SetPadding(FMargin(0.0f));
	}

	Txt_Subtitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_DraftSubtitle"));
	Txt_Subtitle->SetJustification(ETextJustify::Center);
	Txt_Subtitle->SetVisibility(ESlateVisibility::Collapsed);
	if (UVerticalBoxSlot* SubSlot = HeaderVBox->AddChildToVerticalBox(Txt_Subtitle))
	{
		SubSlot->SetHorizontalAlignment(HAlign_Center);
	}

	// 无外框精简风：保留引用并默认折叠分隔条
	Border_Divider = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_DraftDivider"));
	Border_Divider->SetVisibility(ESlateVisibility::Collapsed);

	// 横向 3 张独立悬浮锦囊卡行
	Box_CardsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Box_DraftCardsRow"));
	if (UVerticalBoxSlot* RowSlot = RootVBox->AddChildToVerticalBox(Box_CardsRow))
	{
		RowSlot->SetHorizontalAlignment(HAlign_Center);
		RowSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 24.0f));
	}

	for (int32 i = 0; i < MaxDraftSlots; ++i)
	{
		FDraftCardSlotWidgets& SlotW = CardSlots[i];

		SlotW.SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SlotW.SizeBox->SetWidthOverride(268.0f);
		SlotW.SizeBox->SetHeightOverride(364.0f);
		SlotW.SizeBox->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		if (UHorizontalBoxSlot* CardHSlot = Box_CardsRow->AddChildToHorizontalBox(SlotW.SizeBox))
		{
			CardHSlot->SetPadding(FMargin(16.0f, 0.0f, 16.0f, 0.0f));
			CardHSlot->SetVerticalAlignment(VAlign_Center);
		}

		SlotW.Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		SlotW.SizeBox->SetContent(SlotW.Button);

		UVerticalBox* CardVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		SlotW.Button->SetContent(CardVBox);

		// 顶部类别带（精确匹配卡框顶部 30px 彩条实际像素高度，文字严格落于彩条正中）
		USizeBox* HeaderBand = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		HeaderBand->SetHeightOverride(30.0f);
		SlotW.TxtHeaderTag = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		SlotW.TxtHeaderTag->SetJustification(ETextJustify::Center);
		HeaderBand->SetContent(SlotW.TxtHeaderTag);
		if (USizeBoxSlot* HeaderTxtSlot = Cast<USizeBoxSlot>(SlotW.TxtHeaderTag->Slot))
		{
			HeaderTxtSlot->SetHorizontalAlignment(HAlign_Center);
			HeaderTxtSlot->SetVerticalAlignment(VAlign_Center);
			HeaderTxtSlot->SetPadding(FMargin(0.0f, 1.0f, 0.0f, 0.0f));
		}
		if (UVerticalBoxSlot* S = CardVBox->AddChildToVerticalBox(HeaderBand))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		}

		// 中央像素图标框
		SlotW.BorderIconFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		SlotW.ImgIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		SlotW.BorderIconFrame->SetContent(SlotW.ImgIcon);
		if (UVerticalBoxSlot* S = CardVBox->AddChildToVerticalBox(SlotW.BorderIconFrame))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 10.0f));
		}

		// 标题
		SlotW.TxtTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		SlotW.TxtTitle->SetJustification(ETextJustify::Center);
		SlotW.TxtTitle->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = CardVBox->AddChildToVerticalBox(SlotW.TxtTitle))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(4.0f, 0.0f, 4.0f, 10.0f));
		}

		// 效果说明框（弹性占据中部空间，水平填满以保证精准折行 + 文本居中对称）
		SlotW.BorderDescBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		SlotW.BorderDescBox->SetHorizontalAlignment(HAlign_Fill);
		SlotW.BorderDescBox->SetVerticalAlignment(VAlign_Center);
		SlotW.TxtEffectDesc = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		SlotW.TxtEffectDesc->SetAutoWrapText(true);
		SlotW.TxtEffectDesc->SetJustification(ETextJustify::Center);
		SlotW.BorderDescBox->SetContent(SlotW.TxtEffectDesc);
		if (UVerticalBoxSlot* S = CardVBox->AddChildToVerticalBox(SlotW.BorderDescBox))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(2.0f, 0.0f, 2.0f, 10.0f));
		}

		// 吐槽风味副文案
		SlotW.TxtFlavor = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		SlotW.TxtFlavor->SetAutoWrapText(true);
		SlotW.TxtFlavor->SetJustification(ETextJustify::Center);
		if (UVerticalBoxSlot* S = CardVBox->AddChildToVerticalBox(SlotW.TxtFlavor))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(4.0f, 0.0f, 4.0f, 10.0f));
		}

		// 底部 [1/2/3] 选取胶囊
		SlotW.BorderKeyPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		SlotW.TxtKeyHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		SlotW.TxtKeyHint->SetJustification(ETextJustify::Center);
		SlotW.BorderKeyPill->SetContent(SlotW.TxtKeyHint);
		if (UVerticalBoxSlot* S = CardVBox->AddChildToVerticalBox(SlotW.BorderKeyPill))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 8.0f));
		}
	}

	if (CardSlots[0].Button) { CardSlots[0].Button->OnClicked.AddUniqueDynamic(this, &UShiftDailyDraftWidget::OnChoice0Clicked); }
	if (CardSlots[1].Button) { CardSlots[1].Button->OnClicked.AddUniqueDynamic(this, &UShiftDailyDraftWidget::OnChoice1Clicked); }
	if (CardSlots[2].Button) { CardSlots[2].Button->OnClicked.AddUniqueDynamic(this, &UShiftDailyDraftWidget::OnChoice2Clicked); }

	// 底部操作提示（轻透深底小衬垫，在虚化 3D 背景上依然清晰锐利）
	UBorder* FooterHintPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_DraftFooterHintPill"));
	Txt_FooterHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_DraftFooterHint"));
	Txt_FooterHint->SetJustification(ETextJustify::Center);
	Txt_FooterHint->SetText(FText::FromString(ShiftLoc::Pick(
		TEXT("Click a card or press [1] [2] [3] to pick"),
		TEXT("点击卡片或按数字键 [1] [2] [3] 选取"))));
	if (FooterHintPill)
	{
		FSlateBrush PillBrush;
		PillBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		FLinearColor PillFill = ShiftPixelStyle::BgDark();
		PillFill.A = 0.72f;
		FLinearColor PillOutline = ShiftPixelStyle::PanelLight();
		PillOutline.A = 0.52f;
		PillBrush.TintColor = FSlateColor(PillFill);
		PillBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		PillBrush.OutlineSettings.Color = FSlateColor(PillOutline);
		PillBrush.OutlineSettings.Width = 1.0f;
		PillBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		PillBrush.OutlineSettings.bUseBrushTransparency = true;
		FooterHintPill->SetBrush(PillBrush);
		FooterHintPill->SetBrushColor(FLinearColor::White);
		FooterHintPill->SetPadding(FMargin(18.0f, 6.0f, 18.0f, 6.0f));
		FooterHintPill->SetContent(Txt_FooterHint);
		if (UVerticalBoxSlot* FootSlot = RootVBox->AddChildToVerticalBox(FooterHintPill))
		{
			FootSlot->SetHorizontalAlignment(HAlign_Center);
			FootSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
		}
	}
	else if (UVerticalBoxSlot* FootSlot = RootVBox->AddChildToVerticalBox(Txt_FooterHint))
	{
		FootSlot->SetHorizontalAlignment(HAlign_Center);
		FootSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}
}

void UShiftDailyDraftWidget::ApplyStaticChromeAndTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	if (Txt_FooterHint)
	{
		Txt_FooterHint->SetText(FText::FromString(ShiftLoc::Pick(
			TEXT("Click a card or press [1] [2] [3] to pick"),
			TEXT("点击卡片或按数字键 [1] [2] [3] 选取"))));
	}

	if (Border_ModalFrame)
	{
		// 无外框设计：隐藏外层深蓝弹窗底框，让标题横幅与三张锦囊卡直接悬浮于全屏高斯模糊背景之上
		FSlateBrush TransparentBrush;
		TransparentBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
		Border_ModalFrame->SetBrush(TransparentBrush);
		Border_ModalFrame->SetBrushColor(FLinearColor::Transparent);
		Border_ModalFrame->SetPadding(FMargin(0.0f));
	}

	if (Border_Header)
	{
		UTexture2D* HeaderTex = ThemeAsset ? ThemeAsset->UI_ModalHeader.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_Header,
			HeaderTex,
			ShiftSliceMargins::ModalHeader,
			ShiftPixelStyle::PanelMid(),
			FLinearColor::White,
			1.0f);
		Border_Header->SetPadding(FMargin(28.0f, 12.0f, 28.0f, 14.0f));
	}

	if (Border_Divider)
	{
		Border_Divider->SetVisibility(ESlateVisibility::Collapsed);
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Title, FontAsset, ShiftPixelStyle::FontSizeLG, FVector2D(2.0f, 2.0f));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Subtitle, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	if (Txt_FooterHint)
	{
		Txt_FooterHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::SlateLight()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_FooterHint, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	}
}

void UShiftDailyDraftWidget::UpdateCardHoverVisuals(int32 SlotIdx)
{
	if (SlotIdx < 0 || SlotIdx >= MaxDraftSlots || !CardSlots[SlotIdx].SizeBox)
	{
		return;
	}

	const FDraftCardSlotWidgets& SlotW = CardSlots[SlotIdx];
	if (SlotW.bLastPressed)
	{
		SlotW.SizeBox->SetRenderTranslation(FVector2D(0.0, 2.0));
		SlotW.SizeBox->SetRenderScale(FVector2D(0.98, 0.98));
	}
	else
	{
		const float Ease = 1.0f - FMath::Pow(1.0f - FMath::Clamp(SlotW.HoverAlpha, 0.0f, 1.0f), 2.2f);
		const float Scale = FMath::Lerp(1.0f, 1.055f, Ease);
		const float LiftY = -14.0f * Ease;
		SlotW.SizeBox->SetRenderTranslation(FVector2D(0.0, FMath::RoundToFloat(LiftY)));
		SlotW.SizeBox->SetRenderScale(FVector2D(Scale, Scale));
	}
}
