#include "UI/ShiftModalOverlayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateColor.h"

namespace ShiftModalOverlayInternal
{
	static FLinearColor ScaleRGBPreserveAlpha(const FLinearColor& Color, float Factor)
	{
		return FLinearColor(Color.R * Factor, Color.G * Factor, Color.B * Factor, Color.A);
	}

	static FLinearColor GetTonePillColor(EShiftSummaryTone Tone)
	{
		switch (Tone)
		{
		case EShiftSummaryTone::Positive: return ShiftPixelStyle::PillGreen();
		case EShiftSummaryTone::Warning:  return ShiftPixelStyle::PillOrange();
		case EShiftSummaryTone::Danger:   return ShiftPixelStyle::PillRed();
		default:                          return ShiftPixelStyle::PillSlate();
		}
	}

	static FLinearColor GetToneAccentColor(EShiftSummaryTone Tone)
	{
		switch (Tone)
		{
		case EShiftSummaryTone::Positive: return ShiftPixelStyle::Green();
		case EShiftSummaryTone::Warning:  return ShiftPixelStyle::BrassGold();
		case EShiftSummaryTone::Danger:   return ShiftPixelStyle::Red();
		default:                          return ShiftPixelStyle::SteelLight();
		}
	}

	static FLinearColor GetToneRowBgColor(EShiftSummaryTone Tone)
	{
		switch (Tone)
		{
		case EShiftSummaryTone::Positive: return ShiftPixelStyle::FromHex(TEXT("#12241F"));
		case EShiftSummaryTone::Warning:  return ShiftPixelStyle::FromHex(TEXT("#251D13"));
		case EShiftSummaryTone::Danger:   return ShiftPixelStyle::FromHex(TEXT("#28131E"));
		default:                          return ShiftPixelStyle::FromHex(TEXT("#121728"));
		}
	}
}

void UShiftModalOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_ModalConfirm)
	{
		Btn_ModalConfirm->OnClicked.AddUniqueDynamic(this, &UShiftModalOverlayWidget::OnModalConfirmClicked);
	}

	ApplyStaticChromeAndTypography();
}

void UShiftModalOverlayWidget::NativeDestruct()
{
	if (Btn_ModalConfirm)
	{
		Btn_ModalConfirm->OnClicked.RemoveDynamic(this, &UShiftModalOverlayWidget::OnModalConfirmClicked);
	}
	if (Btn_ReturnToTitle)
	{
		Btn_ReturnToTitle->OnClicked.RemoveDynamic(this, &UShiftModalOverlayWidget::OnReturnToTitleClicked);
	}

	Super::NativeDestruct();
}

void UShiftModalOverlayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const bool bBtnActive = IsVisible() && Btn_ModalConfirm && Btn_ModalConfirm->IsVisible() && Btn_ModalConfirm->GetIsEnabled();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ModalConfirm, bBtnActive, 1.06f);
	const bool bPressed = bBtnActive && Btn_ModalConfirm->IsPressed();
	const float TargetHover = (bBtnActive && Btn_ModalConfirm->IsHovered() && !bPressed) ? 1.0f : 0.0f;

	bool bDirty = false;
	if (bPressed != bLastConfirmPressed)
	{
		bLastConfirmPressed = bPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(ConfirmBtnHoverAlpha, TargetHover, 0.002f))
	{
		const float Speed = (TargetHover > ConfirmBtnHoverAlpha) ? 18.0f : 13.0f;
		ConfirmBtnHoverAlpha = FMath::FInterpTo(ConfirmBtnHoverAlpha, TargetHover, InDeltaTime, Speed);
		if (FMath::Abs(ConfirmBtnHoverAlpha - TargetHover) < 0.004f)
		{
			ConfirmBtnHoverAlpha = TargetHover;
		}
		bDirty = true;
	}

	const bool bRetActive = IsVisible() && Btn_ReturnToTitle && Btn_ReturnToTitle->IsVisible() && Btn_ReturnToTitle->GetIsEnabled();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ReturnToTitle, bRetActive, 0.92f);
	const bool bRetPressed = bRetActive && Btn_ReturnToTitle->IsPressed();
	const float TargetRetHover = (bRetActive && Btn_ReturnToTitle->IsHovered() && !bRetPressed) ? 1.0f : 0.0f;
	if (bRetPressed != bLastReturnPressed)
	{
		bLastReturnPressed = bRetPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(ReturnBtnHoverAlpha, TargetRetHover, 0.002f))
	{
		const float Speed = (TargetRetHover > ReturnBtnHoverAlpha) ? 18.0f : 13.0f;
		ReturnBtnHoverAlpha = FMath::FInterpTo(ReturnBtnHoverAlpha, TargetRetHover, InDeltaTime, Speed);
		if (FMath::Abs(ReturnBtnHoverAlpha - TargetRetHover) < 0.004f)
		{
			ReturnBtnHoverAlpha = TargetRetHover;
		}
		bDirty = true;
	}

	if (bDirty)
	{
		UpdateConfirmHoverVisuals();
	}
}

void UShiftModalOverlayWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	ApplyStaticChromeAndTypography();
}

void UShiftModalOverlayWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	ApplyStaticChromeAndTypography();

	const FShiftModalData& Modal = Subsystem->GetModalData();
	const bool bDangerModal = (
		Modal.ModalType == EShiftModalType::GameOver_Dismissal ||
		Modal.ModalType == EShiftModalType::GameOver_Overwork ||
		Modal.ModalType == EShiftModalType::ColleagueBoom);

	// 1. 单层 9-Slice 弹窗主体外壳
	if (Border_ModalFrame)
	{
		UTexture2D* ModalFrameTex = nullptr;
		if (ThemeAsset)
		{
			ModalFrameTex = (bDangerModal && ThemeAsset->UI_DialogFrame_Dark)
				? ThemeAsset->UI_DialogFrame_Dark.Get()
				: ThemeAsset->UI_DialogFrame.Get();
		}
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_ModalFrame,
			ModalFrameTex,
			ShiftSliceMargins::DialogFrame,
			ShiftPixelStyle::PanelBg(),
			FLinearColor::White,
			1.0f);
		Border_ModalFrame->SetPadding(FMargin(28.0f, 24.0f, 28.0f, 26.0f));
	}

	// 2. 顶部职场通告横幅（常规钢蓝 / 警示绯红）
	if (Border_ModalHeader)
	{
		UTexture2D* HeaderTex = ThemeAsset
			? (bDangerModal ? ThemeAsset->UI_ModalHeader_Danger.Get() : ThemeAsset->UI_ModalHeader.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_ModalHeader,
			HeaderTex,
			ShiftSliceMargins::ModalHeader,
			bDangerModal ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::PanelMid(),
			FLinearColor::White,
			1.0f);
		// T_UI_ModalHeader 左右装饰金条与铆钉各占 36px，留 44px 左右边距彻底避让
		Border_ModalHeader->SetPadding(FMargin(44.0f, 12.0f, 44.0f, 14.0f));
	}

	// 3. 标题文案与语义配色
	if (Txt_ModalTitle)
	{
		Txt_ModalTitle->SetText(FText::FromString(
			ShiftPixelWidgetUtils::SanitizePixelString(Modal.Title.ToString())));

		FLinearColor ModalTitleColor = ShiftPixelStyle::BrassHighlight();
		if (Modal.ModalType == EShiftModalType::GameOver_Dismissal ||
			Modal.ModalType == EShiftModalType::GameOver_Overwork)
		{
			ModalTitleColor = ShiftPixelStyle::PureWhite();
		}
		else if (Modal.ModalType == EShiftModalType::ColleagueBoom)
		{
			ModalTitleColor = ShiftPixelStyle::BrassHighlight();
		}
		else if (Modal.ModalType == EShiftModalType::Victory)
		{
			ModalTitleColor = ShiftPixelStyle::Lime();
		}
		Txt_ModalTitle->SetColorAndOpacity(FSlateColor(ModalTitleColor));
	}

	// 4. 动态角色立绘列（DaySummary 结构化视图附带姓名与顶班/加班状态胶囊）
	RebuildModalSprites(Subsystem, Modal);

	// 5. 正文区：DaySummary / 三大结局 / 同事破防均启用结构化图标分层视图，其余弹窗沿用多段正文
	const bool bUseStructuredDaySummary = (Modal.ModalType == EShiftModalType::DaySummary && Modal.bHasStructuredDaySummary);
	const bool bUseStructuredEnding = (
		(Modal.ModalType == EShiftModalType::Victory ||
		 Modal.ModalType == EShiftModalType::GameOver_Overwork ||
		 Modal.ModalType == EShiftModalType::GameOver_Dismissal) &&
		Modal.bHasStructuredEndingReport);
	const bool bUseStructuredBoom = (Modal.ModalType == EShiftModalType::ColleagueBoom && Modal.bHasStructuredBoomReport);

	if (bUseStructuredDaySummary || bUseStructuredEnding || bUseStructuredBoom)
	{
		EnsureDaySummaryPanelCreated();
		if (Box_DaySummaryPanel)
		{
			if (bUseStructuredDaySummary)
			{
				RebuildStructuredDaySummary(Modal);
			}
			else if (bUseStructuredEnding)
			{
				RebuildStructuredEndingReport(Modal);
			}
			else
			{
				RebuildStructuredBoomReport(Modal);
			}
			Box_DaySummaryPanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		if (Txt_ModalBody)
		{
			Txt_ModalBody->SetText(FText::GetEmpty());
			Txt_ModalBody->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	else
	{
		if (Box_DaySummaryPanel)
		{
			Box_DaySummaryPanel->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Txt_ModalBody)
		{
			TArray<FString> Lines;
			Lines.Reserve(Modal.BodyText.Num());
			for (const FText& Line : Modal.BodyText)
			{
				Lines.Add(ShiftPixelWidgetUtils::SanitizePixelString(Line.ToString()));
			}
			Txt_ModalBody->SetText(FText::FromString(FString::Join(Lines, TEXT("\n\n"))));
			Txt_ModalBody->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
			Txt_ModalBody->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	// 6. 底部黄铜确认键文案（先同步文案再重挂结局双按钮行，杜绝重挂时旧文本被冻结在重建后的 Slate 缓存中）
	const bool bIsEndingModal = (
		Modal.ModalType == EShiftModalType::Victory ||
		Modal.ModalType == EShiftModalType::GameOver_Dismissal ||
		Modal.ModalType == EShiftModalType::GameOver_Overwork);

	if (Txt_ModalFooter)
	{
		FString FooterClean = ShiftPixelWidgetUtils::SanitizePixelString(Modal.FooterPrompt.ToString());
		FooterClean.TrimStartAndEndInline();
		while (FooterClean.StartsWith(TEXT(">")))
		{
			FooterClean.RightChopInline(1, EAllowShrinking::No);
			FooterClean.TrimStartInline();
		}
		const FString FooterText = bIsEndingModal
			? ShiftLoc::Str(TEXT("ONE MORE WEEK [SHIFT]"), TEXT("再卷一周 [SHIFT]"))
			: (FooterClean.IsEmpty()
				? ShiftLoc::Str(TEXT("SHIFT OR CLICK TO CONTINUE"), TEXT("按 SHIFT 或点击继续"))
				: FooterClean);
		Txt_ModalFooter->SetText(FText::FromString(FooterText));
		Txt_ModalFooter->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		Txt_ModalFooter->SetJustification(ETextJustify::Center);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_ModalFooter,
			ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
			ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
	}

	if (bIsEndingModal)
	{
		EnsureEndingReturnButtonCreated();
	}
	if (Btn_ReturnToTitle)
	{
		Btn_ReturnToTitle->SetVisibility(bIsEndingModal ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bIsEndingModal && Txt_ReturnToTitleLabel)
		{
			Txt_ReturnToTitleLabel->SetText(FText::FromString(ShiftLoc::Pick(TEXT("TITLE SCREEN"), TEXT("返回大厅"))));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_ReturnToTitleLabel,
				ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
				ShiftPixelStyle::FontSizeSM,
				FVector2D(1.0f, 1.0f));
		}
	}

	ConfirmBtnHoverAlpha = 0.0f;
	bLastConfirmPressed = false;
	ReturnBtnHoverAlpha = 0.0f;
	bLastReturnPressed = false;
	UpdateConfirmHoverVisuals();

	BP_OnModalOpened(Modal.ModalType, bDangerModal);
}

void UShiftModalOverlayWidget::OnModalConfirmClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ConfirmModal();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftModalOverlayWidget::OnReturnToTitleClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel, 0.90f, 0.94f);
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->EnterTitleScreen();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftModalOverlayWidget::EnsureEndingReturnButtonCreated()
{
	using namespace ShiftModalOverlayInternal;

	if (Btn_ReturnToTitle || !Btn_ModalConfirm || !WidgetTree)
	{
		return;
	}

	UPanelWidget* OrigParent = Btn_ModalConfirm->GetParent();
	if (!OrigParent)
	{
		return;
	}

	Btn_ReturnToTitle = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_ModalReturnToTitle"));
	Txt_ReturnToTitleLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_ModalReturnToTitle"));
	if (!Btn_ReturnToTitle || !Txt_ReturnToTitleLabel)
	{
		return;
	}

	Txt_ReturnToTitleLabel->SetText(FText::FromString(ShiftLoc::Pick(TEXT("TITLE SCREEN"), TEXT("返回大厅"))));
	Txt_ReturnToTitleLabel->SetJustification(ETextJustify::Center);
	Txt_ReturnToTitleLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_ReturnToTitleLabel,
		ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
		ShiftPixelStyle::FontSizeSM,
		FVector2D(1.0f, 1.0f));

	Btn_ReturnToTitle->SetContent(Txt_ReturnToTitleLabel);
	Btn_ReturnToTitle->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Btn_ReturnToTitle->OnClicked.AddUniqueDynamic(this, &UShiftModalOverlayWidget::OnReturnToTitleClicked);

	const FLinearColor SteelBase = ShiftPixelStyle::PanelMid();
	UTexture2D* SteelTex = ThemeAsset ? ThemeAsset->UI_ChoiceKeep.Get() : nullptr;
	ShiftPixelWidgetUtils::ApplyNineSliceButton(
		Btn_ReturnToTitle,
		SteelTex,
		ShiftSliceMargins::ChoiceBtn,
		SteelBase,
		ScaleRGBPreserveAlpha(SteelBase, 1.25f),
		ScaleRGBPreserveAlpha(SteelBase, 0.80f),
		1.0f);
	// 与左侧 UI_BtnConfirm（11.5/15.5）视觉重心水平对齐
	ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ReturnToTitle, FMargin(26.0f, 12.0f, 26.0f, 15.0f), 2.0f);
	if (UButtonSlot* RetSlot = Cast<UButtonSlot>(Btn_ReturnToTitle->GetContentSlot()))
	{
		RetSlot->SetPadding(FMargin(0.0f));
		RetSlot->SetHorizontalAlignment(HAlign_Center);
		RetSlot->SetVerticalAlignment(VAlign_Center);
	}

	if (UHorizontalBox* ExistingHBox = Cast<UHorizontalBox>(OrigParent))
	{
		if (UHorizontalBoxSlot* HSlot = ExistingHBox->AddChildToHorizontalBox(Btn_ReturnToTitle))
		{
			HSlot->SetPadding(FMargin(16.0f, 0.0f, 0.0f, 0.0f));
			HSlot->SetHorizontalAlignment(HAlign_Center);
			HSlot->SetVerticalAlignment(VAlign_Center);
		}
		return;
	}

	if (UVerticalBox* ParentVBox = Cast<UVerticalBox>(OrigParent))
	{
		Box_EndingActionRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HBox_ModalEndingActions"));
		if (!Box_EndingActionRow)
		{
			return;
		}

		// 不保留旧 Slate 缓存（避免 RemoveFromParent 清空子控件 MyTextBlock 后复用僵尸 SButton 导致按钮文案永久冻结）
		const int32 ConfirmIdx = ParentVBox->GetChildIndex(Btn_ModalConfirm);
		FMargin ConfirmOrigPad(0.0f, 16.0f, 0.0f, 0.0f);
		if (UVerticalBoxSlot* OldVSlot = Cast<UVerticalBoxSlot>(Btn_ModalConfirm->Slot))
		{
			ConfirmOrigPad = OldVSlot->GetPadding();
			ConfirmOrigPad.Top = FMath::Max(ConfirmOrigPad.Top, 16.0f);
		}

		TArray<UWidget*> TrailingSiblings;
		if (ConfirmIdx != INDEX_NONE)
		{
			for (int32 i = ConfirmIdx + 1; i < ParentVBox->GetChildrenCount(); ++i)
			{
				if (UWidget* Sib = ParentVBox->GetChildAt(i))
				{
					TrailingSiblings.Add(Sib);
				}
			}
		}

		for (UWidget* Sib : TrailingSiblings)
		{
			Sib->RemoveFromParent();
		}
		Btn_ModalConfirm->RemoveFromParent();

		if (UHorizontalBoxSlot* S1 = Box_EndingActionRow->AddChildToHorizontalBox(Btn_ModalConfirm))
		{
			S1->SetHorizontalAlignment(HAlign_Center);
			S1->SetVerticalAlignment(VAlign_Center);
		}
		if (UHorizontalBoxSlot* S2 = Box_EndingActionRow->AddChildToHorizontalBox(Btn_ReturnToTitle))
		{
			S2->SetPadding(FMargin(18.0f, 0.0f, 0.0f, 0.0f));
			S2->SetHorizontalAlignment(HAlign_Center);
			S2->SetVerticalAlignment(VAlign_Center);
		}

		if (UVerticalBoxSlot* RowVSlot = ParentVBox->AddChildToVerticalBox(Box_EndingActionRow))
		{
			RowVSlot->SetHorizontalAlignment(HAlign_Center);
			RowVSlot->SetPadding(ConfirmOrigPad);
		}
		for (UWidget* Sib : TrailingSiblings)
		{
			ParentVBox->AddChildToVerticalBox(Sib);
		}
	}
}

void UShiftModalOverlayWidget::EnsureDaySummaryPanelCreated()
{
	if (Box_DaySummaryPanel || !Txt_ModalBody || !WidgetTree)
	{
		return;
	}

	UVerticalBox* ParentVBox = Cast<UVerticalBox>(Txt_ModalBody->GetParent());
	if (!ParentVBox)
	{
		return;
	}

	Box_DaySummaryPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VBox_ModalDaySummary"));
	if (!Box_DaySummaryPanel)
	{
		return;
	}
	Box_DaySummaryPanel->SetVisibility(ESlateVisibility::Collapsed);

	const int32 BodyIdx = ParentVBox->GetChildIndex(Txt_ModalBody);
	struct FSavedVSlot
	{
		UWidget* Widget = nullptr;
		FMargin Padding = FMargin(0.0f);
		TEnumAsByte<EHorizontalAlignment> HAlign = HAlign_Fill;
		TEnumAsByte<EVerticalAlignment> VAlign = VAlign_Fill;
		FSlateChildSize Size = FSlateChildSize(ESlateSizeRule::Automatic);
	};

	TArray<FSavedVSlot> TrailingSiblings;
	if (BodyIdx != INDEX_NONE)
	{
		for (int32 i = BodyIdx + 1; i < ParentVBox->GetChildrenCount(); ++i)
		{
			if (UWidget* Sib = ParentVBox->GetChildAt(i))
			{
				FSavedVSlot Saved;
				Saved.Widget = Sib;
				if (const UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(Sib->Slot))
				{
					Saved.Padding = VSlot->GetPadding();
					Saved.HAlign = VSlot->GetHorizontalAlignment();
					Saved.VAlign = VSlot->GetVerticalAlignment();
					Saved.Size = VSlot->GetSize();
				}
				TrailingSiblings.Add(Saved);
			}
		}
	}

	for (const FSavedVSlot& Saved : TrailingSiblings)
	{
		Saved.Widget->RemoveFromParent();
	}

	if (UVerticalBoxSlot* PanelSlot = ParentVBox->AddChildToVerticalBox(Box_DaySummaryPanel))
	{
		PanelSlot->SetHorizontalAlignment(HAlign_Fill);
		PanelSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 14.0f));
	}

	for (const FSavedVSlot& Saved : TrailingSiblings)
	{
		if (UVerticalBoxSlot* ReSlot = ParentVBox->AddChildToVerticalBox(Saved.Widget))
		{
			ReSlot->SetPadding(Saved.Padding);
			ReSlot->SetHorizontalAlignment(Saved.HAlign);
			ReSlot->SetVerticalAlignment(Saved.VAlign);
			ReSlot->SetSize(Saved.Size);
		}
	}
}

void UShiftModalOverlayWidget::RebuildStructuredDaySummary(const FShiftModalData& Modal)
{
	using namespace ShiftModalOverlayInternal;

	if (!Box_DaySummaryPanel || !WidgetTree)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_DaySummaryPanel);
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	// 1. 今日结算分层卡片（每条 1 行短标题 + 右对齐语义胶囊，一目了然）
	for (int32 RowIdx = 0; RowIdx < Modal.SummaryRows.Num(); ++RowIdx)
	{
		const FShiftDaySummaryRow& RowData = Modal.SummaryRows[RowIdx];

		UBorder* RowCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UHorizontalBox* RowHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* AccentSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* AccentBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UTextBlock* TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		USpacer* FlexSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		UHorizontalBox* ChipsBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (!RowCard || !RowHBox || !AccentSize || !AccentBar || !TitleText || !FlexSpacer || !ChipsBox)
		{
			continue;
		}

		// 深色语义行底板 + 左侧 4px 高对比竖条
		FSlateBrush CardBrush;
		CardBrush.DrawAs = ESlateBrushDrawType::Box;
		CardBrush.TintColor = FSlateColor(FLinearColor::White);
		RowCard->SetBrush(CardBrush);
		RowCard->SetBrushColor(GetToneRowBgColor(RowData.RowTone));
		RowCard->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));

		AccentSize->SetWidthOverride(4.0f);
		FSlateBrush AccentBrush;
		AccentBrush.DrawAs = ESlateBrushDrawType::Box;
		AccentBrush.TintColor = FSlateColor(FLinearColor::White);
		AccentBar->SetBrush(AccentBrush);
		AccentBar->SetBrushColor(GetToneAccentColor(RowData.RowTone));
		AccentSize->SetContent(AccentBar);

		if (UHorizontalBoxSlot* S = RowHBox->AddChildToHorizontalBox(AccentSize))
		{
			S->SetVerticalAlignment(VAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
		}

		TitleText->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(RowData.Title.ToString())));
		TitleText->SetColorAndOpacity(FSlateColor(
			RowData.RowTone == EShiftSummaryTone::Positive
				? ShiftPixelStyle::Lime()
				: (RowData.RowTone == EShiftSummaryTone::Danger ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::PaperCream())));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(TitleText, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		if (UHorizontalBoxSlot* S = RowHBox->AddChildToHorizontalBox(TitleText))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 9.0f, 10.0f, 9.0f));
		}

		if (UHorizontalBoxSlot* S = RowHBox->AddChildToHorizontalBox(FlexSpacer))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		for (int32 ChipIdx = 0; ChipIdx < RowData.Chips.Num(); ++ChipIdx)
		{
			const FShiftSummaryChip& Chip = RowData.Chips[ChipIdx];
			const FString CleanLabel = ShiftPixelWidgetUtils::SanitizePixelString(Chip.Label.ToString());
			if (CleanLabel.IsEmpty())
			{
				continue;
			}
			const float RightGap = (ChipIdx + 1 < RowData.Chips.Num()) ? 6.0f : 0.0f;
			ShiftPixelWidgetUtils::AppendPixelChipPill(
				WidgetTree,
				ChipsBox,
				ThemeAsset.Get(),
				CleanLabel,
				GetTonePillColor(Chip.Tone),
				FMargin(8.0f, 3.0f, 8.0f, 3.0f),
				RightGap,
				ShiftPixelStyle::FontSizeSM,
				ShiftPixelStyle::PureWhite());
		}

		if (UHorizontalBoxSlot* S = RowHBox->AddChildToHorizontalBox(ChipsBox))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 6.0f));
		}

		RowCard->SetContent(RowHBox);
		if (UVerticalBoxSlot* VSlot = Box_DaySummaryPanel->AddChildToVerticalBox(RowCard))
		{
			VSlot->SetHorizontalAlignment(HAlign_Fill);
			VSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 7.0f));
		}
	}

	// 2. 明日关键变动紧凑条（仅展示次日新增/升级的 3~5 个关键标签，取代整段规则墙）
	if (!Modal.TomorrowChips.IsEmpty())
	{
		UBorder* TomorrowBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UVerticalBox* TomorrowVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* TomorrowTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		UWrapBox* ChipsWrap = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
		if (TomorrowBox && TomorrowVBox && TomorrowTitle && ChipsWrap)
		{
			FSlateBrush StripBrush;
			StripBrush.DrawAs = ESlateBrushDrawType::Box;
			StripBrush.TintColor = FSlateColor(FLinearColor::White);
			TomorrowBox->SetBrush(StripBrush);
			TomorrowBox->SetBrushColor(ShiftPixelStyle::FromHex(TEXT("#0E1322")));
			TomorrowBox->SetPadding(FMargin(12.0f, 9.0f, 12.0f, 9.0f));

			const FString HeaderStr = Modal.TomorrowHeader.IsEmpty()
				? ShiftLoc::Str(TEXT("TOMORROW'S SHIFTS"), TEXT("明日变动"))
				: ShiftPixelWidgetUtils::SanitizePixelString(Modal.TomorrowHeader.ToString());
			TomorrowTitle->SetText(FText::FromString(HeaderStr));
			TomorrowTitle->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassGold()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(TomorrowTitle, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
			if (UVerticalBoxSlot* S = TomorrowVBox->AddChildToVerticalBox(TomorrowTitle))
			{
				S->SetHorizontalAlignment(HAlign_Left);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
			}

			ChipsWrap->SetInnerSlotPadding(FVector2D(7.0f, 6.0f));
			for (const FShiftSummaryChip& Chip : Modal.TomorrowChips)
			{
				const FString CleanLabel = ShiftPixelWidgetUtils::SanitizePixelString(Chip.Label.ToString());
				if (CleanLabel.IsEmpty())
				{
					continue;
				}
				UBorder* PillBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
				UTextBlock* PillText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				if (!PillBorder || !PillText)
				{
					continue;
				}
				ShiftPixelWidgetUtils::ApplyChipPill(
					PillBorder,
					ThemeAsset.Get(),
					GetTonePillColor(Chip.Tone),
					FMargin(8.0f, 3.0f, 8.0f, 3.0f));
				PillText->SetText(FText::FromString(CleanLabel));
				PillText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(PillText, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
				PillBorder->SetContent(PillText);

				if (UWrapBoxSlot* WSlot = ChipsWrap->AddChildToWrapBox(PillBorder))
				{
					WSlot->SetVerticalAlignment(VAlign_Center);
				}
			}

			if (UVerticalBoxSlot* S = TomorrowVBox->AddChildToVerticalBox(ChipsWrap))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
			}

			TomorrowBox->SetContent(TomorrowVBox);
			if (UVerticalBoxSlot* VSlot = Box_DaySummaryPanel->AddChildToVerticalBox(TomorrowBox))
			{
				VSlot->SetHorizontalAlignment(HAlign_Fill);
				VSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
			}
		}
	}
}

UTexture2D* UShiftModalOverlayWidget::ResolveModalIcon(uint8 IconEnumVal) const
{
	if (!ThemeAsset)
	{
		return nullptr;
	}
	switch (static_cast<EShiftPerkIconType>(IconEnumVal))
	{
	case EShiftPerkIconType::KPI:             return ThemeAsset->Icon_KPI.Get();
	case EShiftPerkIconType::San:             return ThemeAsset->Icon_San.Get();
	case EShiftPerkIconType::Blame:           return ThemeAsset->Icon_Blame.Get();
	case EShiftPerkIconType::ShiftArrow:      return ThemeAsset->Icon_ShiftArrow.Get();
	case EShiftPerkIconType::Slacking:        return ThemeAsset->Icon_Slacking.Get();
	case EShiftPerkIconType::ClockOut:        return ThemeAsset->Icon_ClockOut.Get();
	case EShiftPerkIconType::TargetCrosshair: return ThemeAsset->Icon_TargetCrosshair.Get();
	case EShiftPerkIconType::BoomWarn:        return ThemeAsset->Icon_BoomWarn.Get();
	default:                                  return ThemeAsset->Icon_KPI.Get();
	}
}

void UShiftModalOverlayWidget::RebuildStructuredEndingReport(const FShiftModalData& Modal)
{
	using namespace ShiftModalOverlayInternal;

	if (!Box_DaySummaryPanel || !WidgetTree)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_DaySummaryPanel);
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const bool bIsVictory = (Modal.ModalType == EShiftModalType::Victory);
	const EShiftSummaryTone HeaderTone = bIsVictory ? EShiftSummaryTone::Positive : EShiftSummaryTone::Danger;

	// 1. 顶部「1 行短判词 + 醒目诊断称号横幅」卡片
	{
		UBorder* BannerCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UHorizontalBox* BannerOuter = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* AccentSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* AccentBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UVerticalBox* BannerContent = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* VerdictTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UBorder* TagPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UTextBlock* TagTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		UTextBlock* CareerTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		USpacer* RowSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		UHorizontalBox* HighlightsBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

		if (BannerCard && BannerOuter && AccentSize && AccentBar && BannerContent && VerdictTxt &&
			TitleRow && TagPill && TagTxt && CareerTxt && RowSpacer && HighlightsBox)
		{
			FSlateBrush CardBrush;
			CardBrush.DrawAs = ESlateBrushDrawType::Box;
			CardBrush.TintColor = FSlateColor(FLinearColor::White);
			BannerCard->SetBrush(CardBrush);
			BannerCard->SetBrushColor(GetToneRowBgColor(HeaderTone));
			BannerCard->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));

			AccentSize->SetWidthOverride(4.0f);
			FSlateBrush AccentBrush;
			AccentBrush.DrawAs = ESlateBrushDrawType::Box;
			AccentBrush.TintColor = FSlateColor(FLinearColor::White);
			AccentBar->SetBrush(AccentBrush);
			AccentBar->SetBrushColor(GetToneAccentColor(HeaderTone));
			AccentSize->SetContent(AccentBar);
			if (UHorizontalBoxSlot* S = BannerOuter->AddChildToHorizontalBox(AccentSize))
			{
				S->SetVerticalAlignment(VAlign_Fill);
				S->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
			}

			// 短判词（1 行）
			VerdictTxt->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Modal.EndingVerdictLine.ToString())));
			VerdictTxt->SetAutoWrapText(true);
			VerdictTxt->SetColorAndOpacity(FSlateColor(bIsVictory ? ShiftPixelStyle::PaperCream() : ShiftPixelStyle::QuotePink()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(VerdictTxt, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
			if (UVerticalBoxSlot* S = BannerContent->AddChildToVerticalBox(VerdictTxt))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
				S->SetPadding(FMargin(0.0f, 9.0f, 0.0f, 6.0f));
			}

			// 诊断称号行 + 迷你顶班/离场高亮图标胶囊
			ShiftPixelWidgetUtils::ApplyChipPill(
				TagPill,
				ThemeAsset.Get(),
				bIsVictory ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillOrange(),
				FMargin(7.0f, 2.0f, 7.0f, 2.0f));
			TagTxt->SetText(FText::FromString(ShiftLoc::Pick(TEXT("CAREER VERDICT"), TEXT("职场诊断"))));
			TagTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(TagTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
			TagPill->SetContent(TagTxt);
			if (UHorizontalBoxSlot* S = TitleRow->AddChildToHorizontalBox(TagPill))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
			}

			CareerTxt->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Modal.EndingCareerTitle.ToString())));
			CareerTxt->SetColorAndOpacity(FSlateColor(bIsVictory ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(CareerTxt, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
			if (UHorizontalBoxSlot* S = TitleRow->AddChildToHorizontalBox(CareerTxt))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}

			if (UHorizontalBoxSlot* S = TitleRow->AddChildToHorizontalBox(RowSpacer))
			{
				S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}

			for (int32 i = 0; i < Modal.EndingHighlightChips.Num(); ++i)
			{
				const FShiftSummaryChip& Chip = Modal.EndingHighlightChips[i];
				UTexture2D* IconTex = Modal.EndingHighlightIcons.IsValidIndex(i)
					? ResolveModalIcon(Modal.EndingHighlightIcons[i])
					: nullptr;
				const float GapAfter = (i + 1 < Modal.EndingHighlightChips.Num()) ? 6.0f : 0.0f;
				ShiftPixelWidgetUtils::AppendPixelIconChipPill(
					WidgetTree,
					HighlightsBox,
					ThemeAsset.Get(),
					IconTex,
					FVector2D(16.0f, 16.0f),
					ShiftPixelWidgetUtils::SanitizePixelString(Chip.Label.ToString()),
					GetTonePillColor(Chip.Tone),
					FMargin(6.0f, 2.0f, 7.0f, 2.0f),
					GapAfter,
					ShiftPixelStyle::FontSizeXS,
					ShiftPixelStyle::PureWhite());
			}
			if (UHorizontalBoxSlot* S = TitleRow->AddChildToHorizontalBox(HighlightsBox))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}

			if (UVerticalBoxSlot* S = BannerContent->AddChildToVerticalBox(TitleRow))
			{
				S->SetHorizontalAlignment(HAlign_Fill);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 9.0f));
			}

			if (UHorizontalBoxSlot* S = BannerOuter->AddChildToHorizontalBox(BannerContent))
			{
				S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				S->SetVerticalAlignment(VAlign_Fill);
			}

			BannerCard->SetContent(BannerOuter);
			if (UVerticalBoxSlot* VSlot = Box_DaySummaryPanel->AddChildToVerticalBox(BannerCard))
			{
				VSlot->SetHorizontalAlignment(HAlign_Fill);
				VSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
			}
		}
	}

	// 2. 精简 2×3 像素图标战报网格（24px 清晰像素图标 + 大号数字 + 短标签，扫读零负担）
	const int32 TotalTiles = FMath::Min(Modal.EndingStatValues.Num(), Modal.EndingStatLabels.Num());
	constexpr int32 ColsPerRow = 3;
	for (int32 RowStart = 0; RowStart < TotalTiles; RowStart += ColsPerRow)
	{
		UHorizontalBox* GridRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (!GridRow)
		{
			continue;
		}

		for (int32 Col = 0; Col < ColsPerRow; ++Col)
		{
			const int32 Idx = RowStart + Col;
			if (Idx >= TotalTiles)
			{
				break;
			}

			const EShiftSummaryTone Tone = Modal.EndingStatTones.IsValidIndex(Idx)
				? Modal.EndingStatTones[Idx]
				: EShiftSummaryTone::Neutral;
			UTexture2D* TileIcon = Modal.EndingStatIcons.IsValidIndex(Idx)
				? ResolveModalIcon(Modal.EndingStatIcons[Idx])
				: nullptr;

			UBorder* TileCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			UHorizontalBox* TileHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			UBorder* IconBackdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			UImage* IconImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			UVerticalBox* TextCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			UTextBlock* ValTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			UTextBlock* LblTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			if (!TileCard || !TileHBox || !IconBackdrop || !IconImg || !TextCol || !ValTxt || !LblTxt)
			{
				continue;
			}

			FSlateBrush TileBrush;
			TileBrush.DrawAs = ESlateBrushDrawType::Box;
			TileBrush.TintColor = FSlateColor(FLinearColor::White);
			TileCard->SetBrush(TileBrush);
			TileCard->SetBrushColor(bIsVictory
				? ShiftPixelStyle::FromHex(TEXT("#11172A"))
				: ShiftPixelStyle::FromHex(TEXT("#1D101E")));
			TileCard->SetPadding(FMargin(10.0f, 8.0f, 10.0f, 8.0f));

			// 图标底托（32x32 暗框衬托 24x24 清晰像素图标）
			FSlateBrush IconBgBrush;
			IconBgBrush.DrawAs = ESlateBrushDrawType::Box;
			IconBgBrush.TintColor = FSlateColor(FLinearColor::White);
			IconBackdrop->SetBrush(IconBgBrush);
			IconBackdrop->SetBrushColor(ShiftPixelStyle::FromHex(TEXT("#0B0F1C")));
			IconBackdrop->SetPadding(FMargin(4.0f));
			ShiftPixelWidgetUtils::ApplyCrispImage(IconImg, TileIcon, FVector2D(24.0f, 24.0f), FLinearColor::White);
			IconBackdrop->SetContent(IconImg);
			if (UHorizontalBoxSlot* S = TileHBox->AddChildToHorizontalBox(IconBackdrop))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
			}

			const FLinearColor ValColor =
				(Tone == EShiftSummaryTone::Positive) ? ShiftPixelStyle::Lime() :
				(Tone == EShiftSummaryTone::Warning)  ? ShiftPixelStyle::BrassHighlight() :
				(Tone == EShiftSummaryTone::Danger)   ? ShiftPixelStyle::TitlePink() :
				                                        ShiftPixelStyle::PureWhite();
			ValTxt->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Modal.EndingStatValues[Idx].ToString())));
			ValTxt->SetColorAndOpacity(FSlateColor(ValColor));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(ValTxt, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
			if (UVerticalBoxSlot* S = TextCol->AddChildToVerticalBox(ValTxt))
			{
				S->SetHorizontalAlignment(HAlign_Left);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 2.0f));
			}

			LblTxt->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Modal.EndingStatLabels[Idx].ToString())));
			LblTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(LblTxt, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
			if (UVerticalBoxSlot* S = TextCol->AddChildToVerticalBox(LblTxt))
			{
				S->SetHorizontalAlignment(HAlign_Left);
			}

			if (UHorizontalBoxSlot* S = TileHBox->AddChildToHorizontalBox(TextCol))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}

			TileCard->SetContent(TileHBox);
			if (UHorizontalBoxSlot* HSlot = GridRow->AddChildToHorizontalBox(TileCard))
			{
				HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				HSlot->SetVerticalAlignment(VAlign_Fill);
				HSlot->SetPadding(FMargin(0.0f, 0.0f, (Col + 1 < ColsPerRow) ? 8.0f : 0.0f, 0.0f));
			}
		}

		if (UVerticalBoxSlot* VSlot = Box_DaySummaryPanel->AddChildToVerticalBox(GridRow))
		{
			VSlot->SetHorizontalAlignment(HAlign_Fill);
			VSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, (RowStart + ColsPerRow < TotalTiles) ? 8.0f : 0.0f));
		}
	}
}

void UShiftModalOverlayWidget::RebuildStructuredBoomReport(const FShiftModalData& Modal)
{
	using namespace ShiftModalOverlayInternal;

	if (!Box_DaySummaryPanel || !WidgetTree)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_DaySummaryPanel);
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	// 1. 破防事件暗红语义说明卡
	if (!Modal.BoomHeadline.IsEmpty())
	{
		UBorder* DescCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UHorizontalBox* DescHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* AccentSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* AccentBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UTextBlock* DescTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (DescCard && DescHBox && AccentSize && AccentBar && DescTxt)
		{
			FSlateBrush CardBrush;
			CardBrush.DrawAs = ESlateBrushDrawType::Box;
			CardBrush.TintColor = FSlateColor(FLinearColor::White);
			DescCard->SetBrush(CardBrush);
			DescCard->SetBrushColor(GetToneRowBgColor(EShiftSummaryTone::Danger));
			DescCard->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));

			AccentSize->SetWidthOverride(4.0f);
			FSlateBrush AccentBrush;
			AccentBrush.DrawAs = ESlateBrushDrawType::Box;
			AccentBrush.TintColor = FSlateColor(FLinearColor::White);
			AccentBar->SetBrush(AccentBrush);
			AccentBar->SetBrushColor(ShiftPixelStyle::Red());
			AccentSize->SetContent(AccentBar);
			if (UHorizontalBoxSlot* S = DescHBox->AddChildToHorizontalBox(AccentSize))
			{
				S->SetVerticalAlignment(VAlign_Fill);
				S->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
			}

			DescTxt->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Modal.BoomHeadline.ToString())));
			DescTxt->SetAutoWrapText(true);
			DescTxt->SetLineHeightPercentage(1.30f);
			DescTxt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(DescTxt, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
			if (UHorizontalBoxSlot* S = DescHBox->AddChildToHorizontalBox(DescTxt))
			{
				S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 10.0f));
			}

			DescCard->SetContent(DescHBox);
			if (UVerticalBoxSlot* VSlot = Box_DaySummaryPanel->AddChildToVerticalBox(DescCard))
			{
				VSlot->SetHorizontalAlignment(HAlign_Fill);
				VSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
			}
		}
	}

	// 2. 底部居中图标化惩罚胶囊条（黑锅/KPI/精力惩罚 + 离场/清零状态）
	if (!Modal.BoomPunishChips.IsEmpty())
	{
		UHorizontalBox* ChipsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (ChipsRow)
		{
			for (int32 i = 0; i < Modal.BoomPunishChips.Num(); ++i)
			{
				const FShiftSummaryChip& Chip = Modal.BoomPunishChips[i];
				UTexture2D* IconTex = Modal.BoomPunishIcons.IsValidIndex(i)
					? ResolveModalIcon(Modal.BoomPunishIcons[i])
					: nullptr;
				const float GapAfter = (i + 1 < Modal.BoomPunishChips.Num()) ? 8.0f : 0.0f;
				ShiftPixelWidgetUtils::AppendPixelIconChipPill(
					WidgetTree,
					ChipsRow,
					ThemeAsset.Get(),
					IconTex,
					FVector2D(18.0f, 18.0f),
					ShiftPixelWidgetUtils::SanitizePixelString(Chip.Label.ToString()),
					GetTonePillColor(Chip.Tone),
					FMargin(9.0f, 4.0f, 10.0f, 4.0f),
					GapAfter,
					ShiftPixelStyle::FontSizeSM,
					ShiftPixelStyle::PureWhite());
			}
			if (UVerticalBoxSlot* VSlot = Box_DaySummaryPanel->AddChildToVerticalBox(ChipsRow))
			{
				VSlot->SetHorizontalAlignment(HAlign_Center);
				VSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
			}
		}
	}
}

UShiftGameSubsystem* UShiftModalOverlayWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}

void UShiftModalOverlayWidget::ApplyStaticChromeAndTypography()
{
	using namespace ShiftModalOverlayInternal;

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	if (Size_ModalBox)
	{
		Size_ModalBox->SetWidthOverride(720.0f);
	}

	ShiftPixelWidgetUtils::ApplyBrassDivider(Border_ModalDivider, ThemeAsset.Get());
	if (Border_ModalDivider)
	{
		if (USizeBox* DivSize = Cast<USizeBox>(Border_ModalDivider->GetParent()))
		{
			DivSize->SetHeightOverride(12.0f);
		}
		if (UVerticalBoxSlot* BodySlot = Txt_ModalBody ? Cast<UVerticalBoxSlot>(Txt_ModalBody->Slot) : nullptr)
		{
			FMargin P = BodySlot->GetPadding();
			P.Top = FMath::Max(P.Top, 10.0f);
			P.Bottom = FMath::Max(P.Bottom, 16.0f);
			BodySlot->SetPadding(P);
		}
	}

	if (Btn_ModalConfirm)
	{
		const FLinearColor ConfirmBase = ShiftPixelStyle::BrassGold();
		UTexture2D* ConfirmTex = ThemeAsset ? ThemeAsset->UI_BtnConfirm.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_ModalConfirm,
			ConfirmTex,
			ShiftSliceMargins::ConfirmBtn,
			ConfirmBase,
			ScaleRGBPreserveAlpha(ConfirmBase, 1.24f),
			ScaleRGBPreserveAlpha(ConfirmBase, 0.80f),
			1.0f);
		if (ConfirmTex)
		{
			ShiftPixelWidgetUtils::OverrideButtonStateTints(
				Btn_ModalConfirm,
				FLinearColor::White,
				FLinearColor(1.38f, 1.62f, 2.20f, 1.0f),
				FLinearColor(0.76f, 0.70f, 0.64f, 1.0f));
		}
		Btn_ModalConfirm->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ModalConfirm, FMargin(30.0f, 11.5f, 30.0f, 15.5f), 2.0f);
		if (UButtonSlot* ConfirmSlot = Cast<UButtonSlot>(Btn_ModalConfirm->GetContentSlot()))
		{
			ConfirmSlot->SetPadding(FMargin(0.0f));
			ConfirmSlot->SetHorizontalAlignment(HAlign_Center);
			ConfirmSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ModalTitle, FontAsset, ShiftPixelStyle::FontSizeLG, FVector2D(2.0f, 2.0f));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ModalBody, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ModalFooter, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D::ZeroVector);

	if (Txt_ModalBody)
	{
		Txt_ModalBody->SetLineHeightPercentage(1.30f);
	}
	if (Txt_ModalFooter)
	{
		Txt_ModalFooter->SetJustification(ETextJustify::Center);
	}
}

void UShiftModalOverlayWidget::UpdateConfirmHoverVisuals()
{
	if (Btn_ModalConfirm)
	{
		if (bLastConfirmPressed)
		{
			Btn_ModalConfirm->SetRenderTranslation(FVector2D(0.0, 2.0));
			Btn_ModalConfirm->SetRenderScale(FVector2D(0.97, 0.97));
		}
		else
		{
			const float Scale = FMath::Lerp(1.0f, 1.06f, ConfirmBtnHoverAlpha);
			Btn_ModalConfirm->SetRenderTranslation(FVector2D(0.0, -4.0 * ConfirmBtnHoverAlpha));
			Btn_ModalConfirm->SetRenderScale(FVector2D(Scale, Scale));
		}
	}

	if (Btn_ReturnToTitle && Btn_ReturnToTitle->IsVisible())
	{
		if (bLastReturnPressed)
		{
			Btn_ReturnToTitle->SetRenderTranslation(FVector2D(0.0, 2.0));
			Btn_ReturnToTitle->SetRenderScale(FVector2D(0.97, 0.97));
		}
		else
		{
			const float Scale = FMath::Lerp(1.0f, 1.05f, ReturnBtnHoverAlpha);
			Btn_ReturnToTitle->SetRenderTranslation(FVector2D(0.0, -3.5 * ReturnBtnHoverAlpha));
			Btn_ReturnToTitle->SetRenderScale(FVector2D(Scale, Scale));
		}
	}
}

void UShiftModalOverlayWidget::RebuildModalSprites(
	const UShiftGameSubsystem* Subsystem,
	const FShiftModalData& Modal)
{
	if (!Box_ModalSprites || !WidgetTree)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_ModalSprites);

	if (!ThemeAsset)
	{
		Box_ModalSprites->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FLinearColor GraySpriteTint(0.42f, 0.44f, 0.48f, 0.72f);

	const float StandardPortraitPx = Modal.bHasStructuredEndingReport ? 104.0f : 128.0f;
	auto AppendModalSprite = [this, StandardPortraitPx](
		UTexture2D* SpriteTex,
		UTexture2D* PortraitBoxTex,
		const FLinearColor& FallbackBoxColor,
		const FLinearColor& Tint = FLinearColor::White)
	{
		if (!SpriteTex)
		{
			return;
		}

		UBorder* PortraitFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		USizeBox* SpriteSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UImage* SpriteImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (!PortraitFrame || !SpriteSizeBox || !SpriteImage)
		{
			return;
		}

		// 弹窗立绘采用 128x128（结构化结局战报收紧至 104x104，给下方 2x3 图标格留足呼吸空间）
		const FVector2D ModalMugshotSize(StandardPortraitPx, StandardPortraitPx);
		SpriteSizeBox->SetWidthOverride(StandardPortraitPx);
		SpriteSizeBox->SetHeightOverride(StandardPortraitPx);
		ShiftPixelWidgetUtils::ApplyCrispImage(SpriteImage, SpriteTex, ModalMugshotSize, Tint);
		SpriteSizeBox->SetContent(SpriteImage);

		UTexture2D* EffectiveFrameTex = PortraitBoxTex
			? PortraitBoxTex
			: ThemeAsset->UI_PortraitBox_Normal.Get();
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			PortraitFrame,
			EffectiveFrameTex,
			ShiftSliceMargins::PortraitBox,
			FallbackBoxColor,
			FLinearColor::White,
			1.0f);
		PortraitFrame->SetPadding(FMargin(8.0f, 8.0f, 8.0f, 4.0f));
		PortraitFrame->SetClipping(EWidgetClipping::ClipToBounds);
		PortraitFrame->SetContent(SpriteSizeBox);

		if (UHorizontalBoxSlot* HSlot = Box_ModalSprites->AddChildToHorizontalBox(PortraitFrame))
		{
			HSlot->SetPadding(FMargin(8.0f, 0.0f));
			HSlot->SetHorizontalAlignment(HAlign_Center);
			HSlot->SetVerticalAlignment(VAlign_Center);
		}
	};

	auto GetColleagueTint = [Subsystem, &GraySpriteTint](EShiftColleagueId ColId) -> FLinearColor
	{
		if (Subsystem && Subsystem->GetColleagueState(ColId).bIsLeaves)
		{
			return GraySpriteTint;
		}
		return FLinearColor::White;
	};

	auto GetColleagueSprite = [this, Subsystem](EShiftColleagueId ColId, bool bForceHigh = false) -> UTexture2D*
	{
		bool bHigh = bForceHigh;
		if (!bHigh && Subsystem)
		{
			const FShiftColleagueRunTime ColState = Subsystem->GetColleagueState(ColId);
			bHigh = UShiftUIThemeDataAsset::IsColleagueHighBlame(ColState.CurrentBlame, ColState.bIsLeaves);
		}
		return ThemeAsset->GetColleagueAvatar(ColId, bHigh);
	};

	const bool bPlayerHighBlame = Subsystem && UShiftUIThemeDataAsset::IsPlayerHighBlame(Subsystem->GetBlame());
	UTexture2D* BossAngryTex = ThemeAsset->Spr_Boss_Angry ? ThemeAsset->Spr_Boss_Angry.Get() : ThemeAsset->Spr_Boss.Get();
	UTexture2D* HRAngryTex   = ThemeAsset->Spr_HR_Angry   ? ThemeAsset->Spr_HR_Angry.Get()   : ThemeAsset->Spr_HR.Get();

	UTexture2D* PortraitNormal = ThemeAsset->UI_PortraitBox_Normal.Get();
	UTexture2D* PortraitDark   = ThemeAsset->UI_PortraitBox_Dark.Get();
	UTexture2D* PortraitBoss   = ThemeAsset->UI_PortraitBox_Boss.Get();

	switch (Modal.ModalType)
	{
	case EShiftModalType::GameIntro:
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, false), PortraitNormal, ShiftPixelStyle::SlotDarkBg());
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(true, false), PortraitDark, ShiftPixelStyle::CardBackBg());
		AppendModalSprite(ThemeAsset->Spr_Boss.Get(), PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::ColleagueBoom:
	{
		const FString TitleStr = Modal.Title.ToString();
		bool bMatchedSingle = false;
		if (TitleStr.Contains(TEXT("小李")) ||
			TitleStr.Contains(TEXT("Leo"), ESearchCase::IgnoreCase) ||
			TitleStr.Contains(TEXT("Intern"), ESearchCase::IgnoreCase))
		{
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Li, true), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("老张")) ||
			TitleStr.Contains(TEXT("Hank"), ESearchCase::IgnoreCase) ||
			TitleStr.Contains(TEXT("Contractor"), ESearchCase::IgnoreCase))
		{
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Zhang, true), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("陈哥")) ||
			TitleStr.Contains(TEXT("王哥")) ||
			TitleStr.Contains(TEXT("Chad"), ESearchCase::IgnoreCase) ||
			TitleStr.Contains(TEXT("PM"), ESearchCase::IgnoreCase))
		{
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Chen, true), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
			bMatchedSingle = true;
		}

		if (!bMatchedSingle)
		{
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Li), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Zhang), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Chen), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
		}
		break;
	}

	case EShiftModalType::GameOver_Overwork:
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, true), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GraySpriteTint);
		AppendModalSprite(BossAngryTex, PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::GameOver_Dismissal:
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, true), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GraySpriteTint);
		AppendModalSprite(BossAngryTex, PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		AppendModalSprite(HRAngryTex, PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::Victory:
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, bPlayerHighBlame), PortraitNormal, ShiftPixelStyle::SlotDarkBg());
		AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Li), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
		AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Zhang), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
		AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Chen), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
		break;

	case EShiftModalType::DaySummary:
	{
		if (!Modal.bHasStructuredDaySummary)
		{
			AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, bPlayerHighBlame), PortraitNormal, ShiftPixelStyle::SlotDarkBg());
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Li), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Zhang), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Chen), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
			break;
		}

		// V5.1 结构化日终结算头像列：96x96 紧凑立绘 + 角色名 + 顶班/加班状态胶囊（顶班高亮、准点溜走微暗、离职灰态）
		using namespace ShiftModalOverlayInternal;
		const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
		const FLinearColor IdleColleagueTint(0.56f, 0.59f, 0.66f, 0.85f);

		auto AppendSummaryPortrait = [this, FontAsset](
			UTexture2D* SpriteTex,
			UTexture2D* FrameTex,
			const FLinearColor& FallbackBoxColor,
			const FLinearColor& SpriteTint,
			const FString& DisplayName,
			const FString& BadgeStr,
			EShiftSummaryTone BadgeTone,
			bool bBrightName)
		{
			if (!SpriteTex)
			{
				return;
			}

			UVerticalBox* CardCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			UBorder* PortraitFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			USizeBox* SpriteSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			UImage* SpriteImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			UTextBlock* NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			UBorder* BadgePill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			UTextBlock* BadgeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			if (!CardCol || !PortraitFrame || !SpriteSizeBox || !SpriteImage || !NameText || !BadgePill || !BadgeText)
			{
				return;
			}

			const FVector2D CompactMugSize(96.0f, 96.0f);
			SpriteSizeBox->SetWidthOverride(96.0f);
			SpriteSizeBox->SetHeightOverride(96.0f);
			ShiftPixelWidgetUtils::ApplyCrispImage(SpriteImage, SpriteTex, CompactMugSize, SpriteTint);
			SpriteSizeBox->SetContent(SpriteImage);

			UTexture2D* EffectiveFrame = FrameTex ? FrameTex : ThemeAsset->UI_PortraitBox_Normal.Get();
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				PortraitFrame,
				EffectiveFrame,
				ShiftSliceMargins::PortraitBox,
				FallbackBoxColor,
				FLinearColor::White,
				1.0f);
			PortraitFrame->SetPadding(FMargin(6.0f, 6.0f, 6.0f, 4.0f));
			PortraitFrame->SetClipping(EWidgetClipping::ClipToBounds);
			PortraitFrame->SetContent(SpriteSizeBox);

			if (UVerticalBoxSlot* S = CardCol->AddChildToVerticalBox(PortraitFrame))
			{
				S->SetHorizontalAlignment(HAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
			}

			NameText->SetText(FText::FromString(DisplayName));
			NameText->SetJustification(ETextJustify::Center);
			NameText->SetColorAndOpacity(FSlateColor(bBrightName ? ShiftPixelStyle::PaperCream() : ShiftPixelStyle::Muted()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(NameText, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
			if (UVerticalBoxSlot* S = CardCol->AddChildToVerticalBox(NameText))
			{
				S->SetHorizontalAlignment(HAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));
			}

			ShiftPixelWidgetUtils::ApplyChipPill(
				BadgePill,
				ThemeAsset.Get(),
				GetTonePillColor(BadgeTone),
				FMargin(7.0f, 2.0f, 7.0f, 2.0f));
			BadgeText->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(BadgeStr)));
			BadgeText->SetJustification(ETextJustify::Center);
			BadgeText->SetColorAndOpacity(FSlateColor(
				BadgeTone == EShiftSummaryTone::Neutral ? ShiftPixelStyle::SlateLight() : ShiftPixelStyle::PureWhite()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(BadgeText, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
			BadgePill->SetContent(BadgeText);

			if (UVerticalBoxSlot* S = CardCol->AddChildToVerticalBox(BadgePill))
			{
				S->SetHorizontalAlignment(HAlign_Center);
			}

			if (UHorizontalBoxSlot* HSlot = Box_ModalSprites->AddChildToHorizontalBox(CardCol))
			{
				HSlot->SetPadding(FMargin(10.0f, 0.0f));
				HSlot->SetHorizontalAlignment(HAlign_Center);
				HSlot->SetVerticalAlignment(VAlign_Top);
			}
		};

		// 主角头像 + 当日下班状态
		const bool bPlayerOvertime = (Modal.PlayerStatusTone == EShiftSummaryTone::Danger);
		AppendSummaryPortrait(
			ThemeAsset->GetPlayerAvatar(false, bPlayerHighBlame || bPlayerOvertime),
			bPlayerOvertime ? PortraitDark : PortraitNormal,
			ShiftPixelStyle::SlotDarkBg(),
			FLinearColor::White,
			ShiftLoc::Str(TEXT("Me"), TEXT("我")),
			Modal.PlayerStatusBadge.IsEmpty()
				? ShiftLoc::Str(TEXT("CLOCKED OUT"), TEXT("下班"))
				: Modal.PlayerStatusBadge.ToString(),
			Modal.PlayerStatusTone,
			true);

		// 三位同事头像 + 顶班/留守/开溜/离职状态
		for (const FShiftDaySummaryColleagueStatus& ColStatus : Modal.ColleagueStatuses)
		{
			const bool bIsLeft = Subsystem && Subsystem->GetColleagueState(ColStatus.ColleagueId).bIsLeaves;
			const FLinearColor Tint = bIsLeft
				? GraySpriteTint
				: (ColStatus.bHighlighted ? FLinearColor::White : IdleColleagueTint);
			UTexture2D* FrameTex = (ColStatus.bHighlighted && ColStatus.Tone == EShiftSummaryTone::Positive)
				? PortraitBoss
				: PortraitNormal;

			AppendSummaryPortrait(
				GetColleagueSprite(ColStatus.ColleagueId),
				FrameTex,
				ShiftPixelStyle::SlotDarkBg(),
				Tint,
				ShiftPixelWidgetUtils::GetColleagueFallbackShortName(ColStatus.ColleagueId),
				ColStatus.BadgeText.ToString(),
				ColStatus.Tone,
				ColStatus.bHighlighted);
		}
		break;
	}

	default:
		break;
	}

	Box_ModalSprites->SetVisibility(Box_ModalSprites->GetChildrenCount() > 0
		? ESlateVisibility::SelfHitTestInvisible
		: ESlateVisibility::Collapsed);
}
