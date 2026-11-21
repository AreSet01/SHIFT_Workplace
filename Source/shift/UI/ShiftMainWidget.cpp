#include "UI/ShiftMainWidget.h"
#include "UI/ShiftCardWidget.h"
#include "UI/ShiftCardDragDropOp.h"
#include "UI/ShiftPixelStyle.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "shift.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/SlateBrush.h"
#include "TimerManager.h"

namespace ShiftMainUIInternal
{
	static FString GetEventTypeShortTag(EShiftEventType Type)
	{
		switch (Type)
		{
		case EShiftEventType::TypeA: return TEXT("稳步推进");
		case EShiftEventType::TypeB: return TEXT("翻车倒后");
		case EShiftEventType::TypeC: return TEXT("飞来横事");
		default: return TEXT("职场事件");
		}
	}

	static FString GetColleagueFallbackShortName(EShiftColleagueId Id)
	{
		switch (Id)
		{
		case EShiftColleagueId::Li:    return TEXT("小李");
		case EShiftColleagueId::Zhang: return TEXT("老张");
		case EShiftColleagueId::Chen:  return TEXT("陈哥");
		default: return TEXT("同事");
		}
	}

	static FString FormatAttrDeltaCompact(const FShiftStateAttribute& Delta)
	{
		TArray<FString> Parts;
		if (Delta.KPI != 0)
		{
			Parts.Add(FString::Printf(TEXT("进度%+d"), Delta.KPI));
		}
		if (Delta.Energy != 0)
		{
			Parts.Add(FString::Printf(TEXT("精力%+d"), Delta.Energy));
		}
		if (Delta.Blame != 0)
		{
			Parts.Add(FString::Printf(TEXT("黑锅%+d"), Delta.Blame));
		}
		return Parts.IsEmpty() ? TEXT("平稳过渡") : FString::Join(Parts, TEXT("，"));
	}

	static bool IsWidgetInsideAncestor(const UWidget* ChildWidget, const UWidget* AncestorWidget)
	{
		if (!ChildWidget || !AncestorWidget)
		{
			return false;
		}
		const UWidget* CurrentParent = ChildWidget->GetParent();
		while (CurrentParent)
		{
			if (CurrentParent == AncestorWidget)
			{
				return true;
			}
			CurrentParent = CurrentParent->GetParent();
		}
		return false;
	}

	static void ApplyCrispImage(
		UImage* ImgWidget,
		UTexture2D* TexAsset,
		const FVector2D& PixelSize,
		const FLinearColor& Tint = FLinearColor::White)
	{
		if (!ImgWidget)
		{
			return;
		}
		if (!TexAsset)
		{
			ImgWidget->SetVisibility(ESlateVisibility::Collapsed);
			return;
		}

		ImgWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ImgWidget->SetBrushFromTexture(TexAsset, false);
		ImgWidget->SetDesiredSizeOverride(PixelSize);
		FSlateBrush ImgBrush = ImgWidget->GetBrush();
		ImgBrush.ImageSize = PixelSize;
		ImgWidget->SetBrush(ImgBrush);
		ImgWidget->SetColorAndOpacity(Tint);
	}

	/** 统一应用“外投影 + 外描边框 + 主面板底板”三层 UMG 结构至 9-Slice 贴图（贴图有效时自动折叠冗余纯色外框与矩形投影） */
	static void ApplyFramedPanelTriple(
		UBorder* ShadowBorder,
		UBorder* OuterFrameBorder,
		UBorder* FaceBgBorder,
		UTexture2D* NineSliceTex,
		const FMargin& SliceMargin,
		const FLinearColor& FallbackFaceColor,
		const FMargin& ActiveFacePadding,
		const FLinearColor& ActiveTint = FLinearColor::White,
		const FLinearColor& FallbackFrameColor = ShiftPixelStyle::Black(),
		float FallbackFrameThickness = 4.0f)
	{
		if (NineSliceTex && FaceBgBorder)
		{
			if (ShadowBorder)
			{
				ShadowBorder->SetVisibility(ESlateVisibility::Collapsed);
			}
			if (OuterFrameBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(OuterFrameBorder, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				OuterFrameBorder->SetPadding(FMargin(0.0f));
			}
			ShiftPixelStyle::ApplyNineSliceBorder(FaceBgBorder, NineSliceTex, SliceMargin, FallbackFaceColor, ActiveTint);
			FaceBgBorder->SetPadding(ActiveFacePadding);
		}
		else
		{
			if (ShadowBorder)
			{
				ShadowBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
				ShiftPixelStyle::ApplyNineSliceBorder(ShadowBorder, nullptr, FMargin(0.0f), ShiftPixelStyle::Black());
			}
			if (OuterFrameBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(OuterFrameBorder, nullptr, FMargin(0.0f), FallbackFrameColor);
				OuterFrameBorder->SetPadding(FMargin(FallbackFrameThickness));
			}
			if (FaceBgBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(FaceBgBorder, nullptr, FMargin(0.0f), FallbackFaceColor);
				FaceBgBorder->SetPadding(ActiveFacePadding);
			}
		}
	}

	/** 统一应用“头像外框 + 内底板”双层 UMG 结构至 48x48 GBA 角色网点凹槽相框（Margin = 0.1875） */
	static void ApplyPortraitBoxPair(
		UBorder* OuterFrameBorder,
		UBorder* InnerBgBorder,
		UTexture2D* PortraitBoxTex,
		const FLinearColor& FallbackBgColor,
		const FMargin& NineSlicePadding = FMargin(6.0f),
		const FMargin& FallbackInnerPadding = FMargin(6.0f))
	{
		if (PortraitBoxTex)
		{
			if (OuterFrameBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(
					OuterFrameBorder,
					PortraitBoxTex,
					FMargin(0.1875f),
					FallbackBgColor);
				OuterFrameBorder->SetPadding(NineSlicePadding);
				if (InnerBgBorder)
				{
					ShiftPixelStyle::ApplyNineSliceBorder(InnerBgBorder, nullptr, FMargin(0.0f), FLinearColor::Transparent);
					InnerBgBorder->SetPadding(FMargin(0.0f));
				}
			}
			else if (InnerBgBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(
					InnerBgBorder,
					PortraitBoxTex,
					FMargin(0.1875f),
					FallbackBgColor);
				InnerBgBorder->SetPadding(NineSlicePadding);
			}
		}
		else
		{
			if (OuterFrameBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(OuterFrameBorder, nullptr, FMargin(0.0f), ShiftPixelStyle::Black());
				OuterFrameBorder->SetPadding(FMargin(3.0f));
			}
			if (InnerBgBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(InnerBgBorder, nullptr, FMargin(0.0f), FallbackBgColor);
				InnerBgBorder->SetPadding(FallbackInnerPadding);
			}
		}
	}

	/** 统一应用“气泡外黑框 + 气泡内底板”双层 UMG 结构至 48x48 漫画对白气泡（Margin = 0.25） */
	static void ApplySpeechBubblePair(
		UBorder* OuterFrameBorder,
		UBorder* BubbleBgBorder,
		UTexture2D* BubbleTex,
		const FLinearColor& FallbackBubbleColor,
		const FMargin& ActivePadding = FMargin(12.0f, 8.0f, 12.0f, 10.0f))
	{
		if (BubbleTex && BubbleBgBorder)
		{
			if (OuterFrameBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(OuterFrameBorder, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				OuterFrameBorder->SetPadding(FMargin(0.0f));
			}
			ShiftPixelStyle::ApplyNineSliceBorder(BubbleBgBorder, BubbleTex, FMargin(0.25f), FallbackBubbleColor);
			BubbleBgBorder->SetPadding(ActivePadding);
		}
		else
		{
			if (OuterFrameBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(OuterFrameBorder, nullptr, FMargin(0.0f), ShiftPixelStyle::Black());
				OuterFrameBorder->SetPadding(FMargin(3.0f));
			}
			if (BubbleBgBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(BubbleBgBorder, nullptr, FMargin(0.0f), FallbackBubbleColor);
				BubbleBgBorder->SetPadding(ActivePadding);
			}
		}
	}

	static void DestroyDynamicWidgetSubtree(UWidgetTree* ActiveTree, UWidget* SubtreeRoot)
	{
		if (!ActiveTree || !SubtreeRoot)
		{
			return;
		}

		if (UPanelWidget* PanelNode = Cast<UPanelWidget>(SubtreeRoot))
		{
			for (int32 ChildIdx = PanelNode->GetChildrenCount() - 1; ChildIdx >= 0; --ChildIdx)
			{
				DestroyDynamicWidgetSubtree(ActiveTree, PanelNode->GetChildAt(ChildIdx));
			}
			PanelNode->ClearChildren();
		}

		ActiveTree->RemoveWidget(SubtreeRoot);
	}

	static FString SanitizePixelString(const FString& InRaw)
	{
		if (InRaw.IsEmpty())
		{
			return InRaw;
		}

		FString Work = InRaw;
		Work.ReplaceInline(TEXT("▶"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⏭"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("✓"), TEXT("[OK]"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("✅"), TEXT("[OK]"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⇄"), TEXT("<->"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⚡"), TEXT("[变脸!]"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("💬"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("☕"), TEXT("[摸鱼]"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("🎯"), TEXT("[背锅!]"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("💣"), TEXT("[危!满锅]"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("😇"), TEXT("[老实]"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("🎭"), TEXT("[腹黑]"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⌨"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⏰"), TEXT(""), ESearchCase::CaseSensitive);

		FString OutClean;
		OutClean.Reserve(Work.Len());
		for (int32 CharIdx = 0; CharIdx < Work.Len(); ++CharIdx)
		{
			const uint16 CodeUnit = static_cast<uint16>(Work[CharIdx]);
			// 过滤 UTF-16 代理项（全部 > U+FFFF 彩色 Emoji）与变体选择符/零宽连接符
			if ((CodeUnit >= 0xD800 && CodeUnit <= 0xDFFF) || CodeUnit == 0xFE0F || CodeUnit == 0xFE0E || CodeUnit == 0x200D)
			{
				continue;
			}
			OutClean.AppendChar(Work[CharIdx]);
		}
		return OutClean;
	}
}

void UShiftMainWidget::EnsurePixelAssetsLoaded()
{
	auto TryLoadPixelTexture = [](TObjectPtr<UTexture2D>& SlotPtr, const TCHAR* AssetPath)
	{
		if (!SlotPtr)
		{
			SlotPtr = LoadObject<UTexture2D>(nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
	};

	TryLoadPixelTexture(Tex_SprMe, TEXT("/Game/UI/PixelArt/T_Spr_Me.T_Spr_Me"));
	TryLoadPixelTexture(Tex_SprMeDark, TEXT("/Game/UI/PixelArt/T_Spr_MeDark.T_Spr_MeDark"));
	TryLoadPixelTexture(Tex_SprLi, TEXT("/Game/UI/PixelArt/T_Spr_Li.T_Spr_Li"));
	TryLoadPixelTexture(Tex_SprZhang, TEXT("/Game/UI/PixelArt/T_Spr_Zhang.T_Spr_Zhang"));
	TryLoadPixelTexture(Tex_SprChen, TEXT("/Game/UI/PixelArt/T_Spr_Chen.T_Spr_Chen"));
	TryLoadPixelTexture(Tex_SprBoss, TEXT("/Game/UI/PixelArt/T_Spr_Boss.T_Spr_Boss"));
	TryLoadPixelTexture(Tex_SprHR, TEXT("/Game/UI/PixelArt/T_Spr_HR.T_Spr_HR"));
	TryLoadPixelTexture(Tex_IconSan, TEXT("/Game/UI/PixelArt/T_Icon_San.T_Icon_San"));
	TryLoadPixelTexture(Tex_IconBlame, TEXT("/Game/UI/PixelArt/T_Icon_Blame.T_Icon_Blame"));
	TryLoadPixelTexture(Tex_IconKPI, TEXT("/Game/UI/PixelArt/T_Icon_KPI.T_Icon_KPI"));

	// 自动加载全部 14 张 Aseprite GBA 9-Slice 漫画 UI 套件贴图
	TryLoadPixelTexture(Tex_UIDialogFrame, TEXT("/Game/UI/PixelArt/T_UI_DialogFrame.T_UI_DialogFrame"));
	TryLoadPixelTexture(Tex_UIPortraitNormal, TEXT("/Game/UI/PixelArt/T_UI_PortraitBox_Normal.T_UI_PortraitBox_Normal"));
	TryLoadPixelTexture(Tex_UIPortraitBoss, TEXT("/Game/UI/PixelArt/T_UI_PortraitBox_Boss.T_UI_PortraitBox_Boss"));
	TryLoadPixelTexture(Tex_UIPortraitDark, TEXT("/Game/UI/PixelArt/T_UI_PortraitBox_Dark.T_UI_PortraitBox_Dark"));
	TryLoadPixelTexture(Tex_UICardFront, TEXT("/Game/UI/PixelArt/T_UI_CardFront.T_UI_CardFront"));
	TryLoadPixelTexture(Tex_UICardBack, TEXT("/Game/UI/PixelArt/T_UI_CardBack.T_UI_CardBack"));
	TryLoadPixelTexture(Tex_UIBubbleLight, TEXT("/Game/UI/PixelArt/T_UI_BubbleLight.T_UI_BubbleLight"));
	TryLoadPixelTexture(Tex_UIBubbleDark, TEXT("/Game/UI/PixelArt/T_UI_BubbleDark.T_UI_BubbleDark"));
	TryLoadPixelTexture(Tex_UIKeycapNormal, TEXT("/Game/UI/PixelArt/T_UI_KeycapNormal.T_UI_KeycapNormal"));
	TryLoadPixelTexture(Tex_UIKeycapDark, TEXT("/Game/UI/PixelArt/T_UI_KeycapDark.T_UI_KeycapDark"));
	TryLoadPixelTexture(Tex_UIBadgeNormal, TEXT("/Game/UI/PixelArt/T_UI_BadgeNormal.T_UI_BadgeNormal"));
	TryLoadPixelTexture(Tex_UIBadgeTarget, TEXT("/Game/UI/PixelArt/T_UI_BadgeTarget.T_UI_BadgeTarget"));
	TryLoadPixelTexture(Tex_UIEndCard, TEXT("/Game/UI/PixelArt/T_UI_EndCard.T_UI_EndCard"));
	TryLoadPixelTexture(Tex_UIEndCardSafe, TEXT("/Game/UI/PixelArt/T_UI_EndCardSafe.T_UI_EndCardSafe"));

	if (!PixelFontAsset)
	{
		PixelFontAsset = LoadObject<UObject>(nullptr, TEXT("/Game/UI/Fonts/Font_ShiftPixel.Font_ShiftPixel"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!PixelFontAsset)
	{
		PixelFontAsset = LoadObject<UObject>(nullptr, TEXT("/Game/UI/Fonts/F_ShiftPixel.F_ShiftPixel"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!PixelFontAsset)
	{
		PixelFontAsset = LoadObject<UObject>(nullptr, TEXT("/Game/UI/Fonts/F_ShiftPixel_Font.F_ShiftPixel_Font"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

void UShiftMainWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 1. 确保像素贴图与像素字体就绪，并为全量文本应用像素字体与投影样式
	EnsurePixelAssetsLoaded();
	ApplyHUDTextStyles();

	// 初始化顶栏属性图标（24x24 清晰适配顶栏高度）
	ShiftMainUIInternal::ApplyCrispImage(Img_IconSan, Tex_IconSan, FVector2D(24.0f, 24.0f));
	ShiftMainUIInternal::ApplyCrispImage(Img_IconEnergy, Tex_IconSan, FVector2D(24.0f, 24.0f));
	ShiftMainUIInternal::ApplyCrispImage(Img_IconBlame, Tex_IconBlame, FVector2D(24.0f, 24.0f));
	ShiftMainUIInternal::ApplyCrispImage(Img_IconKPI, Tex_IconKPI, FVector2D(24.0f, 24.0f));

	// 适度扩容中央法庭式对话框与模态框容器，使 128x128 2x 整数倍率 GBA 大立绘舒展不挤占对白区
	if (Panel_EventBox)
	{
		if (UCanvasPanelSlot* EventCanvasSlot = Cast<UCanvasPanelSlot>(Panel_EventBox->Slot))
		{
			const FVector2D CurSize = EventCanvasSlot->GetSize();
			EventCanvasSlot->SetSize(FVector2D(FMath::Max(CurSize.X, 840.0f), FMath::Max(CurSize.Y, 312.0f)));
		}
	}
	if (Panel_InteractionBox)
	{
		if (UCanvasPanelSlot* InterCanvasSlot = Cast<UCanvasPanelSlot>(Panel_InteractionBox->Slot))
		{
			const FVector2D CurSize = InterCanvasSlot->GetSize();
			InterCanvasSlot->SetSize(FVector2D(FMath::Max(CurSize.X, 860.0f), FMath::Max(CurSize.Y, 404.0f)));
		}
	}
	if (Size_ModalBox)
	{
		Size_ModalBox->SetWidthOverride(720.0f);
	}

	// 初始化拖拽角标默认隐藏与文案
	if (Txt_DropBadge)
	{
		Txt_DropBadge->SetText(FText::FromString(TEXT("松手发送 ▲")));
		Txt_DropBadge->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		ShiftPixelStyle::ApplyPixelTextStyle(Txt_DropBadge, PixelFontAsset, 12.0f, FVector2D::ZeroVector);
	}
	if (Panel_DropBadge)
	{
		Panel_DropBadge->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 初始化腹黑全屏空心 4px 红框（内部完全透明以透出后方 3D 工位舞台）
	if (Border_DarkModeFrame)
	{
		FSlateBrush HollowFrameBrush;
		HollowFrameBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		HollowFrameBrush.TintColor = FSlateColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		HollowFrameBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		HollowFrameBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::Red());
		HollowFrameBrush.OutlineSettings.Width = 4.0f;
		HollowFrameBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		HollowFrameBrush.OutlineSettings.bUseBrushTransparency = false;
		Border_DarkModeFrame->SetBrush(HollowFrameBrush);
		Border_DarkModeFrame->SetBrushColor(FLinearColor::White);
		Border_DarkModeFrame->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 2. 订阅核心状态机广播
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->OnStateChanged.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemStateChanged);
		Subsystem->OnFaceModeChanged.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFaceModeChanged);
		Subsystem->OnFeedbackTriggered.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFeedback);
	}

	// 3. 自动绑定 6 个交互按钮点击回调
	if (Btn_KeepOption)
	{
		Btn_KeepOption->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnKeepOptionClicked);
	}
	if (Btn_ShiftOption)
	{
		Btn_ShiftOption->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnShiftOptionClicked);
	}
	if (Btn_ConfirmResult)
	{
		Btn_ConfirmResult->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnConfirmResultClicked);
	}
	if (Btn_EndPhase)
	{
		Btn_EndPhase->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnEndPhaseClicked);
	}
	if (Btn_ShiftToggle)
	{
		Btn_ShiftToggle->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnShiftButtonClicked);
	}
	if (Btn_ModalConfirm)
	{
		Btn_ModalConfirm->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnModalConfirmClicked);
	}

	if (Txt_BotTips)
	{
		Txt_BotTips->SetText(FText::FromString(ShiftMainUIInternal::SanitizePixelString(Txt_BotTips->GetText().ToString())));
	}
	if (Txt_ActionEcho)
	{
		Txt_ActionEcho->SetText(FText::GetEmpty());
		Txt_ActionEcho->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Lime()));
	}

	// 4. 首次全量刷新
	RefreshAllUI();
}

void UShiftMainWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EchoClearTimerHandle);
		World->GetTimerManager().ClearTimer(StageShakeTimerHandle);
	}
	ResetStageShake();

	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->OnStateChanged.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemStateChanged);
		Subsystem->OnFaceModeChanged.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFaceModeChanged);
		Subsystem->OnFeedbackTriggered.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFeedback);
	}

	if (Btn_KeepOption)
	{
		Btn_KeepOption->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnKeepOptionClicked);
	}
	if (Btn_ShiftOption)
	{
		Btn_ShiftOption->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnShiftOptionClicked);
	}
	if (Btn_ConfirmResult)
	{
		Btn_ConfirmResult->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnConfirmResultClicked);
	}
	if (Btn_EndPhase)
	{
		Btn_EndPhase->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnEndPhaseClicked);
	}
	if (Btn_ShiftToggle)
	{
		Btn_ShiftToggle->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnShiftButtonClicked);
	}
	if (Btn_ModalConfirm)
	{
		Btn_ModalConfirm->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnModalConfirmClicked);
	}

	Super::NativeDestruct();
}

void UShiftMainWidget::ApplyHUDTextStyles()
{
	const FVector2D SmShadow(1.0f, 1.0f);
	const FVector2D MdShadow(1.5f, 1.5f);
	const FVector2D LgShadow(2.0f, 2.0f);

	// TopBar
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_Energy, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_Blame, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_KPI, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftClock, PixelFontAsset, 13.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftPhase, PixelFontAsset, 11.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ColleagueLi, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ColleagueZhang, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ColleagueChen, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_TargetTagLi, PixelFontAsset, 11.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_TargetTagZhang, PixelFontAsset, 11.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_TargetTagChen, PixelFontAsset, 11.0f, SmShadow);

	// Stage EventBox
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventSpeaker, PixelFontAsset, 15.0f, LgShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventSpeakerRole, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventType, PixelFontAsset, 12.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventDialogue, PixelFontAsset, 15.0f, LgShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventReaction, PixelFontAsset, 13.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventStatus, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventPhaseInfo, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_DropBadge, PixelFontAsset, 12.0f, FVector2D::ZeroVector);

	// InteractionBox
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ResponderName, PixelFontAsset, 14.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_NpcReply, PixelFontAsset, 14.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ChoiceHint, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_KeepKeyTag, PixelFontAsset, 11.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_KeepOptionSay, PixelFontAsset, 12.5f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftKeyTag, PixelFontAsset, 11.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftOptionSay, PixelFontAsset, 12.5f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ResultDetail, PixelFontAsset, 13.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ResultContinueHint, PixelFontAsset, 12.0f, MdShadow);

	// Hand & EndPhase Action Card
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EndPhaseIcon, PixelFontAsset, 15.0f, LgShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EndPhaseLabel, PixelFontAsset, 13.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EndPhaseSub, PixelFontAsset, 11.0f, SmShadow);

	// BotBar
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftKeycap, PixelFontAsset, 13.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_BotTips, PixelFontAsset, 12.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ActionEcho, PixelFontAsset, 12.0f, MdShadow);

	// Modal Overlay
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ModalTitle, PixelFontAsset, 20.0f, LgShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ModalBody, PixelFontAsset, 14.0f, MdShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ModalFooter, PixelFontAsset, 13.0f, MdShadow);

	// 多行像素中文行距统一舒展为 1.28f，避免上下字行粘连
	UTextBlock* MultiLineBlocks[] = {
		Txt_EventDialogue,
		Txt_EventReaction,
		Txt_NpcReply,
		Txt_KeepOptionSay,
		Txt_ShiftOptionSay,
		Txt_ResultDetail,
		Txt_EndPhaseSub,
		Txt_ModalBody
	};
	for (UTextBlock* BlockWidget : MultiLineBlocks)
	{
		if (BlockWidget)
		{
			BlockWidget->SetLineHeightPercentage(1.28f);
		}
	}
}

void UShiftMainWidget::RefreshAllUI()
{
	using namespace ShiftMainUIInternal;

	UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!Subsystem)
	{
		return;
	}

	EnsurePixelAssetsLoaded();

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const FShiftStateAttribute& Attr = Subsystem->GetPlayerAttributes();

	const int32 MaxEnergy = FMath::Max(1, GameData ? GameData->MaxAttributes.Energy : 8);
	const int32 MaxBlame = FMath::Max(1, GameData ? GameData->MaxAttributes.Blame : 8);
	const int32 MaxKPI = FMath::Max(1, GameData ? GameData->MaxAttributes.KPI : 10);
	const int32 MaxPhases = FMath::Max(1, GameData ? GameData->MaxPhaseOneDay : 4);
	const int32 CurPhase = Subsystem->GetPhaseIndex();

	// ==================== 1. 顶栏三维分段像素条、班次钟与三位同事像素徽章 ====================
	const bool bLowEnergy = (Attr.Energy <= 2);
	const bool bHighBlame = (Attr.Blame >= FMath::Max(1, MaxBlame - 2));

	if (Txt_Energy)
	{
		Txt_Energy->SetText(FText::FromString(FString::Printf(TEXT("精力 %d/%d"), Attr.Energy, MaxEnergy)));
		Txt_Energy->SetColorAndOpacity(FSlateColor(bLowEnergy ? ShiftPixelStyle::Red() : ShiftPixelStyle::White()));
	}
	if (Txt_Blame)
	{
		Txt_Blame->SetText(FText::FromString(FString::Printf(TEXT("黑锅 %d/%d"), Attr.Blame, MaxBlame)));
		Txt_Blame->SetColorAndOpacity(FSlateColor(bHighBlame ? ShiftPixelStyle::Red() : ShiftPixelStyle::White()));
	}
	if (Txt_KPI)
	{
		Txt_KPI->SetText(FText::FromString(FString::Printf(TEXT("今日KPI %d/%d"), Attr.KPI, MaxKPI)));
		Txt_KPI->SetColorAndOpacity(FSlateColor(Attr.KPI >= MaxKPI ? ShiftPixelStyle::Lime() : ShiftPixelStyle::White()));
	}

	ApplyCrispImage(Img_IconSan, Tex_IconSan, FVector2D(24.0f, 24.0f));
	ApplyCrispImage(Img_IconEnergy, Tex_IconSan, FVector2D(24.0f, 24.0f));
	ApplyCrispImage(Img_IconBlame, Tex_IconBlame, FVector2D(24.0f, 24.0f));
	ApplyCrispImage(Img_IconKPI, Tex_IconKPI, FVector2D(24.0f, 24.0f));

	if (Box_EnergyBar)
	{
		const FLinearColor ActiveEnergyColor = bLowEnergy ? ShiftPixelStyle::Red() : ShiftPixelStyle::Sky();
		TArray<FLinearColor> EnergySegments;
		EnergySegments.Reserve(MaxEnergy);
		for (int32 SegIdx = 0; SegIdx < MaxEnergy; ++SegIdx)
		{
			EnergySegments.Add(SegIdx < Attr.Energy ? ActiveEnergyColor : ShiftPixelStyle::BarTrackBg());
		}
		PopulatePixelBar(Box_EnergyBar, EnergySegments, FVector2D(14.0f, 14.0f));
	}

	if (Box_BlameBar)
	{
		const FLinearColor ActiveBlameColor = bHighBlame ? ShiftPixelStyle::Red() : ShiftPixelStyle::Orange();
		TArray<FLinearColor> BlameSegments;
		BlameSegments.Reserve(MaxBlame);
		for (int32 SegIdx = 0; SegIdx < MaxBlame; ++SegIdx)
		{
			BlameSegments.Add(SegIdx < Attr.Blame ? ActiveBlameColor : ShiftPixelStyle::BarTrackBg());
		}
		PopulatePixelBar(Box_BlameBar, BlameSegments, FVector2D(14.0f, 14.0f));
	}

	if (Box_KPIBar)
	{
		TArray<FLinearColor> KPISegments;
		KPISegments.Reserve(MaxKPI);
		for (int32 SegIdx = 0; SegIdx < MaxKPI; ++SegIdx)
		{
			KPISegments.Add(SegIdx < Attr.KPI ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BarTrackBg());
		}
		PopulatePixelBar(Box_KPIBar, KPISegments, FVector2D(14.0f, 14.0f));
	}

	if (Txt_ShiftClock)
	{
		if (Txt_ShiftPhase || Box_PhaseDots)
		{
			Txt_ShiftClock->SetText(FText::FromString(FString::Printf(
				TEXT("%s · %s"),
				*Subsystem->GetDayNameText().ToString(),
				*Subsystem->GetPhaseTimeText().ToString())));
		}
		else
		{
			const FString AttitudeTag = Subsystem->IsDarkFaceMode() ? TEXT("[里·甩锅态]") : TEXT("[表·认怂态]");
			Txt_ShiftClock->SetText(FText::FromString(FString::Printf(
				TEXT("%s · %s  %s"),
				*Subsystem->GetDayNameText().ToString(),
				*Subsystem->GetPhaseTimeText().ToString(),
				*AttitudeTag)));
		}
		Txt_ShiftClock->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Yellow()));
	}

	if (Txt_ShiftPhase)
	{
		const FString AttitudeStr = Subsystem->IsDarkFaceMode() ? TEXT("[腹黑] 甩锅态") : TEXT("[老实] 认怂态");
		Txt_ShiftPhase->SetText(FText::FromString(AttitudeStr));
		Txt_ShiftPhase->SetColorAndOpacity(FSlateColor(
			Subsystem->IsDarkFaceMode() ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::Sky()));
	}

	if (Box_PhaseDots)
	{
		TArray<FLinearColor> PhaseDotColors;
		PhaseDotColors.Reserve(MaxPhases);
		for (int32 PhaseIdx = 0; PhaseIdx < MaxPhases; ++PhaseIdx)
		{
			if (PhaseIdx < CurPhase)
			{
				PhaseDotColors.Add(ShiftPixelStyle::Green());
			}
			else if (PhaseIdx == CurPhase)
			{
				PhaseDotColors.Add(ShiftPixelStyle::Yellow());
			}
			else
			{
				PhaseDotColors.Add(ShiftPixelStyle::Dim());
			}
		}
		PopulatePixelBar(Box_PhaseDots, PhaseDotColors, FVector2D(12.0f, 8.0f));
	}

	// ==================== 2. 中央常态事件框 (HandReady 显示且接收拖拽) ====================
	if (Panel_EventBox)
	{
		Panel_EventBox->SetVisibility(FlowState == EShiftFlowState::HandReady
			? ESlateVisibility::Visible
			: ESlateVisibility::Collapsed);
	}
	UpdateEventBoxDropHighlight(bIsDropZoneHovered);

	const FShiftEventDefinition& CurrentEvent = Subsystem->GetCurrentEvent();
	const FString EventTypeTagStr = GetEventTypeShortTag(CurrentEvent.EventType);

	if (Border_EventTypeTag)
	{
		switch (CurrentEvent.EventType)
		{
		case EShiftEventType::TypeA:
			Border_EventTypeTag->SetBrushColor(ShiftPixelStyle::Yellow());
			break;
		case EShiftEventType::TypeB:
			Border_EventTypeTag->SetBrushColor(ShiftPixelStyle::Orange());
			break;
		case EShiftEventType::TypeC:
		default:
			Border_EventTypeTag->SetBrushColor(ShiftPixelStyle::Muted());
			break;
		}
	}

	if (Txt_EventType)
	{
		if (Border_EventTypeTag)
		{
			Txt_EventType->SetText(FText::FromString(EventTypeTagStr));
			const bool bIsOrangeWhiteTag = (CurrentEvent.EventType == EShiftEventType::TypeB);
			Txt_EventType->SetColorAndOpacity(FSlateColor(
				bIsOrangeWhiteTag ? ShiftPixelStyle::PureWhite() : ShiftPixelStyle::InkDark()));
			ShiftPixelStyle::ApplyPixelTextStyle(
				Txt_EventType,
				PixelFontAsset,
				12.0f,
				bIsOrangeWhiteTag ? FVector2D(1.5f, 1.5f) : FVector2D::ZeroVector);
		}
		else
		{
			const FString RawDeltaStr = FormatAttrDeltaCompact(CurrentEvent.RawPunish);
			Txt_EventType->SetText(FText::FromString(FString::Printf(
				TEXT("【%s】 （硬扛结算：%s）"),
				*EventTypeTagStr,
				*RawDeltaStr)));
			Txt_EventType->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Yellow()));
		}
	}

	if (Txt_EventSpeaker)
	{
		if (Txt_EventSpeakerRole)
		{
			Txt_EventSpeaker->SetText(CurrentEvent.SpeakerName);
		}
		else
		{
			const FString SpeakerStr = CurrentEvent.SpeakerRole.IsEmpty()
				? CurrentEvent.SpeakerName.ToString()
				: FString::Printf(TEXT("%s · %s"), *CurrentEvent.SpeakerName.ToString(), *CurrentEvent.SpeakerRole.ToString());
			Txt_EventSpeaker->SetText(FText::FromString(SpeakerStr));
		}
		Txt_EventSpeaker->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Yellow()));
	}

	if (Txt_EventSpeakerRole)
	{
		if (CurrentEvent.SpeakerRole.IsEmpty())
		{
			Txt_EventSpeakerRole->SetText(FText::GetEmpty());
			Txt_EventSpeakerRole->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Txt_EventSpeakerRole->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Txt_EventSpeakerRole->SetText(FText::FromString(FString::Printf(TEXT("· %s"), *CurrentEvent.SpeakerRole.ToString())));
			Txt_EventSpeakerRole->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
		}
	}

	UTexture2D* EventSpeakerTex = ResolveSpeakerAvatarTexture(
		CurrentEvent.SpeakerName.ToString(),
		CurrentEvent.SpeakerRole.ToString(),
		CurrentEvent.EventType);
	UTexture2D* EventPortraitBoxTex = ResolveSpeakerPortraitFrameTexture(
		CurrentEvent.SpeakerName.ToString(),
		CurrentEvent.SpeakerRole.ToString(),
		CurrentEvent.EventType,
		EventSpeakerTex);
	ApplyPortraitBoxPair(
		Border_EventAvatarFrame,
		Border_EventAvatarBg,
		EventPortraitBoxTex,
		ShiftPixelStyle::SlotDarkBg(),
		FMargin(6.0f),
		FMargin(8.0f, 7.0f));
	ApplyCrispImage(Img_EventAvatar, EventSpeakerTex, FVector2D(128.0f, 128.0f));

	if (Txt_EventDialogue)
	{
		Txt_EventDialogue->SetText(FText::FromString(SanitizePixelString(CurrentEvent.DialogueText.ToString())));
		Txt_EventDialogue->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::White()));
	}

	if (Txt_EventReaction)
	{
		const FText& Reaction = Subsystem->GetEventReactionText();
		if (Reaction.IsEmpty())
		{
			Txt_EventReaction->SetText(FText::GetEmpty());
			Txt_EventReaction->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			const FString CleanReactionStr = SanitizePixelString(Reaction.ToString());
			const FString PrefixedStr = CleanReactionStr.StartsWith(TEXT(">>"))
				? CleanReactionStr
				: FString::Printf(TEXT(">> %s"), *CleanReactionStr);
			Txt_EventReaction->SetText(FText::FromString(PrefixedStr));
			Txt_EventReaction->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Txt_EventReaction->SetColorAndOpacity(FSlateColor(
				Subsystem->IsEventReactionBad()
					? ShiftPixelStyle::Orange()
					: ShiftPixelStyle::Lime()));
		}
	}

	if (Txt_EventStatus)
	{
		const bool bResolved = Subsystem->IsPhaseResolved();
		Txt_EventStatus->SetText(bResolved
			? FText::FromString(TEXT("[OK] 已应对，可继续拖牌或点击【下一阶段】[Space]"))
			: FText::FromString(TEXT("▲ 拖拽切题手牌至此处出牌，或点击【硬扛摸鱼】[Space]")));
		Txt_EventStatus->SetColorAndOpacity(FSlateColor(
			bResolved ? ShiftPixelStyle::Lime() : ShiftPixelStyle::Yellow()));
	}

	if (Txt_EventPhaseInfo)
	{
		Txt_EventPhaseInfo->SetText(FText::FromString(FString::Printf(
			TEXT("%s (%d/%d)"),
			*Subsystem->GetPhaseTimeText().ToString(),
			CurPhase + 1,
			MaxPhases)));
		Txt_EventPhaseInfo->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
	}

	// ==================== 3. 中央二段交锋抉择与揭晓面板 ====================
	const bool bInInteraction = (FlowState == EShiftFlowState::ShiftChoosing || FlowState == EShiftFlowState::ShiftResult);
	if (Panel_InteractionBox)
	{
		Panel_InteractionBox->SetVisibility(bInInteraction
			? ESlateVisibility::Visible
			: ESlateVisibility::Collapsed);
	}

	if (bInInteraction)
	{
		ApplyFramedPanelTriple(
			Border_InterShadow,
			Border_InterFrame,
			Border_InterBg,
			Tex_UIDialogFrame,
			FMargin(0.25f),
			ShiftPixelStyle::PanelBg(),
			FMargin(20.0f, 16.0f, 22.0f, 18.0f));

		const FShiftChoiceTimeInteraction& Inter = Subsystem->GetActiveInteraction();
		const FText& EffectiveSpeaker = !Inter.CurrentBranch.ResponderName.IsEmpty()
			? Inter.CurrentBranch.ResponderName
			: CurrentEvent.SpeakerName;

		UTexture2D* ResponderTex = ResolveSpeakerAvatarTexture(
			EffectiveSpeaker.ToString(),
			CurrentEvent.SpeakerRole.ToString(),
			CurrentEvent.EventType);
		UTexture2D* RespPortraitBoxTex = ResolveSpeakerPortraitFrameTexture(
			EffectiveSpeaker.ToString(),
			CurrentEvent.SpeakerRole.ToString(),
			CurrentEvent.EventType,
			ResponderTex);
		ApplyPortraitBoxPair(
			Border_RespAvatarFrame,
			Border_RespAvatarBg,
			RespPortraitBoxTex,
			ShiftPixelStyle::SlotDarkBg(),
			FMargin(6.0f),
			FMargin(5.0f));
		ApplyCrispImage(Img_ResponderAvatar, ResponderTex, FVector2D(128.0f, 128.0f));

		ApplySpeechBubblePair(
			Border_NpcBubbleFrame,
			Border_NpcBubble,
			Tex_UIBubbleLight,
			ShiftPixelStyle::BubbleFrontBg(),
			FMargin(12.0f, 8.0f, 12.0f, 10.0f));

		if (Txt_ResponderName)
		{
			const bool bSpeakerOnWhite = IsWidgetInsideAncestor(Txt_ResponderName, Border_NpcBubble);
			Txt_ResponderName->SetText(FText::FromString(FString::Printf(TEXT("%s："), *EffectiveSpeaker.ToString())));
			Txt_ResponderName->SetColorAndOpacity(FSlateColor(
				bSpeakerOnWhite ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::Yellow()));
			ShiftPixelStyle::ApplyPixelTextStyle(
				Txt_ResponderName,
				PixelFontAsset,
				14.0f,
				bSpeakerOnWhite ? FVector2D::ZeroVector : FVector2D(1.5f, 1.5f));
		}

		if (Txt_NpcReply)
		{
			const bool bReplyOnWhite = (Border_NpcBubble != nullptr) || IsWidgetInsideAncestor(Txt_NpcReply, Border_NpcBubble);
			Txt_NpcReply->SetText(FText::FromString(SanitizePixelString(Inter.CurrentBranch.ReplyText.ToString())));
			Txt_NpcReply->SetColorAndOpacity(FSlateColor(
				bReplyOnWhite ? ShiftPixelStyle::BubbleInk() : ShiftPixelStyle::White()));
			ShiftPixelStyle::ApplyPixelTextStyle(
				Txt_NpcReply,
				PixelFontAsset,
				14.0f,
				bReplyOnWhite ? FVector2D::ZeroVector : FVector2D(1.5f, 1.5f));
		}

		const bool bIsChoosing = (FlowState == EShiftFlowState::ShiftChoosing);
		if (Txt_ChoiceHint)
		{
			Txt_ChoiceHint->SetVisibility(bIsChoosing
				? ESlateVisibility::SelfHitTestInvisible
				: ESlateVisibility::Collapsed);
			Txt_ChoiceHint->SetText(FText::FromString(TEXT("察言观色：只看对方神态台词，决定是否【SHIFT 当场变脸】！")));
			Txt_ChoiceHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
		}

		if (Panel_ChoiceButtons)
		{
			Panel_ChoiceButtons->SetVisibility(bIsChoosing
				? ESlateVisibility::SelfHitTestInvisible
				: ESlateVisibility::Collapsed);
		}

		if (Border_KeepOptionBg)
		{
			Border_KeepOptionBg->SetBrushColor(ShiftPixelStyle::KeepOptBg());
		}
		if (Border_KeepKeyChip)
		{
			Border_KeepKeyChip->SetBrushColor(ShiftPixelStyle::Sky());
		}
		if (Border_ShiftOptionBg)
		{
			Border_ShiftOptionBg->SetBrushColor(ShiftPixelStyle::ShiftOptBg());
		}
		if (Border_ShiftKeyChip)
		{
			Border_ShiftKeyChip->SetBrushColor(ShiftPixelStyle::Red());
		}

		const FShiftReplyChoice& KeepOpt = Inter.CurrentBranch.KeepOption;
		const FString KeepHeaderStr = SanitizePixelString(!KeepOpt.ChoiceLabel.IsEmpty()
			? KeepOpt.ChoiceLabel.ToString()
			: FString(TEXT("顺着原话接 [Space]")));
		const FString KeepSayClean = SanitizePixelString(KeepOpt.PlayerSay.ToString());
		if (Txt_KeepKeyTag)
		{
			Txt_KeepKeyTag->SetText(FText::FromString(KeepHeaderStr));
			Txt_KeepKeyTag->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		}
		if (Txt_KeepOptionSay)
		{
			if (Txt_KeepKeyTag)
			{
				const FString SayLine = !KeepSayClean.IsEmpty()
					? FString::Printf(TEXT("「%s」"), *KeepSayClean)
					: KeepHeaderStr;
				Txt_KeepOptionSay->SetText(FText::FromString(SayLine));
			}
			else if (!KeepSayClean.IsEmpty())
			{
				Txt_KeepOptionSay->SetText(FText::FromString(FString::Printf(
					TEXT("> %s [Space]\n「%s」"),
					*KeepHeaderStr,
					*KeepSayClean)));
			}
			else
			{
				Txt_KeepOptionSay->SetText(FText::FromString(KeepHeaderStr));
			}
			Txt_KeepOptionSay->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::White()));
		}

		const FShiftReplyChoice& ShiftOpt = Inter.CurrentBranch.ShiftOption;
		const FString ShiftHeaderStr = SanitizePixelString(!ShiftOpt.ChoiceLabel.IsEmpty()
			? ShiftOpt.ChoiceLabel.ToString()
			: FString(TEXT("SHIFT 当场变脸！")));
		const FString ShiftSayClean = SanitizePixelString(ShiftOpt.PlayerSay.ToString());
		if (Txt_ShiftKeyTag)
		{
			Txt_ShiftKeyTag->SetText(FText::FromString(ShiftHeaderStr));
			Txt_ShiftKeyTag->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		}
		if (Txt_ShiftOptionSay)
		{
			if (Txt_ShiftKeyTag)
			{
				const FString SayLine = !ShiftSayClean.IsEmpty()
					? FString::Printf(TEXT("「%s」"), *ShiftSayClean)
					: ShiftHeaderStr;
				Txt_ShiftOptionSay->SetText(FText::FromString(SayLine));
			}
			else if (!ShiftSayClean.IsEmpty())
			{
				Txt_ShiftOptionSay->SetText(FText::FromString(FString::Printf(
					TEXT("[变脸!] %s [Shift]\n「%s」"),
					*ShiftHeaderStr,
					*ShiftSayClean)));
			}
			else
			{
				Txt_ShiftOptionSay->SetText(FText::FromString(ShiftHeaderStr));
			}
			Txt_ShiftOptionSay->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::QuotePink()));
		}

		const bool bIsResult = (FlowState == EShiftFlowState::ShiftResult);
		if (Panel_ResultReveal)
		{
			Panel_ResultReveal->SetVisibility(bIsResult
				? ESlateVisibility::SelfHitTestInvisible
				: ESlateVisibility::Collapsed);
		}

		if (bIsResult)
		{
			const FShiftReplyChoice& Chosen = Inter.ChosenResult;
			const bool bShifted = Inter.bChoseShiftFace;

			ApplyPortraitBoxPair(
				Border_PlayerAvatarFrame,
				Border_PlayerAvatarBg,
				bShifted ? Tex_UIPortraitDark.Get() : Tex_UIPortraitNormal.Get(),
				bShifted ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::SlotDarkBg(),
				FMargin(6.0f),
				FMargin(5.0f));
			ApplyCrispImage(
				Img_PlayerAvatar,
				bShifted ? Tex_SprMeDark.Get() : Tex_SprMe.Get(),
				FVector2D(128.0f, 128.0f));

			ApplySpeechBubblePair(
				Border_RevealBubbleFrame,
				Border_RevealBubble,
				bShifted ? Tex_UIBubbleDark.Get() : Tex_UIBubbleLight.Get(),
				bShifted ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::CardFrontBg(),
				FMargin(12.0f, 8.0f, 12.0f, 10.0f));

			RebuildResultDeltaChips(Chosen);

			if (Txt_ResultDetail)
			{
				const FString ChosenSayClean = SanitizePixelString(Chosen.PlayerSay.ToString());
				const FString ChosenResClean = SanitizePixelString(Chosen.ResultSummary.ToString());
				FString DetailStr;
				if (Box_ResultChips)
				{
					DetailStr = FString::Printf(
						TEXT("你（%s）：「%s」\n%s"),
						bShifted ? TEXT("当场变脸!") : TEXT("顺着说"),
						*ChosenSayClean,
						*ChosenResClean);
				}
				else
				{
					FString ColleagueDeltaPart;
					if (Chosen.ColleagueId != EShiftColleagueId::None && Chosen.ColleagueBlameChange != 0)
					{
						FShiftColleagueDefinition ColDef;
						const FString ColName = (GameData && GameData->GetColleagueDefinition(Chosen.ColleagueId, ColDef) && !ColDef.ShortName.IsEmpty())
							? ColDef.ShortName.ToString()
							: GetColleagueFallbackShortName(Chosen.ColleagueId);
						ColleagueDeltaPart = FString::Printf(TEXT("，%s锅%+d"), *ColName, Chosen.ColleagueBlameChange);
					}
					DetailStr = FString::Printf(
						TEXT("%s\n你：「%s」\n%s\n【二段结算：%s%s】"),
						bShifted ? TEXT("[变脸!] 当场变脸反转！") : TEXT("[顺接] 维持原态度顺着说"),
						*ChosenSayClean,
						*ChosenResClean,
						*FormatAttrDeltaCompact(Chosen.ChoiceAttribute),
						*ColleagueDeltaPart);
				}
				Txt_ResultDetail->SetText(FText::FromString(DetailStr));

				if (Border_RevealBubble)
				{
					Txt_ResultDetail->SetColorAndOpacity(FSlateColor(
						bShifted ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
					ShiftPixelStyle::ApplyPixelTextStyle(
						Txt_ResultDetail,
						PixelFontAsset,
						13.0f,
						bShifted ? FVector2D(1.5f, 1.5f) : FVector2D::ZeroVector);
					Txt_ResultDetail->SetLineHeightPercentage(1.28f);
				}
				else
				{
					Txt_ResultDetail->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::White()));
				}
			}

			if (Txt_ResultContinueHint)
			{
				Txt_ResultContinueHint->SetText(FText::FromString(TEXT(">> 点击此处或按 SHIFT / Space 继续")));
				Txt_ResultContinueHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Yellow()));
			}
		}
	}

	// ==================== 4. 底部手牌区与右侧阶段结束行动卡 ====================
	const bool bHandInteractive = (FlowState == EShiftFlowState::HandReady);
	const bool bPhaseDone = Subsystem->IsPhaseResolved();

	if (Btn_EndPhase)
	{
		Btn_EndPhase->SetIsEnabled(bHandInteractive);
	}
	if (Btn_ShiftToggle)
	{
		Btn_ShiftToggle->SetIsEnabled(bHandInteractive);
	}

	ApplyFramedPanelTriple(
		Border_EndCardShadow,
		Border_EndCardFrame,
		Border_EndCardBg,
		bPhaseDone ? Tex_UIEndCardSafe.Get() : Tex_UIEndCard.Get(),
		FMargin(0.25f, 0.20f, 0.25f, 0.20f),
		bPhaseDone ? ShiftPixelStyle::EndCardSafeBg() : ShiftPixelStyle::EndCardBg(),
		FMargin(0.0f),
		FLinearColor::White,
		ShiftPixelStyle::Black(),
		3.0f);
	if (Border_EndCardBg)
	{
		Border_EndCardBg->SetRenderOpacity(bHandInteractive ? 1.0f : 0.42f);
	}
	if (Txt_EndPhaseIcon)
	{
		const FString EndIconStr = bPhaseDone
			? (CurPhase >= MaxPhases - 1 ? TEXT("[下班]") : TEXT(">>"))
			: TEXT("[摸鱼]");
		Txt_EndPhaseIcon->SetText(FText::FromString(EndIconStr));
		Txt_EndPhaseIcon->SetColorAndOpacity(FSlateColor(bPhaseDone ? ShiftPixelStyle::Lime() : ShiftPixelStyle::Yellow()));
	}
	if (Txt_EndPhaseLabel)
	{
		if (Txt_EndPhaseSub)
		{
			Txt_EndPhaseLabel->SetText(FText::FromString(bPhaseDone ? TEXT("下一阶段") : TEXT("硬扛摸鱼")));
		}
		else
		{
			Txt_EndPhaseLabel->SetText(bPhaseDone
				? FText::FromString(TEXT("下一阶段 [Space]"))
				: FText::FromString(TEXT("硬扛摸鱼 (+1牌) [Space]")));
		}
		Txt_EndPhaseLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Yellow()));
	}
	if (Txt_EndPhaseSub)
	{
		Txt_EndPhaseSub->SetText(bPhaseDone
			? FText::FromString(TEXT("推进时间\n[Space]"))
			: FText::FromString(TEXT("硬吃后果+1牌\n[Space]")));
		Txt_EndPhaseSub->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
	}

	HoveredCardTargetColleague = EShiftColleagueId::None;
	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsDragDropping())
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
	}

	if (Box_HandArea)
	{
		Box_HandArea->ClearChildren();
		Box_HandArea->SetRenderOpacity(bHandInteractive ? 1.0f : 0.38f);
		Box_HandArea->SetVisibility(bHandInteractive
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::HitTestInvisible);

		const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
		if (!CardWidgetClass)
		{
			if (!HandCards.IsEmpty())
			{
				UE_LOG(LogShift, Warning, TEXT("UShiftMainWidget::RefreshAllUI - CardWidgetClass 未配置，请在 WBP_MainHUD 类默认值中指定 WBP_Card！"));
			}
		}
		else if (GameData)
		{
			APlayerController* OwningPC = GetOwningPlayer();
			for (int32 CardIdx = 0; CardIdx < HandCards.Num(); ++CardIdx)
			{
				FShiftCardDefinition CardDef;
				if (!GameData->GetCardDefinition(HandCards[CardIdx].CardId, CardDef))
				{
					continue;
				}

				FText UnusedFailReason;
				const bool bCanPlay = Subsystem->CanPlayCard(CardIdx, UnusedFailReason);
				const bool bRelevant = Subsystem->IsCardRelevantToCurrentEvent(CardIdx);

				UShiftCardWidget* CardWidget = OwningPC
					? CreateWidget<UShiftCardWidget>(OwningPC, CardWidgetClass)
					: CreateWidget<UShiftCardWidget>(GetWorld(), CardWidgetClass);
				if (!CardWidget)
				{
					continue;
				}

				CardWidget->SetCardFrameAssets(
					Tex_UICardFront,
					Tex_UICardBack,
					Tex_UIBubbleLight,
					Tex_UIBubbleDark,
					Tex_UIPortraitNormal,
					Tex_UIPortraitDark);
				CardWidget->SetupCardView(CardIdx, HandCards[CardIdx], CardDef, bCanPlay, bRelevant, false);

				const EShiftColleagueId CardTargetId = CardWidget->GetTargetColleagueId();
				UTexture2D* CardAvatarTex = GetColleagueAvatarTexture(CardTargetId);
				if (!CardAvatarTex)
				{
					CardAvatarTex = (Subsystem->IsDarkFaceMode() || HandCards[CardIdx].bIsFlipped)
						? Tex_SprMeDark.Get()
						: Tex_SprMe.Get();
				}
				CardWidget->SetCardVisualAssets(CardAvatarTex, PixelFontAsset);
				CardWidget->OnCardHoverTargetChanged.AddUObject(this, &UShiftMainWidget::HandleCardHoverTargetChanged);

				UPanelSlot* AddedSlot = Box_HandArea->AddChild(CardWidget);
				if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(AddedSlot))
				{
					HSlot->SetPadding(FMargin(6.0f, 0.0f));
					HSlot->SetVerticalAlignment(VAlign_Bottom);
				}
			}
		}
	}

	// 顶栏同事像素徽章与腹黑模式键帽/红框刷新
	RefreshAllColleagueBadges();
	RefreshDarkModeVisuals();

	// ==================== 5. 模态弹窗遮罩层与像素角色精灵列 ====================
	if (Panel_ModalOverlay)
	{
		Panel_ModalOverlay->SetVisibility(FlowState == EShiftFlowState::ModalPopup
			? ESlateVisibility::Visible
			: ESlateVisibility::Collapsed);
	}

	if (FlowState == EShiftFlowState::ModalPopup)
	{
		ApplyFramedPanelTriple(
			Border_ModalShadow,
			Border_ModalFrame,
			Border_ModalBg,
			Tex_UIDialogFrame,
			FMargin(0.25f),
			ShiftPixelStyle::PanelBg(),
			FMargin(28.0f, 24.0f, 30.0f, 26.0f));

		const FShiftModalData& Modal = Subsystem->GetModalData();
		if (Txt_ModalTitle)
		{
			Txt_ModalTitle->SetText(FText::FromString(SanitizePixelString(Modal.Title.ToString())));
			FLinearColor ModalTitleColor = ShiftPixelStyle::Yellow();
			if (Modal.ModalType == EShiftModalType::GameOver_Dismissal || Modal.ModalType == EShiftModalType::GameOver_Overwork)
			{
				ModalTitleColor = ShiftPixelStyle::Red();
			}
			else if (Modal.ModalType == EShiftModalType::ColleagueBoom)
			{
				ModalTitleColor = ShiftPixelStyle::Orange();
			}
			else if (Modal.ModalType == EShiftModalType::Victory)
			{
				ModalTitleColor = ShiftPixelStyle::Lime();
			}
			Txt_ModalTitle->SetColorAndOpacity(FSlateColor(ModalTitleColor));
		}

		RebuildModalSprites(Modal);

		if (Txt_ModalBody)
		{
			TArray<FString> Lines;
			for (const FText& Line : Modal.BodyText)
			{
				Lines.Add(SanitizePixelString(Line.ToString()));
			}
			Txt_ModalBody->SetText(FText::FromString(FString::Join(Lines, TEXT("\n\n"))));
			Txt_ModalBody->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::White()));
		}

		if (Txt_ModalFooter)
		{
			FString FooterClean = SanitizePixelString(Modal.FooterPrompt.ToString());
			FooterClean.TrimStartAndEndInline();
			while (FooterClean.StartsWith(TEXT(">")))
			{
				FooterClean.RightChopInline(1, EAllowShrinking::No);
				FooterClean.TrimStartInline();
			}
			const FString FooterText = FooterClean.IsEmpty()
				? FString(TEXT(">> 按 SHIFT 或点击继续"))
				: FString::Printf(TEXT(">> %s"), *FooterClean);
			Txt_ModalFooter->SetText(FText::FromString(FooterText));
			Txt_ModalFooter->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Yellow()));
		}
	}
}

void UShiftMainWidget::RefreshDarkModeVisuals()
{
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	const bool bIsDarkMode = Subsystem && Subsystem->IsDarkFaceMode();

	if (Border_DarkModeFrame)
	{
		Border_DarkModeFrame->SetVisibility(bIsDarkMode
			? ESlateVisibility::HitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	UTexture2D* ActiveKeycapTex = bIsDarkMode ? Tex_UIKeycapDark.Get() : Tex_UIKeycapNormal.Get();
	const FMargin KeycapSliceMargin(0.1875f, 0.25f, 0.1875f, 0.25f);
	const FLinearColor FallbackKeyNormal = bIsDarkMode ? ShiftPixelStyle::Yellow() : ShiftPixelStyle::White();

	if (ActiveKeycapTex)
	{
		if (Size_ShiftKeycap)
		{
			Size_ShiftKeycap->SetWidthOverride(176.0f);
			Size_ShiftKeycap->SetHeightOverride(38.0f);
		}
		if (Border_ShiftKeyBevel)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_ShiftKeyBevel, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			Border_ShiftKeyBevel->SetPadding(FMargin(0.0f));
		}

		if (Btn_ShiftToggle)
		{
			if (Border_ShiftKeycap)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(Border_ShiftKeycap, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				Border_ShiftKeycap->SetPadding(FMargin(0.0f));
				Border_ShiftKeycap->SetRenderTranslation(FVector2D::ZeroVector);
			}
			ShiftPixelStyle::ApplyNineSliceButton(
				Btn_ShiftToggle,
				ActiveKeycapTex,
				KeycapSliceMargin,
				FallbackKeyNormal,
				ShiftPixelStyle::Yellow(),
				ShiftPixelStyle::Muted());

			FButtonStyle KeyStyle = Btn_ShiftToggle->GetStyle();
			KeyStyle.SetNormalPadding(FMargin(8.0f, bIsDarkMode ? 3.0f : 1.0f, 8.0f, bIsDarkMode ? 2.0f : 4.0f));
			KeyStyle.SetPressedPadding(FMargin(8.0f, 4.0f, 8.0f, 1.0f));
			Btn_ShiftToggle->SetStyle(KeyStyle);
		}
		else if (Border_ShiftKeycap)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(
				Border_ShiftKeycap,
				ActiveKeycapTex,
				KeycapSliceMargin,
				FallbackKeyNormal);
			Border_ShiftKeycap->SetRenderTranslation(FVector2D::ZeroVector);
		}
	}
	else
	{
		if (Border_ShiftKeyBevel)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_ShiftKeyBevel, nullptr, FMargin(0.0f), ShiftPixelStyle::Black());
			Border_ShiftKeyBevel->SetPadding(FMargin(3.0f, 4.0f, 3.0f, 5.0f));
		}
		if (Border_ShiftKeycap)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_ShiftKeycap, nullptr, FMargin(0.0f), FallbackKeyNormal);
			Border_ShiftKeycap->SetRenderTranslation(bIsDarkMode ? FVector2D(0.0f, 2.0f) : FVector2D(0.0f, -2.0f));
		}
	}

	if (Txt_ShiftKeycap)
	{
		Txt_ShiftKeycap->SetText(FText::FromString(bIsDarkMode ? TEXT("SHIFT 腹黑中") : TEXT("SHIFT 变脸")));
		Txt_ShiftKeycap->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftKeycap, PixelFontAsset, 13.0f, FVector2D::ZeroVector);
	}
}

void UShiftMainWidget::RefreshAllColleagueBadges()
{
	RefreshSingleColleagueBadge(
		EShiftColleagueId::Li,
		Border_BadgeLi,
		Border_BadgeBgLi,
		Img_ColleagueLi,
		Txt_ColleagueLi,
		Box_PotsLi,
		Border_TargetTagLi,
		Txt_TargetTagLi);

	RefreshSingleColleagueBadge(
		EShiftColleagueId::Zhang,
		Border_BadgeZhang,
		Border_BadgeBgZhang,
		Img_ColleagueZhang,
		Txt_ColleagueZhang,
		Box_PotsZhang,
		Border_TargetTagZhang,
		Txt_TargetTagZhang);

	RefreshSingleColleagueBadge(
		EShiftColleagueId::Chen,
		Border_BadgeChen,
		Border_BadgeBgChen,
		Img_ColleagueChen,
		Txt_ColleagueChen,
		Box_PotsChen,
		Border_TargetTagChen,
		Txt_TargetTagChen);
}

void UShiftMainWidget::RefreshSingleColleagueBadge(
	EShiftColleagueId ColleagueId,
	UBorder* BadgeBorder,
	UBorder* ExplicitFillBorder,
	UImage* AvatarImg,
	UTextBlock* NameText,
	UHorizontalBox* PotsBox,
	UBorder* ExplicitTagBorder,
	UTextBlock* TagText)
{
	using namespace ShiftMainUIInternal;

	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!Subsystem)
	{
		return;
	}

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	FShiftColleagueDefinition ColDef;
	const bool bHasDef = GameData && GameData->GetColleagueDefinition(ColleagueId, ColDef);
	const FString ShortName = (bHasDef && !ColDef.ShortName.IsEmpty())
		? ColDef.ShortName.ToString()
		: GetColleagueFallbackShortName(ColleagueId);
	const int32 MaxColBlame = FMath::Max(1, GameData ? GameData->MaxColleagueBlame : 4);
	const int32 MinCoverBlame = bHasDef ? ColDef.CoverShiftMinBlame : 1;

	const FShiftColleagueRunTime State = Subsystem->GetColleagueState(ColleagueId);
	const bool bGone = State.bIsLeaves;
	const bool bTargeted = (!bGone && GetActiveTargetedColleague() == ColleagueId);
	const bool bBoomWarn = (!bGone && State.CurrentBlame >= FMath::Max(1, MaxColBlame - 1));
	const bool bInCoverSafeZone = (!bGone && State.CurrentBlame >= MinCoverBlame && State.CurrentBlame < MaxColBlame);

	// 1. 头像刷新（32x32 = 64x64 * 0.5 精确整数缩放，保持 1:1 比例不拉伸）
	const FLinearColor AvatarTint = bGone
		? FLinearColor(0.38f, 0.40f, 0.44f, 0.55f)
		: FLinearColor::White;
	ApplyCrispImage(AvatarImg, GetColleagueAvatarTexture(ColleagueId), FVector2D(32.0f, 32.0f), AvatarTint);

	// 2. 徽章外框与 9-Slice 钢制铭牌刷新（48x48，Margin = 0.2083）
	FLinearColor DesiredFrameColor = ShiftPixelStyle::Black();
	FLinearColor DesiredFillColor = ShiftPixelStyle::SlotDarkBg();
	if (bTargeted)
	{
		DesiredFrameColor = ShiftPixelStyle::Red();
		DesiredFillColor = ShiftPixelStyle::TargetedBadgeBg();
	}
	else if (bBoomWarn)
	{
		DesiredFrameColor = ShiftPixelStyle::Yellow();
		DesiredFillColor = ShiftPixelStyle::SlotDarkBg();
	}

	UTexture2D* ActiveBadgeTex = bTargeted ? Tex_UIBadgeTarget.Get() : Tex_UIBadgeNormal.Get();
	const FMargin BadgeSliceMargin(0.2083f);
	const FLinearColor BadgeNineSliceTint = (!bTargeted && bBoomWarn)
		? FLinearColor(1.16f, 0.90f, 0.78f, 1.0f)
		: FLinearColor::White;

	if (BadgeBorder)
	{
		BadgeBorder->SetRenderOpacity(bGone ? 0.38f : 1.0f);
		BadgeBorder->SetRenderTranslation(bTargeted ? FVector2D(0.0f, -2.0f) : FVector2D::ZeroVector);

		UBorder* ResolvedFillBorder = ExplicitFillBorder;
		if (!ResolvedFillBorder)
		{
			ResolvedFillBorder = Cast<UBorder>(BadgeBorder->GetContent());
		}

		if (ActiveBadgeTex)
		{
			if (ResolvedFillBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(BadgeBorder, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				BadgeBorder->SetPadding(FMargin(0.0f));
				ShiftPixelStyle::ApplyNineSliceBorder(
					ResolvedFillBorder,
					ActiveBadgeTex,
					BadgeSliceMargin,
					DesiredFillColor,
					BadgeNineSliceTint);
				ResolvedFillBorder->SetPadding(FMargin(9.0f, 4.0f, 10.0f, 5.0f));
			}
			else
			{
				ShiftPixelStyle::ApplyNineSliceBorder(
					BadgeBorder,
					ActiveBadgeTex,
					BadgeSliceMargin,
					DesiredFillColor,
					BadgeNineSliceTint);
			}
		}
		else if (ResolvedFillBorder)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(BadgeBorder, nullptr, FMargin(0.0f), DesiredFrameColor);
			BadgeBorder->SetPadding(FMargin(3.0f));
			ShiftPixelStyle::ApplyNineSliceBorder(ResolvedFillBorder, nullptr, FMargin(0.0f), DesiredFillColor);
			ResolvedFillBorder->SetPadding(FMargin(8.0f, 4.0f));
		}
		else if (UBorder* ParentFrameBorder = Cast<UBorder>(BadgeBorder->GetParent()))
		{
			const FMargin ParentPad = ParentFrameBorder->GetPadding();
			if (ParentPad.Left >= 1.0f && ParentPad.Left <= 6.0f)
			{
				ParentFrameBorder->SetBrushColor(DesiredFrameColor);
				ParentFrameBorder->SetRenderOpacity(bGone ? 0.38f : 1.0f);
				BadgeBorder->SetBrushColor(DesiredFillColor);
			}
			else
			{
				BadgeBorder->SetBrushColor(bTargeted ? DesiredFillColor : DesiredFrameColor);
			}
		}
		else
		{
			BadgeBorder->SetBrushColor(bTargeted ? DesiredFillColor : ShiftPixelStyle::SlotDarkBg());
		}
	}

	// 3. 离散锅点格刷新（12x10 像素块：紫色正常 / 满锅危红色闪烁态 / 深底空槽）
	if (PotsBox)
	{
		const FLinearColor EmptyPotColor = ShiftPixelStyle::FromHex(TEXT("#0F1018"));
		const FLinearColor ActivePotColor = bBoomWarn ? ShiftPixelStyle::Red() : ShiftPixelStyle::Purple();
		TArray<FLinearColor> PotColors;
		PotColors.Reserve(MaxColBlame);
		for (int32 PotIdx = 0; PotIdx < MaxColBlame; ++PotIdx)
		{
			PotColors.Add(PotIdx < State.CurrentBlame ? ActivePotColor : EmptyPotColor);
		}
		PopulatePixelBar(PotsBox, PotColors, FVector2D(12.0f, 10.0f));
	}

	// 4. 同事姓名与顶班状态文案
	if (NameText)
	{
		if (PotsBox)
		{
			if (bGone)
			{
				NameText->SetText(FText::FromString(FString::Printf(TEXT("%s·离场"), *ShortName)));
				NameText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
			}
			else if (bInCoverSafeZone)
			{
				NameText->SetText(FText::FromString(FString::Printf(TEXT("%s·顶班"), *ShortName)));
				NameText->SetColorAndOpacity(FSlateColor(bBoomWarn ? ShiftPixelStyle::Orange() : ShiftPixelStyle::Lime()));
			}
			else
			{
				NameText->SetText(FText::FromString(ShortName));
				NameText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::White()));
			}
		}
		else
		{
			// 无像素锅槽时的白盒兼容回退
			if (bGone)
			{
				NameText->SetText(FText::FromString(FString::Printf(TEXT("%s: 已离场"), *ShortName)));
				NameText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Muted()));
			}
			else
			{
				const FString StatusSuffix = bInCoverSafeZone ? TEXT("(顶班)") : TEXT("");
				NameText->SetText(FText::FromString(FString::Printf(
					TEXT("%s: 锅 %d/%d%s"),
					*ShortName,
					State.CurrentBlame,
					MaxColBlame,
					*StatusSuffix)));
				NameText->SetColorAndOpacity(FSlateColor(
					bBoomWarn ? ShiftPixelStyle::Orange() : (bInCoverSafeZone ? ShiftPixelStyle::Yellow() : ShiftPixelStyle::White())));
			}
		}
	}

	// 5. 顶部背锅瞄准 / 满锅危浮标刷新
	const bool bShowTag = (!bGone && (bTargeted || bBoomWarn));
	UBorder* ResolvedTagBorder = ExplicitTagBorder;
	if (!ResolvedTagBorder && TagText)
	{
		UBorder* ParentBorder = Cast<UBorder>(TagText->GetParent());
		if (ParentBorder && ParentBorder != BadgeBorder && ParentBorder != ExplicitFillBorder)
		{
			ResolvedTagBorder = ParentBorder;
		}
	}

	if (TagText)
	{
		if (bShowTag)
		{
			TagText->SetText(FText::FromString(bTargeted ? TEXT("[背锅!]") : TEXT("[危!满锅]")));
			TagText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
			TagText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			TagText->SetText(FText::GetEmpty());
			TagText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (ResolvedTagBorder)
	{
		ResolvedTagBorder->SetBrushColor(bTargeted ? ShiftPixelStyle::Red() : ShiftPixelStyle::Orange());
		ResolvedTagBorder->SetVisibility(bShowTag ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

		// 若标签外层再包了一层 2px 黑色像素描边 UBorder，同步控制显隐以免残留空黑框
		if (UBorder* OuterTagFrame = Cast<UBorder>(ResolvedTagBorder->GetParent()))
		{
			if (OuterTagFrame != BadgeBorder && OuterTagFrame != ExplicitFillBorder)
			{
				const FMargin TagFramePad = OuterTagFrame->GetPadding();
				if (TagFramePad.Left >= 1.0f && TagFramePad.Left <= 4.0f)
				{
					OuterTagFrame->SetBrushColor(ShiftPixelStyle::Black());
					OuterTagFrame->SetVisibility(bShowTag ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
				}
			}
		}
	}
}

void UShiftMainWidget::PopulatePixelBar(
	UHorizontalBox* TargetBox,
	const TArray<FLinearColor>& SegmentColors,
	const FVector2D& SegmentSize)
{
	if (!TargetBox || !WidgetTree)
	{
		return;
	}

	const int32 DesiredCount = SegmentColors.Num();
	bool bCanReuseInPlace = (TargetBox->GetChildrenCount() == DesiredCount);
	if (bCanReuseInPlace)
	{
		for (int32 SegIdx = 0; SegIdx < DesiredCount; ++SegIdx)
		{
			const USizeBox* SegSizeBox = Cast<USizeBox>(TargetBox->GetChildAt(SegIdx));
			const UBorder* OuterBorder = SegSizeBox ? Cast<UBorder>(SegSizeBox->GetContent()) : nullptr;
			const UBorder* InnerBorder = OuterBorder ? Cast<UBorder>(OuterBorder->GetContent()) : nullptr;
			if (!InnerBorder)
			{
				bCanReuseInPlace = false;
				break;
			}
		}
	}

	if (bCanReuseInPlace)
	{
		for (int32 SegIdx = 0; SegIdx < DesiredCount; ++SegIdx)
		{
			USizeBox* SegSizeBox = Cast<USizeBox>(TargetBox->GetChildAt(SegIdx));
			UBorder* OuterBorder = SegSizeBox ? Cast<UBorder>(SegSizeBox->GetContent()) : nullptr;
			UBorder* InnerBorder = OuterBorder ? Cast<UBorder>(OuterBorder->GetContent()) : nullptr;
			if (SegSizeBox)
			{
				SegSizeBox->SetWidthOverride(SegmentSize.X);
				SegSizeBox->SetHeightOverride(SegmentSize.Y);
			}
			if (OuterBorder)
			{
				OuterBorder->SetBrushColor(ShiftPixelStyle::Black());
			}
			if (InnerBorder)
			{
				InnerBorder->SetBrushColor(SegmentColors[SegIdx]);
			}
		}
		return;
	}

	ClearDynamicBoxChildren(TargetBox);

	for (int32 SegIdx = 0; SegIdx < DesiredCount; ++SegIdx)
	{
		USizeBox* SegSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UBorder* OuterBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UBorder* InnerBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		if (!SegSizeBox || !OuterBorder || !InnerBorder)
		{
			continue;
		}

		SegSizeBox->SetWidthOverride(SegmentSize.X);
		SegSizeBox->SetHeightOverride(SegmentSize.Y);

		OuterBorder->SetBrushColor(ShiftPixelStyle::Black());
		OuterBorder->SetPadding(FMargin(2.0f));

		InnerBorder->SetBrushColor(SegmentColors[SegIdx]);
		InnerBorder->SetPadding(FMargin(0.0f));

		OuterBorder->SetContent(InnerBorder);
		SegSizeBox->SetContent(OuterBorder);

		if (UHorizontalBoxSlot* HSlot = TargetBox->AddChildToHorizontalBox(SegSizeBox))
		{
			HSlot->SetPadding(FMargin(1.5f, 0.0f));
			HSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

void UShiftMainWidget::RebuildResultDeltaChips(const FShiftReplyChoice& Chosen)
{
	if (!Box_ResultChips || !WidgetTree)
	{
		return;
	}

	ClearDynamicBoxChildren(Box_ResultChips);

	auto AppendPixelChip = [this](const FString& ChipLabel, const FLinearColor& FillColor)
	{
		UBorder* OuterBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UBorder* InnerBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UTextBlock* ChipText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (!OuterBorder || !InnerBorder || !ChipText)
		{
			return;
		}

		OuterBorder->SetBrushColor(ShiftPixelStyle::Black());
		OuterBorder->SetPadding(FMargin(2.0f));

		InnerBorder->SetBrushColor(FillColor);
		InnerBorder->SetPadding(FMargin(6.0f, 2.0f));

		ChipText->SetText(FText::FromString(ChipLabel));
		ChipText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		ShiftPixelStyle::ApplyPixelTextStyle(ChipText, PixelFontAsset, 11.0f, FVector2D(1.0f, 1.0f));

		InnerBorder->SetContent(ChipText);
		OuterBorder->SetContent(InnerBorder);

		if (UHorizontalBoxSlot* HSlot = Box_ResultChips->AddChildToHorizontalBox(OuterBorder))
		{
			HSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
			HSlot->SetVerticalAlignment(VAlign_Center);
		}
	};

	int32 BuiltCount = 0;
	const FShiftStateAttribute& Delta = Chosen.ChoiceAttribute;

	if (Delta.KPI != 0)
	{
		AppendPixelChip(
			FString::Printf(TEXT("进度%+d"), Delta.KPI),
			Delta.KPI > 0 ? ShiftPixelStyle::Green() : ShiftPixelStyle::Red());
		++BuiltCount;
	}
	if (Delta.Energy != 0)
	{
		AppendPixelChip(
			FString::Printf(TEXT("精力%+d"), Delta.Energy),
			Delta.Energy > 0 ? ShiftPixelStyle::Green() : ShiftPixelStyle::Red());
		++BuiltCount;
	}
	if (Delta.Blame != 0)
	{
		AppendPixelChip(
			FString::Printf(TEXT("黑锅%+d"), Delta.Blame),
			Delta.Blame < 0 ? ShiftPixelStyle::Green() : ShiftPixelStyle::Red());
		++BuiltCount;
	}
	if (Chosen.ColleagueId != EShiftColleagueId::None && Chosen.ColleagueBlameChange != 0)
	{
		const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		const UShiftGameDataAsset* GameData = Subsystem ? Subsystem->GetGameData() : nullptr;
		FShiftColleagueDefinition ColDef;
		const FString ColName = (GameData && GameData->GetColleagueDefinition(Chosen.ColleagueId, ColDef) && !ColDef.ShortName.IsEmpty())
			? ColDef.ShortName.ToString()
			: ShiftMainUIInternal::GetColleagueFallbackShortName(Chosen.ColleagueId);
		AppendPixelChip(
			FString::Printf(TEXT("%s锅%+d"), *ColName, Chosen.ColleagueBlameChange),
			ShiftPixelStyle::Purple());
		++BuiltCount;
	}

	if (BuiltCount == 0)
	{
		AppendPixelChip(TEXT("无属性变动"), ShiftPixelStyle::SlotDarkBg());
	}
}

void UShiftMainWidget::RebuildModalSprites(const FShiftModalData& Modal)
{
	if (!Box_ModalSprites || !WidgetTree)
	{
		return;
	}

	ClearDynamicBoxChildren(Box_ModalSprites);

	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	const FLinearColor GraySpriteTint(0.42f, 0.44f, 0.48f, 0.72f);

	auto AppendModalSprite = [this](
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

		const FVector2D ModalMugshotSize(96.0f, 96.0f);
		SpriteSizeBox->SetWidthOverride(ModalMugshotSize.X);
		SpriteSizeBox->SetHeightOverride(ModalMugshotSize.Y);
		ShiftMainUIInternal::ApplyCrispImage(SpriteImage, SpriteTex, ModalMugshotSize, Tint);
		SpriteSizeBox->SetContent(SpriteImage);

		UTexture2D* EffectiveFrameTex = PortraitBoxTex ? PortraitBoxTex : Tex_UIPortraitNormal.Get();
		ShiftPixelStyle::ApplyNineSliceBorder(
			PortraitFrame,
			EffectiveFrameTex,
			FMargin(0.1875f),
			FallbackBoxColor);
		PortraitFrame->SetPadding(FMargin(6.0f));
		PortraitFrame->SetContent(SpriteSizeBox);

		if (UHorizontalBoxSlot* HSlot = Box_ModalSprites->AddChildToHorizontalBox(PortraitFrame))
		{
			HSlot->SetPadding(FMargin(7.0f, 0.0f));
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

	switch (Modal.ModalType)
	{
	case EShiftModalType::GameIntro:
		AppendModalSprite(Tex_SprMe, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg());
		AppendModalSprite(Tex_SprMeDark, Tex_UIPortraitDark, ShiftPixelStyle::CardBackBg());
		AppendModalSprite(Tex_SprBoss, Tex_UIPortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::ColleagueBoom:
	{
		const FString TitleStr = Modal.Title.ToString();
		bool bMatchedSingle = false;
		if (TitleStr.Contains(TEXT("小李")))
		{
			AppendModalSprite(Tex_SprLi, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("老张")))
		{
			AppendModalSprite(Tex_SprZhang, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("陈哥")) || TitleStr.Contains(TEXT("王哥")))
		{
			AppendModalSprite(Tex_SprChen, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
			bMatchedSingle = true;
		}

		if (!bMatchedSingle)
		{
			AppendModalSprite(Tex_SprLi, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			AppendModalSprite(Tex_SprZhang, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			AppendModalSprite(Tex_SprChen, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
		}
		break;
	}

	case EShiftModalType::GameOver_Overwork:
	case EShiftModalType::GameOver_Dismissal:
		AppendModalSprite(Tex_SprMe, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GraySpriteTint);
		AppendModalSprite(Tex_SprBoss, Tex_UIPortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::Victory:
	case EShiftModalType::DaySummary:
		AppendModalSprite(Tex_SprMe, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg());
		AppendModalSprite(Tex_SprLi, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
		AppendModalSprite(Tex_SprZhang, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
		AppendModalSprite(Tex_SprChen, Tex_UIPortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
		break;

	default:
		break;
	}

	Box_ModalSprites->SetVisibility(Box_ModalSprites->GetChildrenCount() > 0
		? ESlateVisibility::SelfHitTestInvisible
		: ESlateVisibility::Collapsed);
}

void UShiftMainWidget::ClearDynamicBoxChildren(UHorizontalBox* TargetBox)
{
	if (!TargetBox)
	{
		return;
	}

	if (WidgetTree)
	{
		for (int32 ChildIdx = TargetBox->GetChildrenCount() - 1; ChildIdx >= 0; --ChildIdx)
		{
			ShiftMainUIInternal::DestroyDynamicWidgetSubtree(WidgetTree, TargetBox->GetChildAt(ChildIdx));
		}
	}
	TargetBox->ClearChildren();
}

UTexture2D* UShiftMainWidget::GetColleagueAvatarTexture(EShiftColleagueId ColleagueId) const
{
	switch (ColleagueId)
	{
	case EShiftColleagueId::Li:    return Tex_SprLi.Get();
	case EShiftColleagueId::Zhang: return Tex_SprZhang.Get();
	case EShiftColleagueId::Chen:  return Tex_SprChen.Get();
	default: return nullptr;
	}
}

UTexture2D* UShiftMainWidget::ResolveSpeakerAvatarTexture(
	const FString& SpeakerName,
	const FString& SpeakerRole,
	EShiftEventType FallbackType) const
{
	const FString Combined = SpeakerName + TEXT(" ") + SpeakerRole;

	if (Combined.Contains(TEXT("小李")) || Combined.Contains(TEXT("实习")))
	{
		return Tex_SprLi.Get();
	}
	if (Combined.Contains(TEXT("老张")) || Combined.Contains(TEXT("张哥")) || Combined.Contains(TEXT("外包")))
	{
		return Tex_SprZhang.Get();
	}
	if (Combined.Contains(TEXT("陈哥")) || Combined.Contains(TEXT("王哥")) || Combined.Contains(TEXT("产品")))
	{
		return Tex_SprChen.Get();
	}
	if (Combined.Contains(TEXT("HR")) || Combined.Contains(TEXT("人事")) || Combined.Contains(TEXT("行政")))
	{
		return Tex_SprHR.Get();
	}
	if (Combined.Contains(TEXT("老板")) || Combined.Contains(TEXT("总监")) || Combined.Contains(TEXT("主管")) ||
		Combined.Contains(TEXT("组长")) || Combined.Contains(TEXT("领导")))
	{
		return Tex_SprBoss.Get();
	}

	switch (FallbackType)
	{
	case EShiftEventType::TypeB: return Tex_SprChen ? Tex_SprChen.Get() : Tex_SprBoss.Get();
	case EShiftEventType::TypeC: return Tex_SprHR ? Tex_SprHR.Get() : Tex_SprBoss.Get();
	case EShiftEventType::TypeA:
	default: return Tex_SprBoss.Get();
	}
}

UTexture2D* UShiftMainWidget::ResolveSpeakerPortraitFrameTexture(
	const FString& SpeakerName,
	const FString& SpeakerRole,
	EShiftEventType FallbackType,
	const UTexture2D* AvatarTex) const
{
	if (AvatarTex)
	{
		if (AvatarTex == Tex_SprMeDark.Get())
		{
			return Tex_UIPortraitDark.Get();
		}
		if (AvatarTex == Tex_SprBoss.Get() || AvatarTex == Tex_SprHR.Get())
		{
			return Tex_UIPortraitBoss.Get();
		}
		if (AvatarTex == Tex_SprLi.Get() || AvatarTex == Tex_SprZhang.Get() ||
			AvatarTex == Tex_SprChen.Get() || AvatarTex == Tex_SprMe.Get())
		{
			return Tex_UIPortraitNormal.Get();
		}
	}

	const FString Combined = SpeakerName + TEXT(" ") + SpeakerRole;
	if (Combined.Contains(TEXT("小李")) || Combined.Contains(TEXT("实习")) ||
		Combined.Contains(TEXT("老张")) || Combined.Contains(TEXT("张哥")) || Combined.Contains(TEXT("外包")) ||
		Combined.Contains(TEXT("陈哥")) || Combined.Contains(TEXT("王哥")) || Combined.Contains(TEXT("产品")))
	{
		return Tex_UIPortraitNormal.Get();
	}
	if (Combined.Contains(TEXT("HR")) || Combined.Contains(TEXT("人事")) || Combined.Contains(TEXT("行政")) ||
		Combined.Contains(TEXT("老板")) || Combined.Contains(TEXT("总监")) || Combined.Contains(TEXT("主管")) ||
		Combined.Contains(TEXT("组长")) || Combined.Contains(TEXT("领导")))
	{
		return Tex_UIPortraitBoss.Get();
	}

	return (FallbackType == EShiftEventType::TypeB)
		? Tex_UIPortraitNormal.Get()
		: Tex_UIPortraitBoss.Get();
}

EShiftColleagueId UShiftMainWidget::GetActiveTargetedColleague() const
{
	return DraggedCardTargetColleague != EShiftColleagueId::None
		? DraggedCardTargetColleague
		: HoveredCardTargetColleague;
}

void UShiftMainWidget::HandleCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered)
{
	const EShiftColleagueId PrevEffective = GetActiveTargetedColleague();
	if (bIsHovered)
	{
		HoveredCardTargetColleague = TargetColleague;
	}
	else
	{
		if (HoveredCardTargetColleague == TargetColleague)
		{
			HoveredCardTargetColleague = EShiftColleagueId::None;
		}
		if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsDragDropping())
		{
			DraggedCardTargetColleague = EShiftColleagueId::None;
			if (bIsDropZoneHovered)
			{
				bIsDropZoneHovered = false;
				UpdateEventBoxDropHighlight(false);
				BP_OnDropZoneHoverChanged(false);
			}
		}
	}

	if (GetActiveTargetedColleague() != PrevEffective)
	{
		RefreshAllColleagueBadges();
	}
}

bool UShiftMainWidget::NativeOnDragOver(
	const FGeometry& InGeometry,
	const FDragDropEvent& InDragDropEvent,
	UDragDropOperation* InOperation)
{
	UShiftCardDragDropOp* CardOp = Cast<UShiftCardDragDropOp>(InOperation);
	if (!CardOp)
	{
		return Super::NativeOnDragOver(InGeometry, InDragDropEvent, InOperation);
	}

	// 拖拽卡牌期间持续锁定高亮该牌的甩锅目标同事徽章
	EShiftColleagueId DragTarget = EShiftColleagueId::None;
	if (CardOp->SourceCardWidget.IsValid())
	{
		DragTarget = CardOp->SourceCardWidget->GetTargetColleagueId();
	}
	else if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
		const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
		if (GameData && HandCards.IsValidIndex(CardOp->HandIndex))
		{
			FShiftCardDefinition CardDef;
			if (GameData->GetCardDefinition(HandCards[CardOp->HandIndex].CardId, CardDef))
			{
				DragTarget = HandCards[CardOp->HandIndex].bIsFlipped
					? CardDef.BackSide.TargetColleagueId
					: CardDef.FrontSide.TargetColleagueId;
			}
		}
	}

	if (DragTarget != DraggedCardTargetColleague)
	{
		DraggedCardTargetColleague = DragTarget;
		RefreshAllColleagueBadges();
	}

	const bool bNowHovered = IsPointerOverEventBox(InDragDropEvent);
	if (bNowHovered != bIsDropZoneHovered)
	{
		bIsDropZoneHovered = bNowHovered;
		UpdateEventBoxDropHighlight(bIsDropZoneHovered);
		BP_OnDropZoneHoverChanged(bIsDropZoneHovered);
	}

	return true;
}

bool UShiftMainWidget::NativeOnDrop(
	const FGeometry& InGeometry,
	const FDragDropEvent& InDragDropEvent,
	UDragDropOperation* InOperation)
{
	const bool bDroppedInEventBox = IsPointerOverEventBox(InDragDropEvent);
	if (bIsDropZoneHovered)
	{
		bIsDropZoneHovered = false;
		UpdateEventBoxDropHighlight(false);
		BP_OnDropZoneHoverChanged(false);
	}

	if (DraggedCardTargetColleague != EShiftColleagueId::None || HoveredCardTargetColleague != EShiftColleagueId::None)
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
		HoveredCardTargetColleague = EShiftColleagueId::None;
		RefreshAllColleagueBadges();
	}

	UShiftCardDragDropOp* CardOp = Cast<UShiftCardDragDropOp>(InOperation);
	if (!CardOp)
	{
		return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	}

	// 落在中央事件框外：恢复原手牌透明度，视为取消出牌
	if (!bDroppedInEventBox)
	{
		if (CardOp->SourceCardWidget.IsValid())
		{
			CardOp->SourceCardWidget->RestoreFromDrag();
		}
		return false;
	}

	UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		if (CardOp->SourceCardWidget.IsValid())
		{
			CardOp->SourceCardWidget->RestoreFromDrag();
		}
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
		if (CardOp->SourceCardWidget.IsValid())
		{
			CardOp->SourceCardWidget->RestoreFromDrag();
		}
		return false;
	}

	const bool bPlayed = Subsystem->TryPlayCard(ResolvedIndex);
	if (!bPlayed && CardOp->SourceCardWidget.IsValid())
	{
		CardOp->SourceCardWidget->RestoreFromDrag();
	}
	return true;
}

void UShiftMainWidget::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragLeave(InDragDropEvent, InOperation);

	if (bIsDropZoneHovered)
	{
		bIsDropZoneHovered = false;
		UpdateEventBoxDropHighlight(false);
		BP_OnDropZoneHoverChanged(false);
	}

	if (DraggedCardTargetColleague != EShiftColleagueId::None)
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
		RefreshAllColleagueBadges();
	}
}

void UShiftMainWidget::OnKeepOptionClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ResolveDialogueChoice(false);
	}
	ReturnFocusToGameViewport();
}

void UShiftMainWidget::OnShiftOptionClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ResolveDialogueChoice(true);
	}
	ReturnFocusToGameViewport();
}

void UShiftMainWidget::OnConfirmResultClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ConfirmDialogueResult();
	}
	ReturnFocusToGameViewport();
}

void UShiftMainWidget::OnEndPhaseClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->EndCurrentPhase();
	}
	ReturnFocusToGameViewport();
}

void UShiftMainWidget::OnShiftButtonClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->HandleSmartShiftInput();
	}
	ReturnFocusToGameViewport();
}

void UShiftMainWidget::OnModalConfirmClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ConfirmModal();
	}
	ReturnFocusToGameViewport();
}

void UShiftMainWidget::HandleSubsystemStateChanged()
{
	UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	// 拖拽安全中断：状态离开 HandReady 时立即撤销正在进行的拖拽虚影，杜绝卡屏
	if (Subsystem && Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		HoveredCardTargetColleague = EShiftColleagueId::None;
		DraggedCardTargetColleague = EShiftColleagueId::None;
		if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping())
		{
			FSlateApplication::Get().CancelDragDrop();
		}
	}

	if (bIsDropZoneHovered)
	{
		bIsDropZoneHovered = false;
		UpdateEventBoxDropHighlight(false);
		BP_OnDropZoneHoverChanged(false);
	}

	RefreshAllUI();
}

void UShiftMainWidget::HandleSubsystemFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift)
{
	RefreshDarkModeVisuals();
	BP_OnFaceModeChanged(bIsDarkMode, bIsInstantShift);
}

void UShiftMainWidget::HandleSubsystemFeedback(bool bShake, const FText& EchoText)
{
	// 仅在有非空提示文本时刷新底栏回显，避免同帧纯震屏广播清空刚写入的文字
	if (!EchoText.IsEmpty() && Txt_ActionEcho)
	{
		Txt_ActionEcho->SetText(FText::FromString(ShiftMainUIInternal::SanitizePixelString(EchoText.ToString())));
		Txt_ActionEcho->SetColorAndOpacity(FSlateColor(
			bShake ? ShiftPixelStyle::Yellow() : ShiftPixelStyle::Lime()));
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(EchoClearTimerHandle);
			World->GetTimerManager().SetTimer(
				EchoClearTimerHandle,
				this,
				&UShiftMainWidget::ClearActionEchoText,
				2.2f,
				false);
		}
	}

	if (bShake)
	{
		TriggerStageShake();
	}

	BP_OnFeedbackTriggered(bShake, EchoText);
}

void UShiftMainWidget::TriggerStageShake()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ActiveShakeStep = 0;
	StepStageShake();
	World->GetTimerManager().ClearTimer(StageShakeTimerHandle);
	World->GetTimerManager().SetTimer(
		StageShakeTimerHandle,
		this,
		&UShiftMainWidget::StepStageShake,
		0.055f,
		true);
}

void UShiftMainWidget::StepStageShake()
{
	static const FVector2D ShakeOffsets[] = {
		FVector2D(-5.0f, 2.0f),
		FVector2D(5.0f, -2.0f),
		FVector2D(-3.0f, 1.0f),
		FVector2D(2.0f, -1.0f)
	};

	if (ActiveShakeStep < UE_ARRAY_COUNT(ShakeOffsets))
	{
		const FVector2D Offset = ShakeOffsets[ActiveShakeStep];
		if (Panel_EventBox)
		{
			Panel_EventBox->SetRenderTranslation(Offset);
		}
		if (Panel_InteractionBox)
		{
			Panel_InteractionBox->SetRenderTranslation(Offset);
		}
		++ActiveShakeStep;
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StageShakeTimerHandle);
	}
	ResetStageShake();
}

void UShiftMainWidget::ResetStageShake()
{
	ActiveShakeStep = 0;
	if (Panel_EventBox)
	{
		Panel_EventBox->SetRenderTranslation(FVector2D::ZeroVector);
	}
	if (Panel_InteractionBox)
	{
		Panel_InteractionBox->SetRenderTranslation(FVector2D::ZeroVector);
	}
}

UShiftGameSubsystem* UShiftMainWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}

bool UShiftMainWidget::IsPointerOverEventBox(const FDragDropEvent& InDragDropEvent) const
{
	if (!Panel_EventBox || !Panel_EventBox->IsVisible())
	{
		return false;
	}
	return Panel_EventBox->GetCachedGeometry().IsUnderLocation(InDragDropEvent.GetScreenSpacePosition());
}

void UShiftMainWidget::UpdateEventBoxDropHighlight(bool bIsHovered)
{
	if (Panel_DropBadge)
	{
		Panel_DropBadge->SetVisibility(bIsHovered
			? ESlateVisibility::HitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (Border_EventBg)
	{
		const FLinearColor DropHoverTint(1.28f, 1.18f, 0.82f, 1.0f);
		ShiftMainUIInternal::ApplyFramedPanelTriple(
			Border_EventShadow,
			Border_EventFrame,
			Border_EventBg,
			Tex_UIDialogFrame,
			FMargin(0.25f),
			ShiftPixelStyle::PanelBg(),
			FMargin(22.0f, 16.0f, 24.0f, 18.0f),
			bIsHovered ? DropHoverTint : FLinearColor::White,
			bIsHovered ? ShiftPixelStyle::Yellow() : ShiftPixelStyle::Black(),
			4.0f);
	}
	else if (Border_EventFrame)
	{
		Border_EventFrame->SetBrushColor(bIsHovered
			? ShiftPixelStyle::Yellow()
			: ShiftPixelStyle::Black());
	}
	else if (UBorder* EventBorder = Cast<UBorder>(Panel_EventBox))
	{
		if (Cast<UBorder>(EventBorder->GetContent()))
		{
			EventBorder->SetBrushColor(bIsHovered
				? ShiftPixelStyle::Yellow()
				: ShiftPixelStyle::Black());
		}
		else
		{
			EventBorder->SetBrushColor(bIsHovered
				? ShiftPixelStyle::FromHex(TEXT("#2E3550"))
				: ShiftPixelStyle::PanelBg());
		}
	}
}

void UShiftMainWidget::ClearActionEchoText()
{
	if (Txt_ActionEcho)
	{
		Txt_ActionEcho->SetText(FText::GetEmpty());
	}
}

void UShiftMainWidget::ReturnFocusToGameViewport() const
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}
