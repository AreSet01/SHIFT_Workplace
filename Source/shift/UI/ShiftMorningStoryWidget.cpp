#include "UI/ShiftMorningStoryWidget.h"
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
#include "Components/SizeBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"
#include "UObject/StrongObjectPtr.h"

namespace ShiftMorningStoryInternal
{
	static FLinearColor MakeHexAlpha(const TCHAR* Hex, float Alpha)
	{
		FLinearColor Col = ShiftPixelStyle::FromHex(Hex);
		Col.A = Alpha;
		return Col;
	}

	static UTexture2D* GetOrCreateBottomFadeTexture()
	{
		static TStrongObjectPtr<UTexture2D> CachedFadeTex;
		if (CachedFadeTex.IsValid())
		{
			return CachedFadeTex.Get();
		}

		constexpr int32 Height = 64;
		UTexture2D* Tex = UTexture2D::CreateTransient(1, Height, PF_B8G8R8A8);
		if (!Tex)
		{
			return nullptr;
		}
		Tex->SRGB = false;
		Tex->Filter = TF_Bilinear;
		Tex->AddressX = TA_Clamp;
		Tex->AddressY = TA_Clamp;
#if WITH_EDITORONLY_DATA
		Tex->MipGenSettings = TMGS_NoMipmaps;
#endif
		if (FTexturePlatformData* PlatformData = Tex->GetPlatformData())
		{
			if (PlatformData->Mips.Num() > 0)
			{
				if (void* MipData = PlatformData->Mips[0].BulkData.Lock(LOCK_READ_WRITE))
				{
					uint8* Pixels = static_cast<uint8*>(MipData);
					for (int32 Y = 0; Y < Height; ++Y)
					{
						const float NormY = static_cast<float>(Y) / static_cast<float>(Height - 1);
						const float SmoothAlpha = FMath::Pow(FMath::Clamp(NormY, 0.0f, 1.0f), 1.65f);
						const uint8 AlphaByte = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(SmoothAlpha * 255.0f), 0, 255));
						const int32 Offset = Y * 4;
						Pixels[Offset + 0] = 255;
						Pixels[Offset + 1] = 255;
						Pixels[Offset + 2] = 255;
						Pixels[Offset + 3] = AlphaByte;
					}
					PlatformData->Mips[0].BulkData.Unlock();
				}
			}
		}
		Tex->UpdateResource();
		CachedFadeTex.Reset(Tex);
		return Tex;
	}

	static FString GetDefaultSpeakerName(EShiftMorningSpeaker Speaker)
	{
		switch (Speaker)
		{
		case EShiftMorningSpeaker::Player: return ShiftLoc::Str(TEXT("Me"), TEXT("我"));
		case EShiftMorningSpeaker::Li:     return ShiftLoc::Str(TEXT("Leo"), TEXT("小李"));
		case EShiftMorningSpeaker::Zhang:  return ShiftLoc::Str(TEXT("Hank"), TEXT("老张"));
		case EShiftMorningSpeaker::Chen:   return ShiftLoc::Str(TEXT("Chad"), TEXT("陈哥"));
		case EShiftMorningSpeaker::Boss:   return ShiftLoc::Str(TEXT("Director Vance"), TEXT("王总监"));
		case EShiftMorningSpeaker::HR:     return ShiftLoc::Str(TEXT("HR Brenda"), TEXT("HR姐姐"));
		default:                           return ShiftLoc::Str(TEXT("Colleague"), TEXT("同事"));
		}
	}

	static FString GetDefaultSpeakerRole(EShiftMorningSpeaker Speaker)
	{
		switch (Speaker)
		{
		case EShiftMorningSpeaker::Player: return ShiftLoc::Str(TEXT("Full-Stack Dev"), TEXT("超级全栈"));
		case EShiftMorningSpeaker::Li:     return ShiftLoc::Str(TEXT("New Hire"), TEXT("校招新人"));
		case EShiftMorningSpeaker::Zhang:  return ShiftLoc::Str(TEXT("Contractor"), TEXT("驻场开发"));
		case EShiftMorningSpeaker::Chen:   return ShiftLoc::Str(TEXT("PM"), TEXT("产品经理"));
		case EShiftMorningSpeaker::Boss:   return ShiftLoc::Str(TEXT("Director"), TEXT("部门总监"));
		case EShiftMorningSpeaker::HR:     return ShiftLoc::Str(TEXT("HR Specialist"), TEXT("人事专员"));
		default:                           return ShiftLoc::Str(TEXT("Colleague"), TEXT("同事"));
		}
	}

	static void MakeTransparentButton(UButton* Btn)
	{
		if (!Btn) { return; }
		FButtonStyle Style = Btn->GetStyle();
		FSlateBrush EmptyBrush;
		EmptyBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
		Style.SetNormal(EmptyBrush);
		Style.SetHovered(EmptyBrush);
		Style.SetPressed(EmptyBrush);
		Style.SetDisabled(EmptyBrush);
		Style.SetNormalPadding(FMargin(0.0f));
		Style.SetPressedPadding(FMargin(0.0f));
		Btn->SetStyle(Style);
		Btn->SetCursor(EMouseCursor::Hand);
	}
}

TSharedRef<SWidget> UShiftMorningStoryWidget::RebuildWidget()
{
	EnsureWidgetTreeBuilt();
	return Super::RebuildWidget();
}

void UShiftMorningStoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTreeBuilt();

	if (Btn_DialogueHit)  { Btn_DialogueHit->OnClicked.AddUniqueDynamic(this, &UShiftMorningStoryWidget::OnDialogueAreaClicked); }
	if (Btn_Continue)     { Btn_Continue->OnClicked.AddUniqueDynamic(this, &UShiftMorningStoryWidget::OnContinueClicked); }
	if (Btn_ShiftThought) { Btn_ShiftThought->OnClicked.AddUniqueDynamic(this, &UShiftMorningStoryWidget::OnShiftThoughtClicked); }
	if (Btn_SkipStory)    { Btn_SkipStory->OnClicked.AddUniqueDynamic(this, &UShiftMorningStoryWidget::OnSkipClicked); }
}

void UShiftMorningStoryWidget::NativeDestruct()
{
	if (Btn_DialogueHit)  { Btn_DialogueHit->OnClicked.RemoveDynamic(this, &UShiftMorningStoryWidget::OnDialogueAreaClicked); }
	if (Btn_Continue)     { Btn_Continue->OnClicked.RemoveDynamic(this, &UShiftMorningStoryWidget::OnContinueClicked); }
	if (Btn_ShiftThought) { Btn_ShiftThought->OnClicked.RemoveDynamic(this, &UShiftMorningStoryWidget::OnShiftThoughtClicked); }
	if (Btn_SkipStory)    { Btn_SkipStory->OnClicked.RemoveDynamic(this, &UShiftMorningStoryWidget::OnSkipClicked); }

	Super::NativeDestruct();
}

void UShiftMorningStoryWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	EnsureWidgetTreeBuilt();

	if (const UShiftGameSubsystem* GS = GetShiftSubsystem(); GS && GS->GetFlowState() == EShiftFlowState::MorningStory)
	{
		RefreshFromSubsystem(GS);
	}
}

void UShiftMorningStoryWidget::EnsureWidgetTreeBuilt()
{
	if (bTreeBuilt || !WidgetTree)
	{
		return;
	}
	bTreeBuilt = true;

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MorningStoryRoot"));
	if (!RootCanvas)
	{
		return;
	}
	RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = RootCanvas;

	// 1. 底部柔和氛围渐隐幕布（托衬 AVG 对话框，不遮挡中景 3D 办公室与右上角暂停菜单）
	Border_BottomScrim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_BottomScrim"));
	if (Border_BottomScrim)
	{
		FSlateBrush ScrimBrush;
		if (UTexture2D* FadeTex = ShiftMorningStoryInternal::GetOrCreateBottomFadeTexture())
		{
			ScrimBrush.SetResourceObject(FadeTex);
			ScrimBrush.DrawAs = ESlateBrushDrawType::Image;
			ScrimBrush.TintColor = FSlateColor(ShiftMorningStoryInternal::MakeHexAlpha(TEXT("#090D19"), 0.80f));
		}
		else
		{
			ScrimBrush.DrawAs = ESlateBrushDrawType::Box;
			ScrimBrush.TintColor = FSlateColor(ShiftMorningStoryInternal::MakeHexAlpha(TEXT("#090D19"), 0.56f));
		}
		Border_BottomScrim->SetBrush(ScrimBrush);
		Border_BottomScrim->SetBrushColor(FLinearColor::White);
		Border_BottomScrim->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* ScrimSlot = RootCanvas->AddChildToCanvas(Border_BottomScrim))
		{
			ScrimSlot->SetAnchors(FAnchors(0.0f, 1.0f, 1.0f, 1.0f));
			ScrimSlot->SetAlignment(FVector2D(0.0f, 1.0f));
			ScrimSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 250.0f));
			ScrimSlot->SetZOrder(0);
		}
	}

	// 2. 顶部像素章节日历条（DAY X · 周几 ｜ 章节副标题 ｜ 09:00 早会）
	Border_ChapterRibbon = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_ChapterRibbon"));
	UHorizontalBox* RibbonRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Border_DayPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Txt_DayPill = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Txt_ChapterSubtitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Border_ClockTag = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Txt_ClockTag = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());

	if (Border_ChapterRibbon && RibbonRow && Border_DayPill && Txt_DayPill && Txt_ChapterSubtitle && Border_ClockTag && Txt_ClockTag)
	{
		Border_ChapterRibbon->SetVisibility(ESlateVisibility::HitTestInvisible);
		Border_ChapterRibbon->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		// T_UI_ModalHeader (192x64 @ 2x) 左右未拉伸装饰区各 36px（双竖金条+角铆钉），左右内边距 >=42px 彻底避让不遮挡
		Border_ChapterRibbon->SetPadding(FMargin(42.0f, 11.0f, 42.0f, 11.0f));

		Border_DayPill->SetContent(Txt_DayPill);
		if (UHorizontalBoxSlot* S = RibbonRow->AddChildToHorizontalBox(Border_DayPill))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
		}

		if (UHorizontalBoxSlot* S = RibbonRow->AddChildToHorizontalBox(Txt_ChapterSubtitle))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
		}

		Border_ClockTag->SetContent(Txt_ClockTag);
		if (UHorizontalBoxSlot* S = RibbonRow->AddChildToHorizontalBox(Border_ClockTag))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		Border_ChapterRibbon->SetContent(RibbonRow);
		if (UCanvasPanelSlot* RibbonSlot = RootCanvas->AddChildToCanvas(Border_ChapterRibbon))
		{
			RibbonSlot->SetAnchors(FAnchors(0.5f, 0.0f, 0.5f, 0.0f));
			RibbonSlot->SetAlignment(FVector2D(0.5f, 0.0f));
			RibbonSlot->SetAutoSize(true);
			RibbonSlot->SetPosition(FVector2D(0.0, 20.0));
			RibbonSlot->SetZOrder(2);
		}
	}

	// 3. 底部像素 AVG 对话框（宽 880px，贴底留 24px 呼吸距，左右清晰区分头像区与台词交互区）
	USizeBox* ShellSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_DialogueShell"));
	Border_DialogueShell = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_DialogueShell"));
	UHorizontalBox* MainHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Border_PortraitFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_PortraitFrame"));
	USizeBox* PortraitSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Img_SpeakerPortrait = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_SpeakerPortrait"));

	UVerticalBox* RightCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Txt_SpeakerName = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Border_RolePill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Txt_SpeakerRole = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Border_DarkThoughtPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Txt_DarkThoughtPill = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Txt_LineProgress = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	USpacer* HeaderSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
	Btn_SkipStory = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_SkipStory"));
	Txt_SkipLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());

	USizeBox* DividerSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Border_HeaderDivider = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());

	Btn_DialogueHit = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_DialogueHit"));
	USizeBox* BodyMinSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Txt_DialogueBody = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());

	UHorizontalBox* FooterRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Btn_ShiftThought = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_ShiftThought"));
	Txt_ShiftThoughtLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	USpacer* FooterSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
	Btn_Continue = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_Continue"));
	Txt_ContinueLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());

	if (ShellSize && Border_DialogueShell && MainHBox && Border_PortraitFrame && PortraitSize && Img_SpeakerPortrait &&
		RightCol && HeaderRow && Txt_SpeakerName && Border_RolePill && Txt_SpeakerRole && Border_DarkThoughtPill &&
		Txt_DarkThoughtPill && Txt_LineProgress && HeaderSpacer && Btn_SkipStory && Txt_SkipLabel &&
		DividerSize && Border_HeaderDivider && Btn_DialogueHit && BodyMinSize && Txt_DialogueBody &&
		FooterRow && Btn_ShiftThought && Txt_ShiftThoughtLabel && FooterSpacer && Btn_Continue && Txt_ContinueLabel)
	{
		// 左侧 96x96 像素立绘头像框
		PortraitSize->SetWidthOverride(96.0f);
		PortraitSize->SetHeightOverride(96.0f);
		PortraitSize->SetContent(Img_SpeakerPortrait);
		Border_PortraitFrame->SetPadding(FMargin(6.0f));
		Border_PortraitFrame->SetRenderTransformPivot(FVector2D(0.5f, 0.85f));
		Border_PortraitFrame->SetContent(PortraitSize);

		if (UHorizontalBoxSlot* S = MainHBox->AddChildToHorizontalBox(Border_PortraitFrame))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 18.0f, 0.0f));
		}

		// 右侧抬头行：发言人 + 职称胶囊 + （可选腹黑 OS 胶囊） + 进度 + 跳过早会按钮
		if (UHorizontalBoxSlot* S = HeaderRow->AddChildToHorizontalBox(Txt_SpeakerName))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
		}

		Border_RolePill->SetContent(Txt_SpeakerRole);
		if (UHorizontalBoxSlot* S = HeaderRow->AddChildToHorizontalBox(Border_RolePill))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		}

		Txt_DarkThoughtPill->SetText(FText::FromString(ShiftLoc::Pick(TEXT("INNER VOICE"), TEXT("内心 OS"))));
		Border_DarkThoughtPill->SetContent(Txt_DarkThoughtPill);
		Border_DarkThoughtPill->SetVisibility(ESlateVisibility::Collapsed);
		if (UHorizontalBoxSlot* S = HeaderRow->AddChildToHorizontalBox(Border_DarkThoughtPill))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
		}

		if (UHorizontalBoxSlot* S = HeaderRow->AddChildToHorizontalBox(Txt_LineProgress))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		if (UHorizontalBoxSlot* S = HeaderRow->AddChildToHorizontalBox(HeaderSpacer))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		Txt_SkipLabel->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SKIP STANDUP"), TEXT("跳过早会"))));
		Txt_SkipLabel->SetJustification(ETextJustify::Center);
		Btn_SkipStory->SetContent(Txt_SkipLabel);
		if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_SkipStory->GetContentSlot()))
		{
			BSlot->SetHorizontalAlignment(HAlign_Center);
			BSlot->SetVerticalAlignment(VAlign_Center);
			BSlot->SetPadding(FMargin(0.0f));
		}
		if (UHorizontalBoxSlot* S = HeaderRow->AddChildToHorizontalBox(Btn_SkipStory))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(HeaderRow))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 7.0f));
		}

		// 分隔线
		DividerSize->SetHeightOverride(4.0f);
		DividerSize->SetContent(Border_HeaderDivider);
		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(DividerSize))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 9.0f));
		}

		// 正文打字机区域（整块可点击完成打字或推进下一句）
		ShiftMorningStoryInternal::MakeTransparentButton(Btn_DialogueHit);
		Txt_DialogueBody->SetAutoWrapText(true);
		Txt_DialogueBody->SetLineHeightPercentage(1.32f);
		BodyMinSize->SetMinDesiredHeight(58.0f);
		BodyMinSize->SetContent(Txt_DialogueBody);
		if (USizeBoxSlot* BodySlot = Cast<USizeBoxSlot>(Txt_DialogueBody->Slot))
		{
			BodySlot->SetHorizontalAlignment(HAlign_Fill);
			BodySlot->SetVerticalAlignment(VAlign_Top);
		}
		Btn_DialogueHit->SetContent(BodyMinSize);
		if (UButtonSlot* HitSlot = Cast<UButtonSlot>(Btn_DialogueHit->GetContentSlot()))
		{
			HitSlot->SetHorizontalAlignment(HAlign_Fill);
			HitSlot->SetVerticalAlignment(VAlign_Fill);
			HitSlot->SetPadding(FMargin(0.0f));
		}
		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(Btn_DialogueHit))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
		}

		// 底栏操作行：左侧可选 [SHIFT] 偷看内心 OS 脉冲键帽，右侧 [Space/点击] 继续按钮
		Txt_ShiftThoughtLabel->SetJustification(ETextJustify::Center);
		Btn_ShiftThought->SetContent(Txt_ShiftThoughtLabel);
		Btn_ShiftThought->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Btn_ShiftThought->SetVisibility(ESlateVisibility::Collapsed);
		if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_ShiftThought->GetContentSlot()))
		{
			BSlot->SetHorizontalAlignment(HAlign_Center);
			BSlot->SetVerticalAlignment(VAlign_Center);
			BSlot->SetPadding(FMargin(0.0f));
		}
		if (UHorizontalBoxSlot* S = FooterRow->AddChildToHorizontalBox(Btn_ShiftThought))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		if (UHorizontalBoxSlot* S = FooterRow->AddChildToHorizontalBox(FooterSpacer))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		Txt_ContinueLabel->SetJustification(ETextJustify::Center);
		Btn_Continue->SetContent(Txt_ContinueLabel);
		Btn_Continue->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_Continue->GetContentSlot()))
		{
			BSlot->SetHorizontalAlignment(HAlign_Center);
			BSlot->SetVerticalAlignment(VAlign_Center);
			BSlot->SetPadding(FMargin(0.0f));
		}
		if (UHorizontalBoxSlot* S = FooterRow->AddChildToHorizontalBox(Btn_Continue))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		if (UVerticalBoxSlot* S = RightCol->AddChildToVerticalBox(FooterRow))
		{
			S->SetHorizontalAlignment(HAlign_Fill);
		}

		if (UHorizontalBoxSlot* S = MainHBox->AddChildToHorizontalBox(RightCol))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetVerticalAlignment(VAlign_Fill);
		}

		Border_DialogueShell->SetPadding(FMargin(22.0f, 18.0f, 22.0f, 18.0f));
		Border_DialogueShell->SetContent(MainHBox);
		ShellSize->SetWidthOverride(880.0f);
		ShellSize->SetContent(Border_DialogueShell);

		if (UCanvasPanelSlot* DockSlot = RootCanvas->AddChildToCanvas(ShellSize))
		{
			DockSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
			DockSlot->SetAlignment(FVector2D(0.5f, 1.0f));
			DockSlot->SetAutoSize(true);
			DockSlot->SetPosition(FVector2D(0.0, -24.0));
			DockSlot->SetZOrder(3);
		}
	}
}

void UShiftMorningStoryWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	EnsureWidgetTreeBuilt();
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::MorningStory)
	{
		return;
	}

	FShiftMorningLineDefinition Line;
	if (!Subsystem->GetCurrentMorningLine(Line))
	{
		return;
	}

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const int32 DayIdx = Subsystem->GetDayIndex();
	const int32 LineIdx = Subsystem->GetMorningStoryLineIndex();
	const int32 LineTotal = FMath::Max(1, Subsystem->GetMorningStoryLineCount());
	const bool bDarkThought = Subsystem->IsMorningDarkThoughtActive();
	const bool bCanShiftThought = Subsystem->CanToggleMorningDarkThought();
	const bool bIsLastLine = (LineIdx >= LineTotal - 1);

	const bool bDayChanged = (DayIdx != CachedDayIndex);
	const bool bLineChanged = bDayChanged || (LineIdx != CachedLineIndex);
	const bool bThoughtToggled = (!bLineChanged && bDarkThought != bCachedDarkThought);

	CachedDayIndex = DayIdx;
	CachedLineIndex = LineIdx;
	bCachedDarkThought = bDarkThought;
	bCachedIsLastLine = bIsLastLine;

	// 1. 顶部像素章节日历条
	if (Border_ChapterRibbon)
	{
		UTexture2D* HeaderTex = ThemeAsset
			? (bDarkThought ? ThemeAsset->UI_ModalHeader_Danger.Get() : ThemeAsset->UI_ModalHeader.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_ChapterRibbon,
			HeaderTex,
			ShiftSliceMargins::ModalHeader,
			bDarkThought ? ShiftPixelStyle::CrimsonDark() : ShiftPixelStyle::PanelBg(),
			FLinearColor::White,
			1.0f);
		if (bDayChanged)
		{
			RibbonPopRemaining = 0.24f;
		}
	}
	if (Border_DayPill && Txt_DayPill)
	{
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_DayPill,
			ThemeAsset.Get(),
			bDarkThought ? ShiftPixelStyle::PillRed() : ShiftPixelStyle::PillSky(),
			FMargin(9.0f, 3.0f, 9.0f, 3.0f));
		const FString DayStrClean = ShiftPixelWidgetUtils::SanitizePixelString(Subsystem->GetDayNameText().ToString());
		const FString DayPillStr = ShiftLoc::IsEN()
			? FString::Printf(TEXT("DAY %d - %s"), DayIdx + 1, *DayStrClean)
			: FString::Printf(TEXT("DAY %d · %s"), DayIdx + 1, *DayStrClean);
		Txt_DayPill->SetText(FText::FromString(DayPillStr));
		Txt_DayPill->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DayPill, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
	}
	if (Txt_ChapterSubtitle)
	{
		const FString SubClean = ShiftPixelWidgetUtils::SanitizePixelString(Subsystem->GetMorningChapterSubtitle().ToString());
		Txt_ChapterSubtitle->SetText(FText::FromString(SubClean.IsEmpty()
			? ShiftLoc::Str(TEXT("Morning Standup"), TEXT("晨间早会"))
			: SubClean));
		Txt_ChapterSubtitle->SetColorAndOpacity(FSlateColor(bDarkThought ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::BrassHighlight()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ChapterSubtitle, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
	}
	if (Border_ClockTag && Txt_ClockTag)
	{
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_ClockTag,
			ThemeAsset.Get(),
			bDarkThought ? ShiftPixelStyle::PillPurple() : ShiftPixelStyle::PillSlate(),
			FMargin(8.0f, 3.0f, 8.0f, 3.0f));
		Txt_ClockTag->SetText(FText::FromString(bDarkThought
			? ShiftLoc::Pick(TEXT("SHADY MODE - INNER VOICE"), TEXT("腹黑模式 · 内心独白"))
			: ShiftLoc::Pick(TEXT("09:00 STANDUP"), TEXT("09:00 早会"))));
		Txt_ClockTag->SetColorAndOpacity(FSlateColor(bDarkThought ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::SlateLight()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ClockTag, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	}

	// 2. 底部 AVG 主对话框外壳与头像框
	if (Border_DialogueShell)
	{
		UTexture2D* FrameTex = ThemeAsset
			? (bDarkThought ? ThemeAsset->UI_DialogFrame_Dark.Get() : ThemeAsset->UI_DialogFrame.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_DialogueShell,
			FrameTex,
			ShiftSliceMargins::DialogFrame,
			bDarkThought ? ShiftPixelStyle::PlumDeep() : ShiftPixelStyle::PanelBg(),
			FLinearColor::White,
			1.0f);
	}
	if (Border_PortraitFrame)
	{
		UTexture2D* BoxTex = nullptr;
		if (ThemeAsset)
		{
			if (bDarkThought)
			{
				BoxTex = ThemeAsset->UI_PortraitBox_Dark.Get();
			}
			else if (Line.Speaker == EShiftMorningSpeaker::Boss || Line.Speaker == EShiftMorningSpeaker::HR)
			{
				BoxTex = ThemeAsset->UI_PortraitBox_Boss.Get();
			}
			else
			{
				BoxTex = ThemeAsset->UI_PortraitBox_Normal.Get();
			}
		}
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_PortraitFrame,
			BoxTex,
			ShiftSliceMargins::PortraitBox,
			bDarkThought ? ShiftPixelStyle::CrimsonDark() : ShiftPixelStyle::PanelMid(),
			FLinearColor::White,
			1.0f);
	}
	if (Img_SpeakerPortrait)
	{
		UTexture2D* PortraitTex = ResolveSpeakerPortrait(Line.Speaker, Line.bAngryExpression, bDarkThought);
		ShiftPixelWidgetUtils::ApplyCrispImage(Img_SpeakerPortrait, PortraitTex, FVector2D(96.0f, 96.0f), FLinearColor::White);
	}
	if (bLineChanged || bThoughtToggled)
	{
		PortraitPopRemaining = 0.20f;
	}

	// 3. 发言人名字、职称、进度与跳过按钮
	const FString SpeakerNameStr = Line.SpeakerName.IsEmpty()
		? ShiftMorningStoryInternal::GetDefaultSpeakerName(Line.Speaker)
		: ShiftPixelWidgetUtils::SanitizePixelString(Line.SpeakerName.ToString());
	const FString SpeakerRoleStr = Line.SpeakerRole.IsEmpty()
		? ShiftMorningStoryInternal::GetDefaultSpeakerRole(Line.Speaker)
		: ShiftPixelWidgetUtils::SanitizePixelString(Line.SpeakerRole.ToString());

	if (Txt_SpeakerName)
	{
		Txt_SpeakerName->SetText(FText::FromString(SpeakerNameStr));
		Txt_SpeakerName->SetColorAndOpacity(FSlateColor(ResolveSpeakerAccentColor(Line.Speaker, bDarkThought)));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SpeakerName, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
	}
	if (Border_RolePill && Txt_SpeakerRole)
	{
		const FLinearColor RolePillBg = bDarkThought
			? ShiftPixelStyle::PillPurple()
			: ((Line.Speaker == EShiftMorningSpeaker::Boss)
				? ShiftPixelStyle::PillOrange()
				: ((Line.Speaker == EShiftMorningSpeaker::HR) ? ShiftPixelStyle::PillSky() : ShiftPixelStyle::PillSlate()));
		ShiftPixelWidgetUtils::ApplyChipPill(Border_RolePill, ThemeAsset.Get(), RolePillBg, FMargin(8.0f, 2.0f, 8.0f, 2.0f));
		Txt_SpeakerRole->SetText(FText::FromString(SpeakerRoleStr));
		Txt_SpeakerRole->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SpeakerRole, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	}
	if (Border_DarkThoughtPill && Txt_DarkThoughtPill)
	{
		Border_DarkThoughtPill->SetVisibility(bDarkThought ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bDarkThought)
		{
			Txt_DarkThoughtPill->SetText(FText::FromString(ShiftLoc::Pick(TEXT("INNER VOICE"), TEXT("内心 OS"))));
			ShiftPixelWidgetUtils::ApplyChipPill(Border_DarkThoughtPill, ThemeAsset.Get(), ShiftPixelStyle::PillRed(), FMargin(8.0f, 2.0f, 8.0f, 2.0f));
			Txt_DarkThoughtPill->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DarkThoughtPill, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
		}
	}
	if (Txt_LineProgress)
	{
		Txt_LineProgress->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), LineIdx + 1, LineTotal)));
		Txt_LineProgress->SetColorAndOpacity(FSlateColor(bDarkThought ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::Muted()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_LineProgress, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	}
	if (Btn_SkipStory && Txt_SkipLabel)
	{
		UTexture2D* SkipTex = ThemeAsset ? ThemeAsset->UI_BadgeNormal.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_SkipStory,
			SkipTex,
			ShiftSliceMargins::Badge,
			ShiftPixelStyle::PanelMid(),
			ShiftPixelStyle::PanelLight(),
			ShiftPixelStyle::BgDark(),
			1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_SkipStory, FMargin(12.0f, 5.0f, 12.0f, 6.0f), 1.0f);
		Txt_SkipLabel->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SKIP STANDUP"), TEXT("跳过早会"))));
		Txt_SkipLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::SlateLight()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SkipLabel, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	}
	if (Border_HeaderDivider)
	{
		ShiftPixelWidgetUtils::ApplyBrassDivider(Border_HeaderDivider, ThemeAsset.Get());
	}

	// 4. 正文打字机（支持切换表/里内心 OS）
	const FText& SourceText = (bDarkThought && !Line.DarkThoughtText.IsEmpty())
		? Line.DarkThoughtText
		: Line.LineText;
	const FString CleanBody = ShiftPixelWidgetUtils::SanitizePixelString(SourceText.ToString());
	if (Txt_DialogueBody)
	{
		Txt_DialogueBody->SetColorAndOpacity(FSlateColor(bDarkThought ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::PaperCream()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_DialogueBody, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
	}
	if (bLineChanged || bThoughtToggled || TargetFullLine != CleanBody)
	{
		StartLineTypewriter(CleanBody, bThoughtToggled);
	}

	// 5. 底部 [SHIFT] 偷看内心 OS 按钮 & 继续/打卡开工按钮
	if (Btn_ShiftThought && Txt_ShiftThoughtLabel)
	{
		Btn_ShiftThought->SetVisibility(bCanShiftThought ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bCanShiftThought)
		{
			UTexture2D* ShiftBtnTex = ThemeAsset
				? (bDarkThought ? ThemeAsset->UI_ChoiceKeep.Get() : ThemeAsset->UI_ChoiceShift.Get())
				: nullptr;
			ShiftPixelWidgetUtils::ApplyNineSliceButton(
				Btn_ShiftThought,
				ShiftBtnTex,
				ShiftSliceMargins::ChoiceBtn,
				bDarkThought ? ShiftPixelStyle::PanelMid() : ShiftPixelStyle::CrimsonDark(),
				bDarkThought ? ShiftPixelStyle::PanelLight() : ShiftPixelStyle::CrimsonTag(),
				ShiftPixelStyle::BgDark(),
				1.0f);
			ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ShiftThought, FMargin(14.0f, 7.0f, 14.0f, 9.0f), 1.5f);

			Txt_ShiftThoughtLabel->SetText(FText::FromString(bDarkThought
				? ShiftLoc::Pick(TEXT("[SHIFT] Back to Polite"), TEXT("[SHIFT] 切回职场客套话"))
				: ShiftLoc::Pick(TEXT("[SHIFT] Peek Inner Voice"), TEXT("[SHIFT] 偷看腹黑内心 OS"))));
			Txt_ShiftThoughtLabel->SetColorAndOpacity(FSlateColor(
				bDarkThought ? ShiftPixelStyle::PaperCream() : ShiftPixelStyle::BrassHighlight()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ShiftThoughtLabel, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		}
	}

	if (Btn_Continue && Txt_ContinueLabel)
	{
		UTexture2D* ContTex = ThemeAsset
			? (bIsLastLine ? ThemeAsset->UI_BtnConfirm.Get() : ThemeAsset->UI_ChoiceKeep.Get())
			: nullptr;
		const FMargin ContMargin = bIsLastLine ? ShiftSliceMargins::ConfirmBtn : ShiftSliceMargins::ChoiceBtn;
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_Continue,
			ContTex,
			ContMargin,
			bIsLastLine ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::PanelMid(),
			bIsLastLine ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PanelLight(),
			bIsLastLine ? ShiftPixelStyle::BrassMid() : ShiftPixelStyle::BgDark(),
			1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_Continue, FMargin(16.0f, 7.0f, 16.0f, bIsLastLine ? 10.0f : 9.0f), 1.5f);

		Txt_ContinueLabel->SetText(FText::FromString(bIsLastLine
			? ShiftLoc::Pick(TEXT("CLOCK IN [Space] >>"), TEXT("打卡开工 [Space] >>"))
			: ShiftLoc::Pick(TEXT("NEXT [Space] >"), TEXT("继续 [Space] >"))));
		Txt_ContinueLabel->SetColorAndOpacity(FSlateColor(
			bIsLastLine ? ShiftPixelStyle::InkDark() : ShiftPixelStyle::BrassHighlight()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_ContinueLabel,
			FontAsset,
			ShiftPixelStyle::FontSizeSM,
			bIsLastLine ? FVector2D::ZeroVector : FVector2D(1.0f, 1.0f));
	}
}

void UShiftMorningStoryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!IsVisible())
	{
		return;
	}

	PulseClock += InDeltaTime;

	// 1. 逐字打字机推进
	if (!IsTypewriterComplete() && Txt_DialogueBody)
	{
		TypewriterElapsed += InDeltaTime;
		const int32 TargetCount = FMath::Clamp(
			FMath::FloorToInt(TypewriterElapsed * TypewriterCharsPerSec),
			1,
			TargetFullLine.Len());
		if (TargetCount != LastRevealedChars)
		{
			LastRevealedChars = TargetCount;
			Txt_DialogueBody->SetText(FText::FromString(TargetFullLine.Left(LastRevealedChars)));

			// 每 5 个字符给一声极轻的机械微触音，避免嘈杂又有复古 AVG 节奏感
			if ((LastRevealedChars - LastTickSoundChars) >= 5 && LastRevealedChars < TargetFullLine.Len())
			{
				LastTickSoundChars = LastRevealedChars;
				ShiftPixelWidgetUtils::PlayUISound(
					this,
					ThemeAsset.Get(),
					ShiftPixelWidgetUtils::EShiftUISoundKind::Hover,
					0.24f,
					bCachedDarkThought ? 0.90f : 1.16f);
			}
		}
	}

	// 2. 头像切换微弹跳
	if (Border_PortraitFrame)
	{
		if (PortraitPopRemaining > 0.0f)
		{
			PortraitPopRemaining = FMath::Max(0.0f, PortraitPopRemaining - InDeltaTime);
			const float T = 1.0f - (PortraitPopRemaining / 0.20f);
			const float BounceY = -FMath::Sin(T * PI) * 8.0f;
			const float Scale = 1.0f + FMath::Sin(T * PI) * 0.06f;
			Border_PortraitFrame->SetRenderTranslation(FVector2D(0.0, BounceY));
			Border_PortraitFrame->SetRenderScale(FVector2D(Scale, Scale));
		}
		else
		{
			Border_PortraitFrame->SetRenderTranslation(FVector2D::ZeroVector);
			Border_PortraitFrame->SetRenderScale(FVector2D(1.0, 1.0));
		}
	}

	// 3. 顶部章节日历条切天弹出动效
	if (Border_ChapterRibbon)
	{
		if (RibbonPopRemaining > 0.0f)
		{
			RibbonPopRemaining = FMath::Max(0.0f, RibbonPopRemaining - InDeltaTime);
			const float T = 1.0f - (RibbonPopRemaining / 0.24f);
			const float Scale = FMath::Lerp(0.88f, 1.0f, FMath::InterpEaseOut(0.0f, 1.0f, T, 2.2f)) + FMath::Sin(T * PI) * 0.04f;
			const float SlideY = FMath::Lerp(-14.0f, 0.0f, FMath::InterpEaseOut(0.0f, 1.0f, T, 2.0f));
			Border_ChapterRibbon->SetRenderScale(FVector2D(Scale, Scale));
			Border_ChapterRibbon->SetRenderTranslation(FVector2D(0.0, SlideY));
		}
		else
		{
			Border_ChapterRibbon->SetRenderScale(FVector2D(1.0, 1.0));
			Border_ChapterRibbon->SetRenderTranslation(FVector2D::ZeroVector);
		}
	}

	// 4. [SHIFT] 偷看内心 OS 按钮呼吸脉动，引导玩家点击或按 SHIFT 发现表里反差彩蛋
	if (Btn_ShiftThought && Btn_ShiftThought->IsVisible())
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(PulseClock * (bCachedDarkThought ? 3.2f : 5.4f));
		const float Scale = FMath::Lerp(1.0f, bCachedDarkThought ? 1.02f : 1.055f, Pulse);
		Btn_ShiftThought->SetRenderScale(FVector2D(Scale, Scale));
	}

	// 5. 按钮悬停轻脆音效
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_Continue, Btn_Continue && Btn_Continue->IsVisible(), 1.04f);
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ShiftThought, Btn_ShiftThought && Btn_ShiftThought->IsVisible(), 0.96f);
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_SkipStory, Btn_SkipStory && Btn_SkipStory->IsVisible(), 1.00f);
}

void UShiftMorningStoryWidget::StartLineTypewriter(const FString& InFullText, bool bFastReveal)
{
	TargetFullLine = InFullText;
	TypewriterElapsed = 0.0f;
	TypewriterCharsPerSec = bFastReveal ? 84.0f : 44.0f;
	LastRevealedChars = 0;
	LastTickSoundChars = 0;

	if (Txt_DialogueBody)
	{
		if (TargetFullLine.IsEmpty())
		{
			Txt_DialogueBody->SetText(FText::GetEmpty());
		}
		else
		{
			LastRevealedChars = 1;
			Txt_DialogueBody->SetText(FText::FromString(TargetFullLine.Left(1)));
		}
	}
}

bool UShiftMorningStoryWidget::IsTypewriterComplete() const
{
	return LastRevealedChars >= TargetFullLine.Len();
}

void UShiftMorningStoryWidget::FinishTypewriterImmediate()
{
	LastRevealedChars = TargetFullLine.Len();
	if (Txt_DialogueBody)
	{
		Txt_DialogueBody->SetText(FText::FromString(TargetFullLine));
	}
}

void UShiftMorningStoryWidget::HandleAdvanceOrFinishTyping()
{
	if (!IsTypewriterComplete())
	{
		FinishTypewriterImmediate();
		ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.65f, 1.08f);
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return;
	}

	ShiftPixelWidgetUtils::PlayUISound(
		this,
		ThemeAsset.Get(),
		bCachedIsLastLine ? ShiftPixelWidgetUtils::EShiftUISoundKind::ClockPunch : ShiftPixelWidgetUtils::EShiftUISoundKind::Click,
		0.88f,
		bCachedIsLastLine ? 1.04f : 1.00f);

	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->AdvanceMorningStoryLine();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftMorningStoryWidget::OnDialogueAreaClicked()
{
	HandleAdvanceOrFinishTyping();
}

void UShiftMorningStoryWidget::OnContinueClicked()
{
	HandleAdvanceOrFinishTyping();
}

void UShiftMorningStoryWidget::OnShiftThoughtClicked()
{
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->ToggleMorningDarkThought();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftMorningStoryWidget::OnSkipClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel, 0.85f, 1.0f);
	if (UShiftGameSubsystem* GS = GetShiftSubsystem())
	{
		GS->SkipMorningStory();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

UTexture2D* UShiftMorningStoryWidget::ResolveSpeakerPortrait(
	EShiftMorningSpeaker Speaker,
	bool bAngry,
	bool bDarkThought) const
{
	if (!ThemeAsset)
	{
		return nullptr;
	}

	switch (Speaker)
	{
	case EShiftMorningSpeaker::Player:
		if (bDarkThought)
		{
			return ThemeAsset->Spr_MeDark ? ThemeAsset->Spr_MeDark.Get() : ThemeAsset->Spr_Me.Get();
		}
		return (bAngry && ThemeAsset->Spr_Me_HighBlame) ? ThemeAsset->Spr_Me_HighBlame.Get() : ThemeAsset->Spr_Me.Get();

	case EShiftMorningSpeaker::Li:
		return (bAngry && ThemeAsset->Spr_Li_HighBlame) ? ThemeAsset->Spr_Li_HighBlame.Get() : ThemeAsset->Spr_Li.Get();

	case EShiftMorningSpeaker::Zhang:
		return (bAngry && ThemeAsset->Spr_Zhang_HighBlame) ? ThemeAsset->Spr_Zhang_HighBlame.Get() : ThemeAsset->Spr_Zhang.Get();

	case EShiftMorningSpeaker::Chen:
		return (bAngry && ThemeAsset->Spr_Chen_HighBlame) ? ThemeAsset->Spr_Chen_HighBlame.Get() : ThemeAsset->Spr_Chen.Get();

	case EShiftMorningSpeaker::Boss:
		return (bAngry && ThemeAsset->Spr_Boss_Angry) ? ThemeAsset->Spr_Boss_Angry.Get() : ThemeAsset->Spr_Boss.Get();

	case EShiftMorningSpeaker::HR:
		return (bAngry && ThemeAsset->Spr_HR_Angry) ? ThemeAsset->Spr_HR_Angry.Get() : ThemeAsset->Spr_HR.Get();

	default:
		return ThemeAsset->Spr_Me.Get();
	}
}

FLinearColor UShiftMorningStoryWidget::ResolveSpeakerAccentColor(
	EShiftMorningSpeaker Speaker,
	bool bDarkThought) const
{
	if (bDarkThought)
	{
		return ShiftPixelStyle::Red();
	}

	switch (Speaker)
	{
	case EShiftMorningSpeaker::Boss:   return ShiftPixelStyle::BrassGold();
	case EShiftMorningSpeaker::HR:     return ShiftPixelStyle::SkyLight();
	case EShiftMorningSpeaker::Chen:   return ShiftPixelStyle::OrangeLight();
	case EShiftMorningSpeaker::Zhang:  return ShiftPixelStyle::SteelHighlight();
	case EShiftMorningSpeaker::Li:     return ShiftPixelStyle::Lime();
	case EShiftMorningSpeaker::Player:
	default:                           return ShiftPixelStyle::PaperHighlight();
	}
}

UShiftGameSubsystem* UShiftMorningStoryWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}
