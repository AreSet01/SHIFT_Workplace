#include "UI/ShiftTutorialOverlayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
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
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"

namespace ShiftTutorialOverlayInternal
{
	struct FRect2D
	{
		double MinX = 0.0;
		double MinY = 0.0;
		double MaxX = 0.0;
		double MaxY = 0.0;

		bool IsValid() const { return (MaxX - MinX) > 2.0 && (MaxY - MinY) > 2.0; }
		double Width() const { return FMath::Max(0.0, MaxX - MinX); }
		double Height() const { return FMath::Max(0.0, MaxY - MinY); }
		FVector2D Center() const { return FVector2D((MinX + MaxX) * 0.5, (MinY + MaxY) * 0.5); }
	};

	static FRect2D ClampRectToViewport(const FVector2D& RawMin, const FVector2D& RawMax, const FVector2D& ViewSize)
	{
		FRect2D R;
		const double SnapW = FMath::RoundToDouble(FMath::Max(1.0, ViewSize.X));
		const double SnapH = FMath::RoundToDouble(FMath::Max(1.0, ViewSize.Y));
		R.MinX = FMath::Clamp(FMath::RoundToDouble(RawMin.X), 0.0, SnapW);
		R.MinY = FMath::Clamp(FMath::RoundToDouble(RawMin.Y), 0.0, SnapH);
		R.MaxX = FMath::Clamp(FMath::RoundToDouble(RawMax.X), 0.0, SnapW);
		R.MaxY = FMath::Clamp(FMath::RoundToDouble(RawMax.Y), 0.0, SnapH);
		return R;
	}

	static double ComputeIntersectionArea(const FRect2D& A, const FRect2D& B)
	{
		if (!A.IsValid() || !B.IsValid())
		{
			return 0.0;
		}
		const double OverlapX = FMath::Min(A.MaxX, B.MaxX) - FMath::Max(A.MinX, B.MinX);
		const double OverlapY = FMath::Min(A.MaxY, B.MaxY) - FMath::Max(A.MinY, B.MinY);
		return (OverlapX > 0.0 && OverlapY > 0.0) ? (OverlapX * OverlapY) : 0.0;
	}

	static void ApplyFlatBoxBrush(UBorder* Border, const FLinearColor& FillColor)
	{
		if (!Border) { return; }
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.TintColor = FSlateColor(FLinearColor::White);
		Border->SetBrush(Brush);
		Border->SetBrushColor(FillColor);
	}

	static void ApplyOutlinedBox(
		UBorder* Border,
		const FLinearColor& FillColor,
		const FLinearColor& OutlineColor,
		float OutlineWidth)
	{
		if (!Border) { return; }
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(FillColor);
		Brush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		Brush.OutlineSettings.Color = FSlateColor(OutlineColor);
		Brush.OutlineSettings.Width = OutlineWidth;
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.bUseBrushTransparency = (FillColor.A < 0.99f || OutlineColor.A < 0.99f);
		Border->SetBrush(Brush);
		Border->SetBrushColor(FLinearColor::White);
	}

	static void ApplyTransparentButtonStyle(UButton* Btn)
	{
		if (!Btn) { return; }
		FSlateBrush EmptyBrush;
		EmptyBrush.DrawAs = ESlateBrushDrawType::Box;
		EmptyBrush.TintColor = FSlateColor(FLinearColor::Transparent);
		FButtonStyle Style = Btn->GetStyle();
		Style.SetNormal(EmptyBrush);
		Style.SetHovered(EmptyBrush);
		Style.SetPressed(EmptyBrush);
		Style.SetDisabled(EmptyBrush);
		Style.SetNormalPadding(FMargin(0.0f));
		Style.SetPressedPadding(FMargin(0.0f));
		Btn->SetStyle(Style);
	}
}

TSharedRef<SWidget> UShiftTutorialOverlayWidget::RebuildWidget()
{
	EnsureWidgetTreeBuilt();
	return Super::RebuildWidget();
}

void UShiftTutorialOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTreeBuilt();
	ApplyStaticTheme();

	if (Btn_CognitiveContinue)
	{
		Btn_CognitiveContinue->OnClicked.AddUniqueDynamic(this, &UShiftTutorialOverlayWidget::OnCognitiveContinueClicked);
	}
	if (Btn_SkipTutorial)
	{
		Btn_SkipTutorial->OnClicked.AddUniqueDynamic(this, &UShiftTutorialOverlayWidget::OnSkipTutorialClicked);
	}
	if (Btn_DraftDismiss)
	{
		Btn_DraftDismiss->OnClicked.AddUniqueDynamic(this, &UShiftTutorialOverlayWidget::OnDraftTipDismissClicked);
	}
}

void UShiftTutorialOverlayWidget::NativeDestruct()
{
	if (Btn_CognitiveContinue)
	{
		Btn_CognitiveContinue->OnClicked.RemoveDynamic(this, &UShiftTutorialOverlayWidget::OnCognitiveContinueClicked);
	}
	if (Btn_SkipTutorial)
	{
		Btn_SkipTutorial->OnClicked.RemoveDynamic(this, &UShiftTutorialOverlayWidget::OnSkipTutorialClicked);
	}
	if (Btn_DraftDismiss)
	{
		Btn_DraftDismiss->OnClicked.RemoveDynamic(this, &UShiftTutorialOverlayWidget::OnDraftTipDismissClicked);
	}
	Super::NativeDestruct();
}

void UShiftTutorialOverlayWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	EnsureWidgetTreeBuilt();
	ApplyStaticTheme();
}

void UShiftTutorialOverlayWidget::HideOverlay()
{
	if (IsVisible())
	{
		SetVisibility(ESlateVisibility::Collapsed);
	}
	bCardPosInitialized = false;
	LastRenderedStep = EShiftTutorialStep::None;
}

void UShiftTutorialOverlayWidget::TriggerNudgeFeedback(const FText& NudgeText)
{
	const FString Clean = ShiftPixelWidgetUtils::SanitizePixelString(NudgeText.ToString());
	if (Clean.IsEmpty())
	{
		return;
	}
	ActiveNudgeString = Clean;
	NudgeRemainingTime = 3.4f;
	NudgeShakeRemaining = 0.32f;

	if (ThemeAsset)
	{
		ThemeAsset->PlaySoundSlot2D(this, ThemeAsset->SFX_Mismatch, 0.65f, 1.08f);
	}
}

void UShiftTutorialOverlayWidget::ClearNudgeFeedback()
{
	ActiveNudgeString.Reset();
	NudgeRemainingTime = 0.0f;
	NudgeShakeRemaining = 0.0f;
	if (Border_NudgeBanner)
	{
		Border_NudgeBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool UShiftTutorialOverlayWidget::IsPointerHoveringTutorialControls() const
{
	if (!IsVisible())
	{
		return false;
	}
	if (Border_MentorCard && Border_MentorCard->IsVisible() &&
		(Border_MentorCard->IsHovered() || (Btn_SkipTutorial && Btn_SkipTutorial->IsHovered())))
	{
		return true;
	}
	if (Border_DraftTipBanner && Border_DraftTipBanner->IsVisible() &&
		(Border_DraftTipBanner->IsHovered() || (Btn_DraftDismiss && Btn_DraftDismiss->IsHovered())))
	{
		return true;
	}
	return false;
}

void UShiftTutorialOverlayWidget::EnsureWidgetTreeBuilt()
{
	if (bTreeBuilt || !WidgetTree)
	{
		return;
	}
	bTreeBuilt = true;

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas_TutorialRoot"));
	WidgetTree->RootWidget = RootCanvas;

	// 1. 16 块扫描线挖洞暗幕池（ZOrder = 0，精确拼出 1~2 个亮窗，零重叠接缝）
	ScrimPanels.Reset(ScrimPoolCount);
	const FLinearColor ScrimCol(0.02f, 0.03f, 0.07f, 0.70f);
	for (int32 i = 0; i < ScrimPoolCount; ++i)
	{
		UBorder* Piece = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		if (!Piece) { continue; }
		ShiftTutorialOverlayInternal::ApplyFlatBoxBrush(Piece, ScrimCol);
		Piece->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* S = RootCanvas->AddChildToCanvas(Piece))
		{
			S->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			S->SetAlignment(FVector2D(0.0, 0.0));
			S->SetAutoSize(false);
			S->SetZOrder(0);
		}
		ScrimPanels.Add(Piece);
	}

	// 2. 认知拍全屏透明点击推进层（ZOrder = 1，位于暗幕之上、指引卡跳过键之下）
	Btn_CognitiveContinue = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_TutorialCognitiveContinue"));
	if (Btn_CognitiveContinue)
	{
		ShiftTutorialOverlayInternal::ApplyTransparentButtonStyle(Btn_CognitiveContinue);
		Btn_CognitiveContinue->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* S = RootCanvas->AddChildToCanvas(Btn_CognitiveContinue))
		{
			S->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			S->SetOffsets(FMargin(0.0f));
			S->SetZOrder(1);
		}
	}

	// 3. 主/辅亮窗呼吸像素框 + 跳动像素箭头（ZOrder = 2~3，全程 HitTestInvisible 绝不拦截交互）
	Border_SecondaryHighlight = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TutorialSecondaryFrame"));
	if (Border_SecondaryHighlight)
	{
		Border_SecondaryHighlight->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* S = RootCanvas->AddChildToCanvas(Border_SecondaryHighlight))
		{
			S->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			S->SetAlignment(FVector2D(0.0, 0.0));
			S->SetAutoSize(false);
			S->SetZOrder(2);
		}
	}

	Border_PrimaryHighlight = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TutorialPrimaryFrame"));
	if (Border_PrimaryHighlight)
	{
		Border_PrimaryHighlight->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* S = RootCanvas->AddChildToCanvas(Border_PrimaryHighlight))
		{
			S->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			S->SetAlignment(FVector2D(0.0, 0.0));
			S->SetAutoSize(false);
			S->SetZOrder(3);
		}
	}

	Img_FocusArrow = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_TutorialFocusArrow"));
	if (Img_FocusArrow)
	{
		Img_FocusArrow->SetVisibility(ESlateVisibility::Collapsed);
		Img_FocusArrow->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		if (UCanvasPanelSlot* S = RootCanvas->AddChildToCanvas(Img_FocusArrow))
		{
			S->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			S->SetAlignment(FVector2D(0.5, 0.5));
			S->SetAutoSize(true);
			S->SetZOrder(4);
		}
	}

	// 4. HR 姐姐入职培新指引卡（ZOrder = 10）
	Border_MentorCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TutorialMentorCard"));
	USizeBox* CardWidthBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	UHorizontalBox* CardHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Border_HRAvatarFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TutorialHRAvatarFrame"));
	USizeBox* AvatarSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Img_HRAvatar = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_TutorialHRAvatar"));
	UVerticalBox* RightCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UHorizontalBox* TopMetaRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Border_StepPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TutorialStepPill"));
	Txt_StepPill = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialStepPill"));
	Txt_HRRole = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialHRRole"));
	USpacer* HeaderSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
	Btn_SkipTutorial = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_TutorialSkip"));
	Txt_SkipTutorial = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialSkip"));
	Txt_Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialTitle"));
	Txt_Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialBody"));
	Border_NudgeBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TutorialNudge"));
	Txt_NudgeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialNudge"));
	Border_ActionHint = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TutorialActionHint"));
	Txt_ActionHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialActionHint"));

	if (Border_MentorCard && CardWidthBox && CardHBox && Border_HRAvatarFrame && AvatarSizeBox && Img_HRAvatar &&
		RightCol && TopMetaRow && Border_StepPill && Txt_StepPill && Txt_HRRole && HeaderSpacer &&
		Btn_SkipTutorial && Txt_SkipTutorial && Txt_Title && Txt_Body &&
		Border_NudgeBanner && Txt_NudgeText && Border_ActionHint && Txt_ActionHint)
	{
		AvatarSizeBox->SetWidthOverride(76.0f);
		AvatarSizeBox->SetHeightOverride(76.0f);
		AvatarSizeBox->SetContent(Img_HRAvatar);
		Border_HRAvatarFrame->SetPadding(FMargin(5.0f));
		Border_HRAvatarFrame->SetContent(AvatarSizeBox);
		if (UHorizontalBoxSlot* S = CardHBox->AddChildToHorizontalBox(Border_HRAvatarFrame))
		{
			S->SetVerticalAlignment(VAlign_Top);
			S->SetPadding(FMargin(0.0f, 2.0f, 14.0f, 0.0f));
		}

		// 顶部元信息行：进度胶囊 + HR称谓 + 跳过培新按钮
		Border_StepPill->SetContent(Txt_StepPill);
		if (UHorizontalBoxSlot* S = TopMetaRow->AddChildToHorizontalBox(Border_StepPill))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		}
		Txt_HRRole->SetText(FText::FromString(ShiftLoc::Pick(TEXT("HR Brenda - Trainer"), TEXT("HR姐姐 · 培新官"))));
		if (UHorizontalBoxSlot* S = TopMetaRow->AddChildToHorizontalBox(Txt_HRRole))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}
		if (UHorizontalBoxSlot* S = TopMetaRow->AddChildToHorizontalBox(HeaderSpacer))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		Txt_SkipTutorial->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SKIP"), TEXT("跳过培新"))));
		Txt_SkipTutorial->SetJustification(ETextJustify::Center);
		Btn_SkipTutorial->SetContent(Txt_SkipTutorial);
		if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_SkipTutorial->GetContentSlot()))
		{
			BSlot->SetHorizontalAlignment(HAlign_Center);
			BSlot->SetVerticalAlignment(VAlign_Center);
			BSlot->SetPadding(FMargin(0.0f));
		}
		if (UHorizontalBoxSlot* S = TopMetaRow->AddChildToHorizontalBox(Btn_SkipTutorial))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(TopMetaRow))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		}

		Txt_Title->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(Txt_Title))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		}

		Txt_Body->SetAutoWrapText(true);
		Txt_Body->SetLineHeightPercentage(1.30f);
		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(Txt_Body))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
		}

		// 跑偏拦截吐槽条（常态 Collapsed）
		Txt_NudgeText->SetAutoWrapText(true);
		Txt_NudgeText->SetLineHeightPercentage(1.24f);
		Border_NudgeBanner->SetContent(Txt_NudgeText);
		Border_NudgeBanner->SetPadding(FMargin(10.0f, 6.0f, 10.0f, 6.0f));
		Border_NudgeBanner->SetVisibility(ESlateVisibility::Collapsed);
		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(Border_NudgeBanner))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		}

		// 底部醒目行动指令条
		Txt_ActionHint->SetAutoWrapText(true);
		Txt_ActionHint->SetJustification(ETextJustify::Center);
		Border_ActionHint->SetContent(Txt_ActionHint);
		Border_ActionHint->SetPadding(FMargin(12.0f, 6.0f, 12.0f, 6.0f));
		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(Border_ActionHint))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
		}

		if (UHorizontalBoxSlot* S = CardHBox->AddChildToHorizontalBox(RightCol))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetVerticalAlignment(VAlign_Center);
		}

		CardWidthBox->SetWidthOverride(448.0f);
		CardWidthBox->SetContent(CardHBox);
		Border_MentorCard->SetContent(CardWidthBox);
		Border_MentorCard->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Border_MentorCard->SetVisibility(ESlateVisibility::Collapsed);

		if (UCanvasPanelSlot* S = RootCanvas->AddChildToCanvas(Border_MentorCard))
		{
			S->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			S->SetAlignment(FVector2D(0.0, 0.0));
			S->SetAutoSize(true);
			S->SetZOrder(10);
		}
	}

	// 5. 周一首次 DailyDraft 顶部无压暗非阻塞轻提示横幅（ZOrder = 10）
	Border_DraftTipBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TutorialDraftTip"));
	UHorizontalBox* DraftHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	USizeBox* DraftAvatarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Img_DraftHRAvatar = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_TutorialDraftHR"));
	UVerticalBox* DraftTextCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Txt_DraftTipTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialDraftTitle"));
	Txt_DraftTipBody = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialDraftBody"));
	Btn_DraftDismiss = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_TutorialDraftDismiss"));
	Txt_DraftDismiss = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TutorialDraftDismiss"));

	if (Border_DraftTipBanner && DraftHBox && DraftAvatarSize && Img_DraftHRAvatar &&
		DraftTextCol && Txt_DraftTipTitle && Txt_DraftTipBody && Btn_DraftDismiss && Txt_DraftDismiss)
	{
		DraftAvatarSize->SetWidthOverride(44.0f);
		DraftAvatarSize->SetHeightOverride(44.0f);
		DraftAvatarSize->SetContent(Img_DraftHRAvatar);
		if (UHorizontalBoxSlot* S = DraftHBox->AddChildToHorizontalBox(DraftAvatarSize))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
		}

		Txt_DraftTipTitle->SetText(FText::FromString(ShiftLoc::Pick(TEXT("HR Brenda - Perk Tips"), TEXT("HR姐姐 · 下班锦囊小贴士"))));
		if (UVerticalBoxSlot* S = DraftTextCol->AddChildToVerticalBox(Txt_DraftTipTitle))
		{
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));
		}
		Txt_DraftTipBody->SetText(FText::FromString(ShiftLoc::Pick(
			TEXT("The 2 cards on the left are week-long [PASSIVES]; the 1 on the right is an [INSTANT] boost. Pick 1 to graduate!"),
			TEXT("左边 2 张是全周生效的【常驻被动】，右边 1 张是【一次性补给】；任选一张即结业！"))));
		Txt_DraftTipBody->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = DraftTextCol->AddChildToVerticalBox(Txt_DraftTipBody))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
		}
		if (UHorizontalBoxSlot* S = DraftHBox->AddChildToHorizontalBox(DraftTextCol))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
		}

		Txt_DraftDismiss->SetText(FText::FromString(ShiftLoc::Pick(TEXT("GOT IT"), TEXT("知道了"))));
		Txt_DraftDismiss->SetJustification(ETextJustify::Center);
		Btn_DraftDismiss->SetContent(Txt_DraftDismiss);
		if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_DraftDismiss->GetContentSlot()))
		{
			BSlot->SetHorizontalAlignment(HAlign_Center);
			BSlot->SetVerticalAlignment(VAlign_Center);
			BSlot->SetPadding(FMargin(0.0f));
		}
		if (UHorizontalBoxSlot* S = DraftHBox->AddChildToHorizontalBox(Btn_DraftDismiss))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		USizeBox* DraftBannerSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (DraftBannerSize)
		{
			DraftBannerSize->SetMaxDesiredWidth(840.0f);
			DraftBannerSize->SetContent(DraftHBox);
			Border_DraftTipBanner->SetContent(DraftBannerSize);
		}
		else
		{
			Border_DraftTipBanner->SetContent(DraftHBox);
		}
		Border_DraftTipBanner->SetVisibility(ESlateVisibility::Collapsed);

		if (UCanvasPanelSlot* S = RootCanvas->AddChildToCanvas(Border_DraftTipBanner))
		{
			S->SetAnchors(FAnchors(0.5f, 0.0f, 0.5f, 0.0f));
			S->SetAlignment(FVector2D(0.5, 0.0));
			S->SetAutoSize(true);
			S->SetPosition(FVector2D(0.0, 14.0));
			S->SetZOrder(10);
		}
	}

	SetVisibility(ESlateVisibility::Collapsed);
}

void UShiftTutorialOverlayWidget::ApplyStaticTheme()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	if (Txt_HRRole)
	{
		Txt_HRRole->SetText(FText::FromString(ShiftLoc::Pick(TEXT("HR Brenda - Trainer"), TEXT("HR姐姐 · 培新官"))));
	}
	if (Txt_SkipTutorial)
	{
		Txt_SkipTutorial->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SKIP"), TEXT("跳过培新"))));
	}
	if (Txt_DraftTipTitle)
	{
		Txt_DraftTipTitle->SetText(FText::FromString(ShiftLoc::Pick(TEXT("HR Brenda - Perk Tips"), TEXT("HR姐姐 · 下班锦囊小贴士"))));
	}
	if (Txt_DraftTipBody)
	{
		Txt_DraftTipBody->SetText(FText::FromString(ShiftLoc::Pick(
			TEXT("The 2 cards on the left are week-long [PASSIVES]; the 1 on the right is an [INSTANT] boost. Pick 1 to graduate!"),
			TEXT("左边 2 张是全周生效的【常驻被动】，右边 1 张是【一次性补给】；任选一张即结业！"))));
	}
	if (Txt_DraftDismiss)
	{
		Txt_DraftDismiss->SetText(FText::FromString(ShiftLoc::Pick(TEXT("GOT IT"), TEXT("知道了"))));
	}

	if (Img_FocusArrow)
	{
		ShiftPixelWidgetUtils::ApplyCrispImage(
			Img_FocusArrow,
			ThemeAsset ? ThemeAsset->Icon_CursorDown.Get() : nullptr,
			FVector2D(28.0f, 28.0f));
	}

	if (Txt_StepPill)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_StepPill, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		Txt_StepPill->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
	}
	if (Txt_HRRole)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_HRRole, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		Txt_HRRole->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::SlateLight()));
	}
	if (Btn_SkipTutorial)
	{
		UTexture2D* SkipTex = ThemeAsset ? ThemeAsset->UI_BadgeNormal.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_SkipTutorial, SkipTex, ShiftSliceMargins::Badge,
			ShiftPixelStyle::PanelMid(), ShiftPixelStyle::PanelLight(), ShiftPixelStyle::BgDark(), 1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_SkipTutorial, FMargin(10.0f, 4.0f, 10.0f, 5.0f), 1.0f);
	}
	if (Txt_SkipTutorial)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SkipTutorial, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		Txt_SkipTutorial->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
	}
	if (Txt_Title)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Title, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
	}
	if (Txt_Body)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Body, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		Txt_Body->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
	}
	if (Border_NudgeBanner)
	{
		ShiftTutorialOverlayInternal::ApplyOutlinedBox(
			Border_NudgeBanner,
			ShiftPixelStyle::FromHex(TEXT("#6E1022")),
			ShiftPixelStyle::BrassGold(),
			2.0f);
	}
	if (Txt_NudgeText)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_NudgeText, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		Txt_NudgeText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
	}
	if (Txt_ActionHint)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ActionHint, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	}

	// DailyDraft 顶部轻提示横幅样式
	if (Border_DraftTipBanner)
	{
		ShiftTutorialOverlayInternal::ApplyOutlinedBox(
			Border_DraftTipBanner,
			FLinearColor(0.07f, 0.10f, 0.19f, 0.94f),
			ShiftPixelStyle::BrassGold(),
			2.5f);
		Border_DraftTipBanner->SetPadding(FMargin(16.0f, 10.0f, 16.0f, 10.0f));
	}
	if (Img_DraftHRAvatar)
	{
		ShiftPixelWidgetUtils::ApplyCrispImage(
			Img_DraftHRAvatar,
			ThemeAsset ? ThemeAsset->Spr_HR.Get() : nullptr,
			FVector2D(44.0f, 44.0f));
	}
	if (Txt_DraftTipTitle)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DraftTipTitle, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		Txt_DraftTipTitle->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
	}
	if (Txt_DraftTipBody)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DraftTipBody, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		Txt_DraftTipBody->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
	}
	if (Btn_DraftDismiss)
	{
		UTexture2D* DismissTex = ThemeAsset ? ThemeAsset->UI_BtnConfirm.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_DraftDismiss, DismissTex, ShiftSliceMargins::ConfirmBtn,
			ShiftPixelStyle::BrassGold(), ShiftPixelStyle::BrassHighlight(), ShiftPixelStyle::BrassDark(), 1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_DraftDismiss, FMargin(14.0f, 6.0f, 14.0f, 9.0f), 1.0f);
	}
	if (Txt_DraftDismiss)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DraftDismiss, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D::ZeroVector);
		Txt_DraftDismiss->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}
}

void UShiftTutorialOverlayWidget::SyncSpotlightLayout(const FShiftTutorialSpotlightLayout& InLayout, float InDeltaTime)
{
	EnsureWidgetTreeBuilt();

	if (!InLayout.bShowSpotlight && !InLayout.bShowDailyDraftBanner)
	{
		HideOverlay();
		return;
	}

	PulseClock += InDeltaTime;
	if (NudgeRemainingTime > 0.0f)
	{
		NudgeRemainingTime = FMath::Max(0.0f, NudgeRemainingTime - InDeltaTime);
		if (NudgeRemainingTime <= 0.0f)
		{
			ActiveNudgeString.Reset();
		}
	}
	if (NudgeShakeRemaining > 0.0f)
	{
		NudgeShakeRemaining = FMath::Max(0.0f, NudgeShakeRemaining - InDeltaTime);
	}

	if (InLayout.Step != LastRenderedStep)
	{
		if (LastRenderedStep != EShiftTutorialStep::None)
		{
			ClearNudgeFeedback();
		}
		LastRenderedStep = InLayout.Step;
	}

	// 1. 仅展示顶部无压暗轻提示横幅（DailyDraft 锦囊提示 或 首次触发「软柿子惯性」提醒）
	if (!InLayout.bShowSpotlight && InLayout.bShowDailyDraftBanner)
	{
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		for (UBorder* Piece : ScrimPanels)
		{
			if (Piece) { Piece->SetVisibility(ESlateVisibility::Collapsed); }
		}
		if (Btn_CognitiveContinue)     { Btn_CognitiveContinue->SetVisibility(ESlateVisibility::Collapsed); }
		if (Border_PrimaryHighlight)   { Border_PrimaryHighlight->SetVisibility(ESlateVisibility::Collapsed); }
		if (Border_SecondaryHighlight) { Border_SecondaryHighlight->SetVisibility(ESlateVisibility::Collapsed); }
		if (Img_FocusArrow)            { Img_FocusArrow->SetVisibility(ESlateVisibility::Collapsed); }
		if (Border_MentorCard)         { Border_MentorCard->SetVisibility(ESlateVisibility::Collapsed); }
		UpdateDraftTipBanner(InLayout);
		const bool bDraftButtonsActive = Border_DraftTipBanner && Border_DraftTipBanner->IsVisible();
		ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_DraftDismiss, bDraftButtonsActive, 0.94f);
		return;
	}

	// 2. 聚光灯模式（拖拽手牌期间整层置 HitTestInvisible，确保 Drag & Drop 零拦截）
	if (Border_DraftTipBanner)
	{
		Border_DraftTipBanner->SetVisibility(ESlateVisibility::Collapsed);
	}

	const bool bPassThrough = InLayout.bPassThroughAllInput || InLayout.bIsDraggingCardNow;
	// 仅在拖拽手牌期间将整层设为 HitTestInvisible；其余放行步（如 P3 自由二段）仅暗幕放行，保留 [跳过培新] 按钮可点
	SetVisibility(InLayout.bIsDraggingCardNow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::SelfHitTestInvisible);

	const ESlateVisibility ScrimVis = (InLayout.bIsCognitiveBeat || bPassThrough)
		? ESlateVisibility::HitTestInvisible
		: ESlateVisibility::Visible;

	RebuildScrimCutouts(
		InLayout.ViewportSize,
		InLayout.bHasPrimaryHole,
		InLayout.PrimaryMin,
		InLayout.PrimaryMax,
		InLayout.bHasSecondaryHole,
		InLayout.SecondaryMin,
		InLayout.SecondaryMax,
		ScrimVis);

	if (Btn_CognitiveContinue)
	{
		Btn_CognitiveContinue->SetVisibility(
			(InLayout.bIsCognitiveBeat && !bPassThrough) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	UpdateHighlightFrames(InLayout);
	UpdateMentorCardStyleAndCopy(InLayout);
	UpdateMentorCardPlacement(InLayout, InDeltaTime);

	const bool bMentorButtonsActive = Border_MentorCard && Border_MentorCard->IsVisible();
	const bool bDraftButtonsActive = Border_DraftTipBanner && Border_DraftTipBanner->IsVisible();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_SkipTutorial, bMentorButtonsActive, 0.94f);
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_DraftDismiss, bDraftButtonsActive, 0.94f);
}

void UShiftTutorialOverlayWidget::RebuildScrimCutouts(
	const FVector2D& ViewportSize,
	bool bHasPrimary,
	const FVector2D& PrimaryMin,
	const FVector2D& PrimaryMax,
	bool bHasSecondary,
	const FVector2D& SecondaryMin,
	const FVector2D& SecondaryMax,
	ESlateVisibility ScrimVisibility)
{
	using namespace ShiftTutorialOverlayInternal;

	const double ViewW = FMath::RoundToDouble(FMath::Max(1.0, ViewportSize.X));
	const double ViewH = FMath::RoundToDouble(FMath::Max(1.0, ViewportSize.Y));

	TArray<FRect2D, TInlineAllocator<2>> Holes;
	if (bHasPrimary)
	{
		const FRect2D R = ClampRectToViewport(PrimaryMin, PrimaryMax, ViewportSize);
		if (R.IsValid()) { Holes.Add(R); }
	}
	if (bHasSecondary)
	{
		const FRect2D R = ClampRectToViewport(SecondaryMin, SecondaryMax, ViewportSize);
		if (R.IsValid()) { Holes.Add(R); }
	}

	// 扫描线收集所有唯一整像素 Y 分割线并排序
	TArray<double, TInlineAllocator<6>> YBreaks;
	YBreaks.Add(0.0);
	YBreaks.Add(ViewH);
	for (const FRect2D& H : Holes)
	{
		YBreaks.Add(H.MinY);
		YBreaks.Add(H.MaxY);
	}
	YBreaks.Sort();

	TArray<double, TInlineAllocator<6>> UniqueY;
	for (double Y : YBreaks)
	{
		if (UniqueY.IsEmpty() || (Y - UniqueY.Last()) >= 1.0)
		{
			UniqueY.Add(Y);
		}
	}

	int32 UsedIdx = 0;
	auto EmitScrimRect = [this, &UsedIdx, ScrimVisibility](double X0, double Y0, double X1, double Y1)
	{
		// 所有边界点均已对齐同一整像素网格：严禁额外 +1px，避免半透明暗幕重叠产生横竖深色接缝线！
		const double W = X1 - X0;
		const double H = Y1 - Y0;
		if (W < 0.5 || H < 0.5 || UsedIdx >= ScrimPanels.Num())
		{
			return;
		}
		UBorder* Piece = ScrimPanels[UsedIdx++];
		if (!Piece) { return; }
		if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Piece->Slot))
		{
			S->SetPosition(FVector2D(X0, Y0));
			S->SetSize(FVector2D(W, H));
		}
		Piece->SetVisibility(ScrimVisibility);
	};

	for (int32 BandIdx = 0; BandIdx + 1 < UniqueY.Num(); ++BandIdx)
	{
		const double BandTop = UniqueY[BandIdx];
		const double BandBot = UniqueY[BandIdx + 1];
		const double BandMid = (BandTop + BandBot) * 0.5;

		TArray<TPair<double, double>, TInlineAllocator<2>> CoveredX;
		for (const FRect2D& H : Holes)
		{
			if (BandMid > H.MinY && BandMid < H.MaxY)
			{
				CoveredX.Add(TPair<double, double>(H.MinX, H.MaxX));
			}
		}

		if (CoveredX.IsEmpty())
		{
			EmitScrimRect(0.0, BandTop, ViewW, BandBot);
			continue;
		}

		CoveredX.Sort([](const TPair<double, double>& A, const TPair<double, double>& B)
		{
			return A.Key < B.Key;
		});

		double CursorX = 0.0;
		for (const TPair<double, double>& Seg : CoveredX)
		{
			if (Seg.Key > CursorX)
			{
				EmitScrimRect(CursorX, BandTop, Seg.Key, BandBot);
			}
			CursorX = FMath::Max(CursorX, Seg.Value);
		}
		if (CursorX < ViewW)
		{
			EmitScrimRect(CursorX, BandTop, ViewW, BandBot);
		}
	}

	for (int32 i = UsedIdx; i < ScrimPanels.Num(); ++i)
	{
		if (ScrimPanels[i])
		{
			ScrimPanels[i]->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UShiftTutorialOverlayWidget::UpdateHighlightFrames(const FShiftTutorialSpotlightLayout& Layout)
{
	using namespace ShiftTutorialOverlayInternal;

	const float Pulse01 = 0.5f + 0.5f * FMath::Sin(PulseClock * 5.2f);
	const bool bAngryAccent = Layout.bUseAngryHR || (NudgeRemainingTime > 0.0f);

	// 1. 主亮窗脉冲描边 + 跳动像素箭头
	const FRect2D PrimaryRect = Layout.bHasPrimaryHole
		? ClampRectToViewport(Layout.PrimaryMin, Layout.PrimaryMax, Layout.ViewportSize)
		: FRect2D();

	if (Border_PrimaryHighlight)
	{
		if (PrimaryRect.IsValid())
		{
			const FLinearColor BorderCol = bAngryAccent
				? FMath::Lerp(ShiftPixelStyle::Red(), ShiftPixelStyle::BrassHighlight(), Pulse01 * 0.55f)
				: FMath::Lerp(ShiftPixelStyle::BrassGold(), ShiftPixelStyle::BrassHighlight(), Pulse01);
			ApplyOutlinedBox(Border_PrimaryHighlight, FLinearColor::Transparent, BorderCol, 3.0f + Pulse01 * 1.5f);
			if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Border_PrimaryHighlight->Slot))
			{
				S->SetPosition(FVector2D(PrimaryRect.MinX - 2.0, PrimaryRect.MinY - 2.0));
				S->SetSize(FVector2D(PrimaryRect.Width() + 4.0, PrimaryRect.Height() + 4.0));
			}
			Border_PrimaryHighlight->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Border_PrimaryHighlight->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Img_FocusArrow)
	{
		if (Layout.bShowFocusArrow && PrimaryRect.IsValid() && ThemeAsset && ThemeAsset->Icon_CursorDown)
		{
			const double BobOffset = static_cast<double>(FMath::Sin(PulseClock * 6.8f) * 5.0f);
			const bool bPlaceAbove = (PrimaryRect.MinY >= 46.0);
			const double ArrowX = FMath::Clamp(PrimaryRect.Center().X, 24.0, FMath::Max(24.0, Layout.ViewportSize.X - 24.0));
			const double ArrowY = bPlaceAbove
				? (PrimaryRect.MinY - 22.0 + BobOffset)
				: (PrimaryRect.MaxY + 22.0 - BobOffset);

			if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Img_FocusArrow->Slot))
			{
				S->SetPosition(FVector2D(FMath::RoundToDouble(ArrowX), FMath::RoundToDouble(ArrowY)));
			}
			Img_FocusArrow->SetRenderTransformAngle(bPlaceAbove ? 0.0f : 180.0f);
			Img_FocusArrow->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_FocusArrow->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 2. 辅助阅读亮窗细边框（如电脑职聊 / 在座气泡 / 负面怨念栏）
	const FRect2D SecondaryRect = Layout.bHasSecondaryHole
		? ClampRectToViewport(Layout.SecondaryMin, Layout.SecondaryMax, Layout.ViewportSize)
		: FRect2D();

	if (Border_SecondaryHighlight)
	{
		if (SecondaryRect.IsValid())
		{
			const FLinearColor SubCol = ShiftPixelStyle::SkyLight();
			ApplyOutlinedBox(
				Border_SecondaryHighlight,
				FLinearColor::Transparent,
				FLinearColor(SubCol.R, SubCol.G, SubCol.B, 0.78f),
				2.0f);
			if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Border_SecondaryHighlight->Slot))
			{
				S->SetPosition(FVector2D(SecondaryRect.MinX - 1.0, SecondaryRect.MinY - 1.0));
				S->SetSize(FVector2D(SecondaryRect.Width() + 2.0, SecondaryRect.Height() + 2.0));
			}
			Border_SecondaryHighlight->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Border_SecondaryHighlight->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UShiftTutorialOverlayWidget::UpdateMentorCardStyleAndCopy(const FShiftTutorialSpotlightLayout& Layout)
{
	if (!Border_MentorCard)
	{
		return;
	}

	const bool bShowNudge = (NudgeRemainingTime > 0.0f) && !ActiveNudgeString.IsEmpty();
	const bool bEffectiveAngry = Layout.bUseAngryHR || bShowNudge;
	const bool bPassThrough = Layout.bIsDraggingCardNow;

	// 外框与头像框随 HR 笑脸 / 破防脸即时联动
	UTexture2D* FrameTex = ThemeAsset
		? ((bEffectiveAngry && ThemeAsset->UI_DialogFrame_Dark) ? ThemeAsset->UI_DialogFrame_Dark.Get() : ThemeAsset->UI_DialogFrame.Get())
		: nullptr;
	ShiftPixelWidgetUtils::ApplyNineSliceBorder(
		Border_MentorCard,
		FrameTex,
		ShiftSliceMargins::DialogFrame,
		bEffectiveAngry ? ShiftPixelStyle::PlumDeep() : ShiftPixelStyle::PanelBg());
	Border_MentorCard->SetPadding(FMargin(20.0f, 16.0f, 20.0f, 18.0f));
	Border_MentorCard->SetRenderOpacity(bPassThrough ? 0.36f : 1.0f);
	Border_MentorCard->SetVisibility(bPassThrough ? ESlateVisibility::HitTestInvisible : ESlateVisibility::SelfHitTestInvisible);

	if (Border_HRAvatarFrame)
	{
		UTexture2D* PortraitTex = ThemeAsset
			? (bEffectiveAngry ? ThemeAsset->UI_PortraitBox_Dark.Get() : ThemeAsset->UI_PortraitBox_Normal.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_HRAvatarFrame,
			PortraitTex,
			ShiftSliceMargins::PortraitBox,
			bEffectiveAngry ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::SlotDarkBg());
	}
	if (Img_HRAvatar)
	{
		UTexture2D* HRTex = ThemeAsset
			? ((bEffectiveAngry && ThemeAsset->Spr_HR_Angry) ? ThemeAsset->Spr_HR_Angry.Get() : ThemeAsset->Spr_HR.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyCrispImage(Img_HRAvatar, HRTex, FVector2D(76.0f, 76.0f));
	}

	if (Border_StepPill)
	{
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_StepPill,
			ThemeAsset.Get(),
			bEffectiveAngry ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::OceanBlue(),
			FMargin(8.0f, 2.0f, 8.0f, 3.0f));
	}
	if (Txt_StepPill)
	{
		Txt_StepPill->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Layout.StepPillText)));
	}
	if (Txt_Title)
	{
		Txt_Title->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Layout.TitleText)));
		Txt_Title->SetColorAndOpacity(FSlateColor(
			bEffectiveAngry ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::SkyLight()));
	}
	if (Txt_Body)
	{
		Txt_Body->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(Layout.BodyText)));
	}

	if (Border_NudgeBanner && Txt_NudgeText)
	{
		if (bShowNudge)
		{
			Txt_NudgeText->SetText(FText::FromString(FString::Printf(TEXT("[!] %s"), *ActiveNudgeString)));
			Border_NudgeBanner->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Border_NudgeBanner->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Border_ActionHint && Txt_ActionHint)
	{
		const FString CleanHint = ShiftPixelWidgetUtils::SanitizePixelString(Layout.ActionHintText);
		if (CleanHint.IsEmpty())
		{
			Border_ActionHint->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			const FLinearColor HintBg = Layout.bIsCognitiveBeat
				? ShiftPixelStyle::FromHex(TEXT("#1F3524"))
				: (bEffectiveAngry ? ShiftPixelStyle::FromHex(TEXT("#4A1024")) : ShiftPixelStyle::FromHex(TEXT("#14223B")));
			const FLinearColor HintEdge = Layout.bIsCognitiveBeat
				? ShiftPixelStyle::Lime()
				: (bEffectiveAngry ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::SkyLight());
			ShiftTutorialOverlayInternal::ApplyOutlinedBox(Border_ActionHint, HintBg, HintEdge, 1.5f);

			Txt_ActionHint->SetText(FText::FromString(CleanHint));
			Txt_ActionHint->SetColorAndOpacity(FSlateColor(
				Layout.bIsCognitiveBeat ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassHighlight()));

			if (Layout.bIsCognitiveBeat)
			{
				const float HintPulse = 0.72f + 0.28f * FMath::Sin(PulseClock * 4.5f);
				Border_ActionHint->SetRenderOpacity(HintPulse);
			}
			else
			{
				Border_ActionHint->SetRenderOpacity(1.0f);
			}
			Border_ActionHint->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	bLastRenderedAngry = bEffectiveAngry;
}

void UShiftTutorialOverlayWidget::UpdateMentorCardPlacement(const FShiftTutorialSpotlightLayout& Layout, float InDeltaTime)
{
	using namespace ShiftTutorialOverlayInternal;

	if (!Border_MentorCard)
	{
		return;
	}

	// 先执行预布局，确保多行折行正文与吐槽条的真实高度准确无误，杜绝底部裁切
	Border_MentorCard->ForceLayoutPrepass();
	const FVector2D DesiredSize = Border_MentorCard->GetDesiredSize();
	const FVector2D CachedSize = Border_MentorCard->GetCachedGeometry().GetLocalSize();
	FVector2D CardSize(
		FMath::Max(DesiredSize.X, CachedSize.X),
		FMath::Max(DesiredSize.Y, CachedSize.Y));
	if (CardSize.X < 180.0) { CardSize.X = 488.0; }
	if (CardSize.Y < 100.0) { CardSize.Y = 224.0; }

	const double ViewW = FMath::Max(640.0, Layout.ViewportSize.X);
	const double ViewH = FMath::Max(480.0, Layout.ViewportSize.Y);
	constexpr double SafePadX = 24.0;
	constexpr double SafePadTop = 64.0; // 避开右上角「菜单 [P]」按钮与左上状态栏
	constexpr double SafePadBot = 28.0;
	const double MaxX = FMath::Max(SafePadX, ViewW - CardSize.X - SafePadX);
	const double MaxY = FMath::Max(SafePadTop, ViewH - CardSize.Y - SafePadBot);
	const double HandAvoidLimitY = (Layout.PreferredCardMaxBottomY > 120.0)
		? Layout.PreferredCardMaxBottomY
		: (ViewH - SafePadBot);

	const FRect2D PrimaryRect = Layout.bHasPrimaryHole
		? ClampRectToViewport(Layout.PrimaryMin, Layout.PrimaryMax, Layout.ViewportSize)
		: FRect2D();
	const FRect2D SecondaryRect = Layout.bHasSecondaryHole
		? ClampRectToViewport(Layout.SecondaryMin, Layout.SecondaryMax, Layout.ViewportSize)
		: FRect2D();

	// 候选锚点集中在中上舞台开阔区（右上 / 左上 / 右中 / 左中 / 顶中 / 中央偏下），绝不塞进底部手牌槽里被裁切
	TArray<FVector2D, TInlineAllocator<8>> Candidates;
	const double MidBandY = FMath::Clamp(HandAvoidLimitY - CardSize.Y - 14.0, SafePadTop, MaxY);
	Candidates.Add(FVector2D(ViewW - CardSize.X - SafePadX, SafePadTop + 8.0));                  // 0: 右上开阔区
	Candidates.Add(FVector2D(SafePadX, SafePadTop + 8.0));                                       // 1: 左上开阔区
	Candidates.Add(FVector2D(ViewW - CardSize.X - SafePadX, MidBandY));                          // 2: 右中（手牌上方）
	Candidates.Add(FVector2D(SafePadX, MidBandY));                                               // 3: 左中（手牌上方）
	Candidates.Add(FVector2D(ViewW * 0.5 - CardSize.X * 0.5, 22.0));                             // 4: 顶中
	Candidates.Add(FVector2D(ViewW * 0.5 - CardSize.X * 0.5, MidBandY));                         // 5: 中央（手牌上方）
	if (PrimaryRect.IsValid())
	{
		Candidates.Add(FVector2D(PrimaryRect.Center().X - CardSize.X * 0.5, PrimaryRect.MinY - CardSize.Y - 42.0)); // 6: 主亮窗正上
		Candidates.Add(FVector2D(PrimaryRect.Center().X - CardSize.X * 0.5, PrimaryRect.MaxY + 34.0));              // 7: 主亮窗正下
	}

	auto ExpandWithMargin = [](const FRect2D& In, double M) -> FRect2D
	{
		if (!In.IsValid()) { return In; }
		return { In.MinX - M, In.MinY - M, In.MaxX + M, In.MaxY + M };
	};
	const FRect2D PrimaryAvoid = ExpandWithMargin(PrimaryRect, 20.0);
	const FRect2D SecondaryAvoid = ExpandWithMargin(SecondaryRect, 14.0);
	const FRect2D BottomHandAvoid{ 0.0, HandAvoidLimitY, ViewW, ViewH };
	const FVector2D FocusCenter = PrimaryRect.IsValid() ? PrimaryRect.Center() : FVector2D(ViewW * 0.5, ViewH * 0.45);

	FVector2D BestPos = Candidates[0];
	double BestScore = TNumericLimits<double>::Max();

	for (int32 i = 0; i < Candidates.Num(); ++i)
	{
		const double MinAllowedY = (i == 4) ? 18.0 : SafePadTop;
		const FVector2D Clamped(
			FMath::Clamp(Candidates[i].X, SafePadX, MaxX),
			FMath::Clamp(Candidates[i].Y, MinAllowedY, MaxY));
		const FRect2D CandRect{ Clamped.X, Clamped.Y, Clamped.X + CardSize.X, Clamped.Y + CardSize.Y };

		const double PrimaryOverlap = ComputeIntersectionArea(CandRect, PrimaryAvoid);
		const double SecondaryOverlap = ComputeIntersectionArea(CandRect, SecondaryAvoid);
		const double HandZoneOverlap = (Layout.PreferredCardMaxBottomY > 120.0)
			? ComputeIntersectionArea(CandRect, BottomHandAvoid)
			: 0.0;
		const double DistToFocus = FVector2D::Distance(CandRect.Center(), FocusCenter);

		// 强避让主/辅亮窗与底部手牌区；在所有零重叠候选中选离关注点最顺眼的一处
		const double Score =
			PrimaryOverlap * 120.0 +
			SecondaryOverlap * 80.0 +
			HandZoneOverlap * 45.0 +
			DistToFocus * 0.22 +
			static_cast<double>(i) * 10.0;
		if (Score < BestScore)
		{
			BestScore = Score;
			BestPos = Clamped;
		}
	}

	if (!bCardPosInitialized)
	{
		CurrentCardPos = BestPos;
		bCardPosInitialized = true;
	}
	else
	{
		CurrentCardPos = FMath::Vector2DInterpTo(CurrentCardPos, BestPos, InDeltaTime, 12.0f);
		// 即使在插值中途也严格钳在视口安全区内，确保零裁切
		CurrentCardPos.X = FMath::Clamp(CurrentCardPos.X, SafePadX, MaxX);
		CurrentCardPos.Y = FMath::Clamp(CurrentCardPos.Y, 18.0, MaxY);
	}

	double ShakeX = 0.0;
	if (NudgeShakeRemaining > 0.0f)
	{
		const float Decay = NudgeShakeRemaining / 0.32f;
		ShakeX = static_cast<double>(FMath::Sin(NudgeShakeRemaining * 55.0f) * 8.0f * Decay);
	}

	if (UCanvasPanelSlot* CardSlot = Cast<UCanvasPanelSlot>(Border_MentorCard->Slot))
	{
		CardSlot->SetPosition(FVector2D(FMath::RoundToDouble(CurrentCardPos.X + ShakeX), FMath::RoundToDouble(CurrentCardPos.Y)));
	}
}

void UShiftTutorialOverlayWidget::UpdateDraftTipBanner(const FShiftTutorialSpotlightLayout& Layout)
{
	if (!Border_DraftTipBanner)
	{
		return;
	}

	const bool bAlertMode = Layout.bTopTipIsSoftTarget;
	ShiftTutorialOverlayInternal::ApplyOutlinedBox(
		Border_DraftTipBanner,
		bAlertMode ? ShiftPixelStyle::FromHex(TEXT("#3B0E1A")) : FLinearColor(0.07f, 0.10f, 0.19f, 0.94f),
		bAlertMode ? ShiftPixelStyle::Red() : ShiftPixelStyle::BrassGold(),
		2.5f);
	Border_DraftTipBanner->SetPadding(FMargin(16.0f, 10.0f, 16.0f, 10.0f));

	if (Img_DraftHRAvatar)
	{
		UTexture2D* HRAvatar = ThemeAsset
			? ((bAlertMode && ThemeAsset->Spr_HR_Angry) ? ThemeAsset->Spr_HR_Angry.Get() : ThemeAsset->Spr_HR.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyCrispImage(
			Img_DraftHRAvatar,
			HRAvatar,
			FVector2D(44.0f, 44.0f));
	}
	if (Txt_DraftTipTitle)
	{
		const FString TitleStr = !Layout.TopTipTitle.IsEmpty()
			? Layout.TopTipTitle
			: ShiftLoc::Str(TEXT("HR Brenda - Perk Tips"), TEXT("HR姐姐 · 下班锦囊小贴士"));
		Txt_DraftTipTitle->SetText(FText::FromString(TitleStr));
		Txt_DraftTipTitle->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
	}
	if (Txt_DraftTipBody)
	{
		const FString BodyStr = !Layout.TopTipBody.IsEmpty()
			? Layout.TopTipBody
			: ShiftLoc::Str(
				TEXT("The 2 cards on the left are week-long [PASSIVES]; the 1 on the right is an [INSTANT] boost. Pick 1 to graduate!"),
				TEXT("左边 2 张是全周生效的【常驻被动】，右边 1 张是【一次性补给】；任选一张即结业！"));
		Txt_DraftTipBody->SetText(FText::FromString(BodyStr));
		Txt_DraftTipBody->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
	}
	if (Txt_DraftDismiss)
	{
		Txt_DraftDismiss->SetText(FText::FromString(ShiftLoc::Pick(TEXT("GOT IT"), TEXT("知道了"))));
	}
	Border_DraftTipBanner->SetVisibility(Layout.bShowDailyDraftBanner
		? ESlateVisibility::SelfHitTestInvisible
		: ESlateVisibility::Collapsed);
}

void UShiftTutorialOverlayWidget::OnCognitiveContinueClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.86f, 1.06f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->AdvanceTutorialBeat();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftTutorialOverlayWidget::OnSkipTutorialClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel, 0.88f, 0.96f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->SkipTutorial();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftTutorialOverlayWidget::OnDraftTipDismissClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.88f, 1.02f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		if (GS->IsSoftTargetTipActive())
		{
			GS->DismissSoftTargetTip();
		}
		else
		{
			GS->SkipTutorial();
		}
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

UShiftGameSubsystem* UShiftTutorialOverlayWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}
