#include "UI/ShiftMainWidget.h"
#include "UI/ShiftCardWidget.h"
#include "UI/ShiftCardDragDropOp.h"
#include "UI/ShiftPixelStyle.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "shift.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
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

	/** 统一应用“外投影 + 外描边框 + 主面板底板”三层 UMG 结构至 2x 统一网格 9-Slice 贴图 */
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
		float FallbackFrameThickness = 4.0f,
		float PixelScale = 1.0f)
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
			ShiftPixelStyle::ApplyNineSliceBorder(FaceBgBorder, NineSliceTex, SliceMargin, FallbackFaceColor, ActiveTint, PixelScale);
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

	/** 统一应用“头像外框 + 内底板”双层 UMG 结构至 64x64 2x 漫画角色网点凹槽相框（Margin = 0.1875） */
	static void ApplyPortraitBoxPair(
		UBorder* OuterFrameBorder,
		UBorder* InnerBgBorder,
		UTexture2D* PortraitBoxTex,
		const FLinearColor& FallbackBgColor,
		const FMargin& NineSlicePadding = FMargin(10.0f),
		const FMargin& FallbackInnerPadding = FMargin(6.0f),
		float PixelScale = 1.0f)
	{
		if (OuterFrameBorder)
		{
			if (UHorizontalBoxSlot* OuterHSlot = Cast<UHorizontalBoxSlot>(OuterFrameBorder->Slot))
			{
				OuterHSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
				OuterHSlot->SetHorizontalAlignment(HAlign_Left);
				OuterHSlot->SetVerticalAlignment(VAlign_Center);
			}
		}

		if (PortraitBoxTex)
		{
			if (OuterFrameBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(
					OuterFrameBorder,
					PortraitBoxTex,
					FMargin(0.1875f),
					FallbackBgColor,
					FLinearColor::White,
					PixelScale);
				OuterFrameBorder->SetPadding(NineSlicePadding);
				if (InnerBgBorder)
				{
					ShiftPixelStyle::ApplyNineSliceBorder(InnerBgBorder, nullptr, FMargin(0.0f), FLinearColor::Transparent);
					InnerBgBorder->SetPadding(FMargin(0.0f));
					if (UBorderSlot* InnerSlot = Cast<UBorderSlot>(InnerBgBorder->Slot))
					{
						InnerSlot->SetHorizontalAlignment(HAlign_Center);
						InnerSlot->SetVerticalAlignment(VAlign_Center);
					}
					if (UWidget* PortraitContent = InnerBgBorder->GetContent())
					{
						if (UBorderSlot* ImgSlot = Cast<UBorderSlot>(PortraitContent->Slot))
						{
							ImgSlot->SetPadding(FMargin(0.0f));
							ImgSlot->SetHorizontalAlignment(HAlign_Center);
							ImgSlot->SetVerticalAlignment(VAlign_Center);
						}
					}
				}
			}
			else if (InnerBgBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(
					InnerBgBorder,
					PortraitBoxTex,
					FMargin(0.1875f),
					FallbackBgColor,
					FLinearColor::White,
					PixelScale);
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

	/** 统一应用“气泡外黑框 + 气泡内底板”双层 UMG 结构至 V2 64x64 2x 漫画对白气泡 */
	static void ApplySpeechBubblePair(
		UBorder* OuterFrameBorder,
		UBorder* BubbleBgBorder,
		UTexture2D* BubbleTex,
		const FLinearColor& FallbackBubbleColor,
		const FMargin& ActivePadding = FMargin(14.0f, 10.0f, 14.0f, 18.0f))
	{
		if (BubbleTex && BubbleBgBorder)
		{
			if (OuterFrameBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(OuterFrameBorder, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				OuterFrameBorder->SetPadding(FMargin(0.0f));
			}
			ShiftPixelStyle::ApplyNineSliceBorder(
				BubbleBgBorder,
				BubbleTex,
				FMargin(0.21875f, 0.1875f, 0.21875f, 0.25f),
				FallbackBubbleColor,
				FLinearColor::White,
				1.0f);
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

	/** 用立体像素图标列填充仪表槽 / 阶段灯 / 迷你黑锅列（彻底替代旧版平面纯色方块） */
	static void PopulatePixelSpriteBar(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const TArray<UTexture2D*>& SpriteTextures,
		const FVector2D& ItemSize,
		float HorizontalGap = 2.0f)
	{
		if (!ActiveTree || !TargetBox)
		{
			return;
		}

		const int32 DesiredCount = SpriteTextures.Num();
		bool bCanReuse = (TargetBox->GetChildrenCount() == DesiredCount);
		if (bCanReuse)
		{
			for (int32 i = 0; i < DesiredCount; ++i)
			{
				if (!Cast<UImage>(TargetBox->GetChildAt(i)))
				{
					bCanReuse = false;
					break;
				}
			}
		}

		if (bCanReuse)
		{
			for (int32 i = 0; i < DesiredCount; ++i)
			{
				if (UImage* Img = Cast<UImage>(TargetBox->GetChildAt(i)))
				{
					ApplyCrispImage(Img, SpriteTextures[i], ItemSize);
				}
			}
			return;
		}

		for (int32 i = TargetBox->GetChildrenCount() - 1; i >= 0; --i)
		{
			DestroyDynamicWidgetSubtree(ActiveTree, TargetBox->GetChildAt(i));
		}
		TargetBox->ClearChildren();

		for (int32 i = 0; i < DesiredCount; ++i)
		{
			UImage* Img = ActiveTree->ConstructWidget<UImage>(UImage::StaticClass());
			if (!Img)
			{
				continue;
			}
			ApplyCrispImage(Img, SpriteTextures[i], ItemSize);
			if (UHorizontalBoxSlot* HSlot = TargetBox->AddChildToHorizontalBox(Img))
			{
				HSlot->SetPadding(FMargin(HorizontalGap * 0.5f, 0.0f));
				HSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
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
		Work.ReplaceInline(TEXT("✓"), TEXT("已应对"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("✅"), TEXT("已应对"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⇄"), TEXT("<->"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⚡"), TEXT("变脸!"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("💬"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("☕"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("🎯"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("💣"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("😇"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("🎭"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⌨"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⏰"), TEXT(""), ESearchCase::CaseSensitive);

		FString OutClean;
		OutClean.Reserve(Work.Len());
		for (int32 CharIdx = 0; CharIdx < Work.Len(); ++CharIdx)
		{
			const uint16 CodeUnit = static_cast<uint16>(Work[CharIdx]);
			if ((CodeUnit >= 0xD800 && CodeUnit <= 0xDFFF) || CodeUnit == 0xFE0F || CodeUnit == 0xFE0E || CodeUnit == 0x200D)
			{
				continue;
			}
			OutClean.AppendChar(Work[CharIdx]);
		}
		OutClean.TrimStartAndEndInline();
		return OutClean;
	}

	/** 折叠旧纯色按钮外壳，为 UButton 直接套用 V2 2x 九宫格贴图 */
	static void StyleButtonWithNineSlice(
		UWidgetTree* Tree,
		const TCHAR* ShadowName,
		const TCHAR* FrameName,
		const TCHAR* BgName,
		UButton* Button,
		UTexture2D* Tex,
		const FMargin& SliceMargin,
		const FLinearColor& FallbackCol,
		const FMargin& BtnPadding,
		float PixelScale = 1.0f)
	{
		if (!Button)
		{
			return;
		}
		if (Tree)
		{
			if (ShadowName)
			{
				if (UBorder* Shd = Cast<UBorder>(Tree->FindWidget(ShadowName)))
				{
					Shd->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
			if (FrameName)
			{
				if (UBorder* Frm = Cast<UBorder>(Tree->FindWidget(FrameName)))
				{
					ShiftPixelStyle::ApplyNineSliceBorder(Frm, nullptr, FMargin(0.0f), FLinearColor::Transparent);
					Frm->SetPadding(FMargin(0.0f));
				}
			}
			if (BgName)
			{
				if (UBorder* Bg = Cast<UBorder>(Tree->FindWidget(BgName)))
				{
					ShiftPixelStyle::ApplyNineSliceBorder(Bg, nullptr, FMargin(0.0f), FLinearColor::Transparent);
					Bg->SetPadding(FMargin(0.0f));
				}
			}
		}

		ShiftPixelStyle::ApplyNineSliceButton(
			Button,
			Tex,
			SliceMargin,
			FallbackCol,
			FallbackCol * 1.15f,
			FallbackCol * 0.85f,
			PixelScale);
		FButtonStyle St = Button->GetStyle();
		St.SetNormalPadding(BtnPadding);
		St.SetPressedPadding(FMargin(BtnPadding.Left, BtnPadding.Top + 2.0f, BtnPadding.Right, FMath::Max(0.0f, BtnPadding.Bottom - 2.0f)));
		Button->SetStyle(St);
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

	// 自动加载全部核心 V2 9-Slice 漫画像素 UI 套件贴图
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

	EnsurePixelAssetsLoaded();
	ApplyHUDTextStyles();

	// 1. 拆掉顶底实心通栏黑条，切换为「悬浮三岛式顶栏 + 悬浮底部控制坞」以完整释放 3D 办公室视野！
	if (WidgetTree)
	{
		auto MakeTransparentBar = [this](const TCHAR* Name)
		{
			if (UBorder* Bar = Cast<UBorder>(WidgetTree->FindWidget(Name)))
			{
				ShiftPixelStyle::ApplyNineSliceBorder(Bar, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				Bar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
		};
		MakeTransparentBar(TEXT("Border_TopBarFrame"));
		MakeTransparentBar(TEXT("Border_TopBarBg"));
		MakeTransparentBar(TEXT("Border_BotBarFrame"));
		MakeTransparentBar(TEXT("Border_BotBarBg"));

		// 左岛：钢制悬浮状态仪表盘（T_UI_HUDStripTop @ 2x）
		if (UBorder* TopLeftIsland = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_TopIslandLeft"))))
		{
			UTexture2D* StripTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_HUDStripTop.T_UI_HUDStripTop"));
			ShiftPixelStyle::ApplyNineSliceBorder(
				TopLeftIsland,
				StripTex,
				FMargin(0.21875f, 0.25f, 0.21875f, 0.25f),
				ShiftPixelStyle::PanelBg(),
				FLinearColor::White,
				1.0f);
			TopLeftIsland->SetPadding(FMargin(16.0f, 9.0f, 18.0f, 11.0f));
		}

		// 三条属性槽外玻璃管外壳（T_UI_GaugeTrack @ 1x）
		UTexture2D* TrackTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_GaugeTrack.T_UI_GaugeTrack"));
		const TCHAR* TrackNames[] = { TEXT("Border_EnergyTrack"), TEXT("Border_BlameTrack"), TEXT("Border_KPITrack") };
		for (const TCHAR* TrkName : TrackNames)
		{
			if (UBorder* Trk = Cast<UBorder>(WidgetTree->FindWidget(TrkName)))
			{
				ShiftPixelStyle::ApplyNineSliceBorder(
					Trk,
					TrackTex,
					FMargin(0.16667f, 0.25f, 0.16667f, 0.25f),
					ShiftPixelStyle::BarTrackBg(),
					FLinearColor::White,
					1.0f);
				Trk->SetPadding(FMargin(4.0f, 3.0f, 4.0f, 3.0f));
			}
		}

		// 中岛：复古打卡钟外壳（T_UI_ClockHousing @ 2x）
		if (UBorder* ClockFrame = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_ClockFrame"))))
		{
			ShiftPixelStyle::ApplyNineSliceBorder(ClockFrame, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			ClockFrame->SetPadding(FMargin(0.0f));
		}
		if (UBorder* ClockBg = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_ClockBg"))))
		{
			UTexture2D* ClockTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_ClockHousing.T_UI_ClockHousing"));
			ShiftPixelStyle::ApplyNineSliceBorder(
				ClockBg,
				ClockTex,
				FMargin(0.1875f, 0.25f, 0.1875f, 0.25f),
				ShiftPixelStyle::PanelBg(),
				FLinearColor::White,
				1.0f);
			ClockBg->SetPadding(FMargin(20.0f, 10.0f, 22.0f, 12.0f));
		}

		// 事件框与弹窗黄铜双线分隔条
		if (UBorder* EvDiv = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_EventDivider"))))
		{
			ShiftPixelStyle::ApplyBrassDivider(EvDiv);
		}
		if (USizeBox* EvDivSize = Cast<USizeBox>(WidgetTree->FindWidget(TEXT("Size_EventDivider"))))
		{
			EvDivSize->SetHeightOverride(12.0f);
		}
		if (UBorder* ModalDiv = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_ModalDivider"))))
		{
			ShiftPixelStyle::ApplyBrassDivider(ModalDiv);
		}

		// 底部轻量操作提示半透明像素胶囊
		if (UBorder* TipsPill = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_BotTipsPill"))))
		{
			ShiftPixelStyle::ApplyChipPill(TipsPill, FLinearColor(0.03f, 0.04f, 0.09f, 0.88f), FMargin(14.0f, 4.0f, 14.0f, 4.0f));
		}

		// 机械 SHIFT 键帽内嵌像素上箭头图标
		if (UImage* ShiftArrowImg = Cast<UImage>(WidgetTree->FindWidget(TEXT("Img_ShiftArrow"))))
		{
			UTexture2D* ArrowTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_Icon_ShiftArrow.T_Icon_ShiftArrow"));
			ShiftMainUIInternal::ApplyCrispImage(ShiftArrowImg, ArrowTex, FVector2D(16.0f, 16.0f));
		}
	}

	// 顶栏属性图标严格 1x 原生 32x32 清晰渲染（告别 24x24 非整数糊边！）
	ShiftMainUIInternal::ApplyCrispImage(Img_IconSan, Tex_IconSan, FVector2D(32.0f, 32.0f));
	ShiftMainUIInternal::ApplyCrispImage(Img_IconEnergy, Tex_IconSan, FVector2D(32.0f, 32.0f));
	ShiftMainUIInternal::ApplyCrispImage(Img_IconBlame, Tex_IconBlame, FVector2D(32.0f, 32.0f));
	ShiftMainUIInternal::ApplyCrispImage(Img_IconKPI, Tex_IconKPI, FVector2D(32.0f, 32.0f));

	// 中央极简事件框尺寸 680x272（确保 128x128 2x 头像 + 10px 相框严格 1:1 正方形不被压扁，同时释放左右 3D 同事立牌视野！）
	if (Panel_EventBox)
	{
		if (UCanvasPanelSlot* EventCanvasSlot = Cast<UCanvasPanelSlot>(Panel_EventBox->Slot))
		{
			EventCanvasSlot->SetAnchors(FAnchors(0.5f, 0.295f, 0.5f, 0.295f));
			EventCanvasSlot->SetSize(FVector2D(680.0f, 272.0f));
		}
	}
	// 二段交锋面板尺寸 800x436（确保 ShiftResult 双 148x148 头像框均保持严格 1:1 比例不被纵向挤压）
	if (Panel_InteractionBox)
	{
		if (UCanvasPanelSlot* InterCanvasSlot = Cast<UCanvasPanelSlot>(Panel_InteractionBox->Slot))
		{
			InterCanvasSlot->SetAnchors(FAnchors(0.5f, 0.345f, 0.5f, 0.345f));
			InterCanvasSlot->SetSize(FVector2D(800.0f, 436.0f));
		}
	}
	if (Size_ModalBox)
	{
		Size_ModalBox->SetWidthOverride(700.0f);
	}

	// 初始化拖拽角标胶囊（黄铜金像素胶囊）
	if (WidgetTree)
	{
		if (UBorder* DropBg = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_DropBadgeBg"))))
		{
			ShiftPixelStyle::ApplyChipPill(DropBg, ShiftPixelStyle::BrassGold(), FMargin(10.0f, 3.0f, 10.0f, 3.0f));
		}
		if (UBorder* DropOuter = Cast<UBorder>(Panel_DropBadge))
		{
			ShiftPixelStyle::ApplyNineSliceBorder(DropOuter, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			DropOuter->SetPadding(FMargin(0.0f));
		}
	}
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

	// 腹黑模式全屏漫画红黑四角警戒暗角框（T_UI_DarkVignetteCorner @ 2x，中心完全透明！）
	if (Border_DarkModeFrame)
	{
		UTexture2D* DarkVignetteTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_DarkVignetteCorner.T_UI_DarkVignetteCorner"));
		if (DarkVignetteTex)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(
				Border_DarkModeFrame,
				DarkVignetteTex,
				FMargin(0.375f),
				FLinearColor::Transparent,
				FLinearColor::White,
				1.0f);
		}
		else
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
		}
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
	if (Btn_KeepOption)    { Btn_KeepOption->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnKeepOptionClicked); }
	if (Btn_ShiftOption)   { Btn_ShiftOption->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnShiftOptionClicked); }
	if (Btn_ConfirmResult) { Btn_ConfirmResult->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnConfirmResultClicked); }
	if (Btn_EndPhase)      { Btn_EndPhase->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnEndPhaseClicked); }
	if (Btn_ShiftToggle)   { Btn_ShiftToggle->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnShiftButtonClicked); }
	if (Btn_ModalConfirm)  { Btn_ModalConfirm->OnClicked.AddUniqueDynamic(this, &UShiftMainWidget::OnModalConfirmClicked); }

	if (Txt_BotTips)
	{
		Txt_BotTips->SetText(FText::FromString(TEXT("左键拖牌出牌  ·  右键翻面  ·  [Space] 阶段结束")));
		Txt_BotTips->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
	}
	if (Txt_ActionEcho)
	{
		Txt_ActionEcho->SetText(FText::GetEmpty());
		Txt_ActionEcho->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Lime()));
	}
	if (WidgetTree)
	{
		if (UBorder* EchoPill = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_ActionEchoPill"))))
		{
			EchoPill->SetVisibility(ESlateVisibility::Collapsed);
		}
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

	if (Btn_KeepOption)    { Btn_KeepOption->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnKeepOptionClicked); }
	if (Btn_ShiftOption)   { Btn_ShiftOption->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnShiftOptionClicked); }
	if (Btn_ConfirmResult) { Btn_ConfirmResult->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnConfirmResultClicked); }
	if (Btn_EndPhase)      { Btn_EndPhase->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnEndPhaseClicked); }
	if (Btn_ShiftToggle)   { Btn_ShiftToggle->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnShiftButtonClicked); }
	if (Btn_ModalConfirm)  { Btn_ModalConfirm->OnClicked.RemoveDynamic(this, &UShiftMainWidget::OnModalConfirmClicked); }

	Super::NativeDestruct();
}

void UShiftMainWidget::ApplyHUDTextStyles()
{
	const FVector2D SmShadow(1.0f, 1.0f);
	const FVector2D LgShadow(2.0f, 2.0f);

	// 严格对齐 Zpix 像素字体清晰字号 4 档：9pt / 12pt / 15pt / 18pt！
	// TopBar
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_Energy, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_Blame, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_KPI, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftClock, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftPhase, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ColleagueLi, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ColleagueZhang, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ColleagueChen, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_TargetTagLi, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_TargetTagZhang, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_TargetTagChen, PixelFontAsset, 9.0f, SmShadow);

	// Stage EventBox (极简清晰台词层次)
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventSpeaker, PixelFontAsset, 15.0f, LgShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventSpeakerRole, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventType, PixelFontAsset, 9.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventDialogue, PixelFontAsset, 15.0f, LgShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventReaction, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventStatus, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EventPhaseInfo, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_DropBadge, PixelFontAsset, 12.0f, FVector2D::ZeroVector);

	// InteractionBox
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ResponderName, PixelFontAsset, 12.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_NpcReply, PixelFontAsset, 15.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ChoiceHint, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_KeepKeyTag, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_KeepOptionSay, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftKeyTag, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftOptionSay, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ResultDetail, PixelFontAsset, 12.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ResultContinueHint, PixelFontAsset, 12.0f, FVector2D::ZeroVector);

	// Hand & EndPhase Punch-Ticket Card
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EndPhaseIcon, PixelFontAsset, 15.0f, LgShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EndPhaseLabel, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EndPhaseSub, PixelFontAsset, 9.0f, SmShadow);

	// BotBar
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftKeycap, PixelFontAsset, 12.0f, FVector2D::ZeroVector);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_BotTips, PixelFontAsset, 9.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ActionEcho, PixelFontAsset, 12.0f, SmShadow);

	// Modal Overlay
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ModalTitle, PixelFontAsset, 18.0f, LgShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ModalBody, PixelFontAsset, 12.0f, SmShadow);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_ModalFooter, PixelFontAsset, 12.0f, FVector2D::ZeroVector);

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
			BlockWidget->SetLineHeightPercentage(1.30f);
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

	// ==================== 1. 悬浮三岛顶栏：立体 LED 像素仪表格 + 复古打卡钟 + 迷你黑锅工牌 ====================
	const bool bLowEnergy = (Attr.Energy <= 2);
	const bool bHighBlame = (Attr.Blame >= FMath::Max(1, MaxBlame - 2));

	if (Txt_Energy)
	{
		Txt_Energy->SetText(FText::FromString(FString::Printf(TEXT("精力 %d/%d"), Attr.Energy, MaxEnergy)));
		Txt_Energy->SetColorAndOpacity(FSlateColor(bLowEnergy ? ShiftPixelStyle::Red() : ShiftPixelStyle::PaperCream()));
	}
	if (Txt_Blame)
	{
		Txt_Blame->SetText(FText::FromString(FString::Printf(TEXT("黑锅 %d/%d"), Attr.Blame, MaxBlame)));
		Txt_Blame->SetColorAndOpacity(FSlateColor(bHighBlame ? ShiftPixelStyle::Red() : ShiftPixelStyle::PaperCream()));
	}
	if (Txt_KPI)
	{
		Txt_KPI->SetText(FText::FromString(FString::Printf(TEXT("KPI %d/%d"), Attr.KPI, MaxKPI)));
		Txt_KPI->SetColorAndOpacity(FSlateColor(Attr.KPI >= MaxKPI ? ShiftPixelStyle::Lime() : ShiftPixelStyle::PaperCream()));
	}

	ApplyCrispImage(Img_IconSan, Tex_IconSan, FVector2D(32.0f, 32.0f));
	ApplyCrispImage(Img_IconEnergy, Tex_IconSan, FVector2D(32.0f, 32.0f));
	ApplyCrispImage(Img_IconBlame, Tex_IconBlame, FVector2D(32.0f, 32.0f));
	ApplyCrispImage(Img_IconKPI, Tex_IconKPI, FVector2D(32.0f, 32.0f));

	UTexture2D* PipEnergyTex    = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_Pip_Energy.T_UI_Pip_Energy"));
	UTexture2D* PipBlameTex     = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_Pip_Blame.T_UI_Pip_Blame"));
	UTexture2D* PipBlameCritTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_Pip_BlameCrit.T_UI_Pip_BlameCrit"));
	UTexture2D* PipKPITex       = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_Pip_KPI.T_UI_Pip_KPI"));
	UTexture2D* PipEmptyTex     = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_Pip_Empty.T_UI_Pip_Empty"));

	const FVector2D LedPipSize(14.0f, 18.0f); // 7x9 @ 2x 严格整数倍率！

	if (Box_EnergyBar)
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
			PopulatePixelSpriteBar(WidgetTree, Box_EnergyBar, Pips, LedPipSize, 2.0f);
		}
		else
		{
			TArray<FLinearColor> EnergySegments;
			for (int32 i = 0; i < MaxEnergy; ++i)
			{
				EnergySegments.Add(i < Attr.Energy ? (bLowEnergy ? ShiftPixelStyle::Red() : ShiftPixelStyle::Sky()) : ShiftPixelStyle::BarTrackBg());
			}
			PopulatePixelBar(Box_EnergyBar, EnergySegments, FVector2D(14.0f, 14.0f));
		}
	}

	if (Box_BlameBar)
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
			PopulatePixelSpriteBar(WidgetTree, Box_BlameBar, Pips, LedPipSize, 2.0f);
		}
		else
		{
			TArray<FLinearColor> BlameSegments;
			for (int32 i = 0; i < MaxBlame; ++i)
			{
				BlameSegments.Add(i < Attr.Blame ? (bHighBlame ? ShiftPixelStyle::Red() : ShiftPixelStyle::Orange()) : ShiftPixelStyle::BarTrackBg());
			}
			PopulatePixelBar(Box_BlameBar, BlameSegments, FVector2D(14.0f, 14.0f));
		}
	}

	if (Box_KPIBar)
	{
		if (PipKPITex && PipEmptyTex)
		{
			TArray<UTexture2D*> Pips;
			Pips.Reserve(MaxKPI);
			for (int32 i = 0; i < MaxKPI; ++i)
			{
				Pips.Add(i < Attr.KPI ? PipKPITex : PipEmptyTex);
			}
			PopulatePixelSpriteBar(WidgetTree, Box_KPIBar, Pips, LedPipSize, 2.0f);
		}
		else
		{
			TArray<FLinearColor> KPISegments;
			for (int32 i = 0; i < MaxKPI; ++i)
			{
				KPISegments.Add(i < Attr.KPI ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BarTrackBg());
			}
			PopulatePixelBar(Box_KPIBar, KPISegments, FVector2D(14.0f, 14.0f));
		}
	}

	if (Txt_ShiftClock)
	{
		Txt_ShiftClock->SetText(FText::FromString(FString::Printf(
			TEXT("%s · %s"),
			*Subsystem->GetDayNameText().ToString(),
			*Subsystem->GetPhaseTimeText().ToString())));
		Txt_ShiftClock->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassGold()));
	}

	const bool bDarkNow = Subsystem->IsDarkFaceMode();
	if (WidgetTree)
	{
		if (UBorder* AttPill = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_AttitudePill"))))
		{
			ShiftPixelStyle::ApplyChipPill(
				AttPill,
				bDarkNow ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::OceanBlue(),
				FMargin(8.0f, 1.0f, 8.0f, 1.0f));
		}
	}
	if (Txt_ShiftPhase)
	{
		Txt_ShiftPhase->SetText(FText::FromString(bDarkNow ? TEXT("里 · 腹黑甩锅") : TEXT("表 · 老实认怂")));
		Txt_ShiftPhase->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
	}

	if (Box_PhaseDots)
	{
		UTexture2D* DotDone = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_PhaseDot_Done.T_UI_PhaseDot_Done"));
		UTexture2D* DotNow  = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_PhaseDot_Now.T_UI_PhaseDot_Now"));
		UTexture2D* DotTodo = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_PhaseDot_Todo.T_UI_PhaseDot_Todo"));
		if (DotDone && DotNow && DotTodo)
		{
			TArray<UTexture2D*> DotSprites;
			DotSprites.Reserve(MaxPhases);
			for (int32 PhaseIdx = 0; PhaseIdx < MaxPhases; ++PhaseIdx)
			{
				DotSprites.Add(PhaseIdx < CurPhase ? DotDone : (PhaseIdx == CurPhase ? DotNow : DotTodo));
			}
			PopulatePixelSpriteBar(WidgetTree, Box_PhaseDots, DotSprites, FVector2D(16.0f, 12.0f), 4.0f); // 8x6 @ 2x
		}
		else
		{
			TArray<FLinearColor> PhaseDotColors;
			for (int32 PhaseIdx = 0; PhaseIdx < MaxPhases; ++PhaseIdx)
			{
				PhaseDotColors.Add(PhaseIdx < CurPhase ? ShiftPixelStyle::Green() : (PhaseIdx == CurPhase ? ShiftPixelStyle::Yellow() : ShiftPixelStyle::Dim()));
			}
			PopulatePixelBar(Box_PhaseDots, PhaseDotColors, FVector2D(12.0f, 8.0f));
		}
	}

	// ==================== 2. 中央极简事件框（只展示台词，瘦身透出 3D 工位舞台） ====================
	if (Panel_EventBox)
	{
		Panel_EventBox->SetVisibility(FlowState == EShiftFlowState::HandReady
			? ESlateVisibility::Visible
			: ESlateVisibility::Collapsed);
	}
	UpdateEventBoxDropHighlight(bIsDropZoneHovered);

	const FShiftEventDefinition& CurrentEvent = Subsystem->GetCurrentEvent();
	const FString EventTypeTagStr = GetEventTypeShortTag(CurrentEvent.EventType);

	if (WidgetTree)
	{
		if (UBorder* OldTypeFrame = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_EventTypeFrame"))))
		{
			ShiftPixelStyle::ApplyNineSliceBorder(OldTypeFrame, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			OldTypeFrame->SetPadding(FMargin(0.0f));
		}
	}

	if (Border_EventTypeTag)
	{
		FLinearColor TypePillCol = ShiftPixelStyle::BrassGold();
		if (CurrentEvent.EventType == EShiftEventType::TypeB)
		{
			TypePillCol = ShiftPixelStyle::Orange();
		}
		else if (CurrentEvent.EventType == EShiftEventType::TypeC)
		{
			TypePillCol = ShiftPixelStyle::SteelLight();
		}
		ShiftPixelStyle::ApplyChipPill(Border_EventTypeTag, TypePillCol, FMargin(9.0f, 2.0f, 9.0f, 2.0f));
	}

	if (Txt_EventType)
	{
		Txt_EventType->SetText(FText::FromString(EventTypeTagStr));
		const bool bUseDarkText = (CurrentEvent.EventType == EShiftEventType::TypeA);
		Txt_EventType->SetColorAndOpacity(FSlateColor(
			bUseDarkText ? ShiftPixelStyle::InkDark() : ShiftPixelStyle::PureWhite()));
		ShiftPixelStyle::ApplyPixelTextStyle(
			Txt_EventType,
			PixelFontAsset,
			9.0f,
			bUseDarkText ? FVector2D::ZeroVector : FVector2D(1.0f, 1.0f));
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
		Txt_EventSpeaker->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassGold()));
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
			Txt_EventSpeakerRole->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::SteelHighlight()));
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
		FMargin(10.0f),
		FMargin(6.0f),
		1.0f);
	ApplyCrispImage(Img_EventAvatar, EventSpeakerTex, FVector2D(128.0f, 128.0f));

	if (Txt_EventDialogue)
	{
		Txt_EventDialogue->SetText(FText::FromString(SanitizePixelString(CurrentEvent.DialogueText.ToString())));
		Txt_EventDialogue->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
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
			? FText::FromString(TEXT("已应对 · 可继续拖牌或按 [Space] 进入下阶段"))
			: FText::FromString(TEXT("▲ 拖拽切题手牌至此出牌 · 或按 [Space] 硬扛摸鱼")));
		Txt_EventStatus->SetColorAndOpacity(FSlateColor(
			bResolved ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassGold()));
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

	// ==================== 3. 中央二段交锋抉择与揭晓面板（暗紫警示钢框 + 专属像素按钮） ====================
	const bool bInInteraction = (FlowState == EShiftFlowState::ShiftChoosing || FlowState == EShiftFlowState::ShiftResult);
	if (Panel_InteractionBox)
	{
		Panel_InteractionBox->SetVisibility(bInInteraction
			? ESlateVisibility::Visible
			: ESlateVisibility::Collapsed);
	}

	if (bInInteraction)
	{
		UTexture2D* InterFrameTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_DialogFrame_Dark.T_UI_DialogFrame_Dark"));
		ApplyFramedPanelTriple(
			Border_InterShadow,
			Border_InterFrame,
			Border_InterBg,
			InterFrameTex ? InterFrameTex : Tex_UIDialogFrame.Get(),
			FMargin(0.20833f),
			ShiftPixelStyle::PanelBg(),
			FMargin(24.0f, 18.0f, 28.0f, 22.0f),
			FLinearColor::White,
			ShiftPixelStyle::Black(),
			4.0f,
			1.0f);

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
			FMargin(10.0f),
			FMargin(5.0f),
			1.0f);
		ApplyCrispImage(Img_ResponderAvatar, ResponderTex, FVector2D(128.0f, 128.0f));

		ApplySpeechBubblePair(
			Border_NpcBubbleFrame,
			Border_NpcBubble,
			Tex_UIBubbleLight,
			ShiftPixelStyle::BubbleFrontBg(),
			FMargin(14.0f, 10.0f, 14.0f, 18.0f));

		if (Txt_ResponderName)
		{
			const bool bSpeakerOnWhite = IsWidgetInsideAncestor(Txt_ResponderName, Border_NpcBubble);
			Txt_ResponderName->SetText(FText::FromString(FString::Printf(TEXT("%s："), *EffectiveSpeaker.ToString())));
			Txt_ResponderName->SetColorAndOpacity(FSlateColor(
				bSpeakerOnWhite ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::BrassGold()));
			ShiftPixelStyle::ApplyPixelTextStyle(
				Txt_ResponderName,
				PixelFontAsset,
				12.0f,
				bSpeakerOnWhite ? FVector2D::ZeroVector : FVector2D(1.0f, 1.0f));
		}

		if (Txt_NpcReply)
		{
			const bool bReplyOnWhite = (Border_NpcBubble != nullptr) || IsWidgetInsideAncestor(Txt_NpcReply, Border_NpcBubble);
			Txt_NpcReply->SetText(FText::FromString(SanitizePixelString(Inter.CurrentBranch.ReplyText.ToString())));
			Txt_NpcReply->SetColorAndOpacity(FSlateColor(
				bReplyOnWhite ? ShiftPixelStyle::BubbleInk() : ShiftPixelStyle::PaperCream()));
			ShiftPixelStyle::ApplyPixelTextStyle(
				Txt_NpcReply,
				PixelFontAsset,
				15.0f,
				bReplyOnWhite ? FVector2D::ZeroVector : FVector2D(1.0f, 1.0f));
		}

		const bool bIsChoosing = (FlowState == EShiftFlowState::ShiftChoosing);
		if (Txt_ChoiceHint)
		{
			Txt_ChoiceHint->SetVisibility(bIsChoosing
				? ESlateVisibility::SelfHitTestInvisible
				: ESlateVisibility::Collapsed);
			Txt_ChoiceHint->SetText(FText::FromString(TEXT("察言观色：只看对方神态台词，决定顺着演还是按 SHIFT 当场变脸！")));
			Txt_ChoiceHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
		}

		if (Panel_ChoiceButtons)
		{
			Panel_ChoiceButtons->SetVisibility(bIsChoosing
				? ESlateVisibility::SelfHitTestInvisible
				: ESlateVisibility::Collapsed);
		}

		// 彻底告别纯色方块：二段抉择双大按钮换装专属 T_UI_ChoiceKeep & T_UI_ChoiceShift（96x48 @ 2x）
		UTexture2D* ChoiceKeepTex  = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_ChoiceKeep.T_UI_ChoiceKeep"));
		UTexture2D* ChoiceShiftTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_ChoiceShift.T_UI_ChoiceShift"));
		StyleButtonWithNineSlice(
			WidgetTree,
			TEXT("Border_KeepShadow"), TEXT("Border_KeepFrame"), TEXT("Border_KeepOptionBg"),
			Btn_KeepOption,
			ChoiceKeepTex,
			FMargin(0.16667f, 0.25f, 0.16667f, 0.25f),
			ShiftPixelStyle::KeepOptBg(),
			FMargin(16.0f, 12.0f, 18.0f, 14.0f),
			1.0f);
		StyleButtonWithNineSlice(
			WidgetTree,
			TEXT("Border_ShiftShadow"), TEXT("Border_ShiftFrame"), TEXT("Border_ShiftOptionBg"),
			Btn_ShiftOption,
			ChoiceShiftTex,
			FMargin(0.16667f, 0.25f, 0.16667f, 0.25f),
			ShiftPixelStyle::ShiftOptBg(),
			FMargin(16.0f, 12.0f, 18.0f, 14.0f),
			1.0f);

		if (WidgetTree)
		{
			if (UBorder* KFrm = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_KeepKeyFrame"))))
			{
				ShiftPixelStyle::ApplyNineSliceBorder(KFrm, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				KFrm->SetPadding(FMargin(0.0f));
			}
			if (UBorder* SFrm = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_ShiftKeyFrame"))))
			{
				ShiftPixelStyle::ApplyNineSliceBorder(SFrm, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				SFrm->SetPadding(FMargin(0.0f));
			}
		}
		if (Border_KeepKeyChip)
		{
			ShiftPixelStyle::ApplyChipPill(Border_KeepKeyChip, ShiftPixelStyle::OceanBlue(), FMargin(8.0f, 2.0f, 8.0f, 2.0f));
		}
		if (Border_ShiftKeyChip)
		{
			ShiftPixelStyle::ApplyChipPill(Border_ShiftKeyChip, ShiftPixelStyle::CrimsonTag(), FMargin(8.0f, 2.0f, 8.0f, 2.0f));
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
			const FString SayLine = !KeepSayClean.IsEmpty()
				? FString::Printf(TEXT("「%s」"), *KeepSayClean)
				: KeepHeaderStr;
			Txt_KeepOptionSay->SetText(FText::FromString(SayLine));
			Txt_KeepOptionSay->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
		}

		const FShiftReplyChoice& ShiftOpt = Inter.CurrentBranch.ShiftOption;
		const FString ShiftHeaderStr = SanitizePixelString(!ShiftOpt.ChoiceLabel.IsEmpty()
			? ShiftOpt.ChoiceLabel.ToString()
			: FString(TEXT("SHIFT 当场变脸！")));
		const FString ShiftSayClean = SanitizePixelString(ShiftOpt.PlayerSay.ToString());
		if (Txt_ShiftKeyTag)
		{
			Txt_ShiftKeyTag->SetText(FText::FromString(ShiftHeaderStr));
			Txt_ShiftKeyTag->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
		}
		if (Txt_ShiftOptionSay)
		{
			const FString SayLine = !ShiftSayClean.IsEmpty()
				? FString::Printf(TEXT("「%s」"), *ShiftSayClean)
				: ShiftHeaderStr;
			Txt_ShiftOptionSay->SetText(FText::FromString(SayLine));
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
				FMargin(10.0f),
				FMargin(5.0f),
				1.0f);
			ApplyCrispImage(
				Img_PlayerAvatar,
				bShifted ? Tex_SprMeDark.Get() : Tex_SprMe.Get(),
				FVector2D(128.0f, 128.0f));

			ApplySpeechBubblePair(
				Border_RevealBubbleFrame,
				Border_RevealBubble,
				bShifted ? Tex_UIBubbleDark.Get() : Tex_UIBubbleLight.Get(),
				bShifted ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::BubbleFrontBg(),
				FMargin(14.0f, 10.0f, 14.0f, 18.0f));

			RebuildResultDeltaChips(Chosen);

			if (Txt_ResultDetail)
			{
				const FString ChosenSayClean = SanitizePixelString(Chosen.PlayerSay.ToString());
				const FString ChosenResClean = SanitizePixelString(Chosen.ResultSummary.ToString());
				const FString DetailStr = FString::Printf(
					TEXT("你（%s）：「%s」\n%s"),
					bShifted ? TEXT("当场变脸!") : TEXT("顺着说"),
					*ChosenSayClean,
					*ChosenResClean);
				Txt_ResultDetail->SetText(FText::FromString(DetailStr));

				if (Border_RevealBubble)
				{
					Txt_ResultDetail->SetColorAndOpacity(FSlateColor(
						bShifted ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
					ShiftPixelStyle::ApplyPixelTextStyle(
						Txt_ResultDetail,
						PixelFontAsset,
						12.0f,
						bShifted ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
					Txt_ResultDetail->SetLineHeightPercentage(1.30f);
				}
				else
				{
					Txt_ResultDetail->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
				}
			}

			// 结算确认按钮换装厚实 3D 凸起黄铜像素按钮 T_UI_BtnConfirm（64x32 @ 2x）
			UTexture2D* ConfirmBtnTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_BtnConfirm.T_UI_BtnConfirm"));
			StyleButtonWithNineSlice(
				WidgetTree,
				nullptr, TEXT("Border_ConfirmResultFrame"), TEXT("Border_ConfirmResultBg"),
				Btn_ConfirmResult,
				ConfirmBtnTex,
				FMargin(0.21875f, 0.25f, 0.21875f, 0.3125f),
				ShiftPixelStyle::BrassGold(),
				FMargin(22.0f, 8.0f, 22.0f, 12.0f),
				1.0f);

			if (Txt_ResultContinueHint)
			{
				Txt_ResultContinueHint->SetText(FText::FromString(TEXT("点击或按 SHIFT / Space 继续")));
				Txt_ResultContinueHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
				ShiftPixelStyle::ApplyPixelTextStyle(Txt_ResultContinueHint, PixelFontAsset, 12.0f, FVector2D::ZeroVector);
			}
		}
	}

	// ==================== 4. 底部轻量扇形手牌区 & 右侧打卡票行动卡 ====================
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
		FMargin(0.20f, 0.17308f, 0.20f, 0.17308f),
		bPhaseDone ? ShiftPixelStyle::EndCardSafeBg() : ShiftPixelStyle::EndCardBg(),
		FMargin(0.0f),
		FLinearColor::White,
		ShiftPixelStyle::Black(),
		3.0f,
		1.0f);
	if (Border_EndCardBg)
	{
		Border_EndCardBg->SetRenderOpacity(bHandInteractive ? 1.0f : 0.42f);
	}

	// 右侧行动卡换装真实 64x64（32x32 @ 2x）奶茶杯 / 下班绿箭头像素图标，彻底消灭 [摸鱼] ASCII 文字！
	UImage* EndIconImg = WidgetTree
		? Cast<UImage>(WidgetTree->FindWidget(TEXT("Img_EndPhaseIcon")))
		: nullptr;
	if (EndIconImg)
	{
		UTexture2D* EndSprite = bPhaseDone
			? ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_Icon_ClockOut.T_Icon_ClockOut"))
			: ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_Icon_Slacking.T_Icon_Slacking"));
		ApplyCrispImage(EndIconImg, EndSprite, FVector2D(64.0f, 64.0f));
		if (Txt_EndPhaseIcon)
		{
			Txt_EndPhaseIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	else if (Txt_EndPhaseIcon)
	{
		const FString EndIconStr = bPhaseDone
			? (CurPhase >= MaxPhases - 1 ? TEXT("下班") : TEXT(">>"))
			: TEXT("摸鱼");
		Txt_EndPhaseIcon->SetText(FText::FromString(EndIconStr));
		Txt_EndPhaseIcon->SetColorAndOpacity(FSlateColor(bPhaseDone ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassGold()));
	}

	if (WidgetTree)
	{
		if (UTextBlock* EndHeader = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("Txt_EndPhaseHeader"))))
		{
			EndHeader->SetText(FText::FromString(bPhaseDone
				? (CurPhase >= MaxPhases - 1 ? TEXT("准点下班") : TEXT("推进班次"))
				: TEXT("摸鱼通道")));
			EndHeader->SetColorAndOpacity(FSlateColor(bPhaseDone ? ShiftPixelStyle::InkDark() : ShiftPixelStyle::PureWhite()));
			ShiftPixelStyle::ApplyPixelTextStyle(EndHeader, PixelFontAsset, 9.0f, bPhaseDone ? FVector2D::ZeroVector : FVector2D(1.0f, 1.0f));
		}
	}

	if (Txt_EndPhaseLabel)
	{
		Txt_EndPhaseLabel->SetText(FText::FromString(bPhaseDone ? TEXT("下一阶段") : TEXT("硬扛摸鱼")));
		Txt_EndPhaseLabel->SetColorAndOpacity(FSlateColor(bPhaseDone ? ShiftPixelStyle::Lime() : ShiftPixelStyle::BrassGold()));
	}
	if (Txt_EndPhaseSub)
	{
		Txt_EndPhaseSub->SetText(FText::FromString(bPhaseDone
			? TEXT("结束本时段\n[Space]")
			: TEXT("硬扛+1牌\n[Space]")));
		Txt_EndPhaseSub->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::SteelHighlight()));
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
					HSlot->SetPadding(FMargin(8.0f, 0.0f));
					HSlot->SetVerticalAlignment(VAlign_Bottom);
				}
			}
		}
	}

	// 顶栏同事像素工牌与腹黑模式键帽/暗角警戒框刷新
	RefreshAllColleagueBadges();
	RefreshDarkModeVisuals();

	// ==================== 5. 模态弹窗遮罩层（顶部职场通告横幅 + 3D 黄铜确认按键） ====================
	if (Panel_ModalOverlay)
	{
		Panel_ModalOverlay->SetVisibility(FlowState == EShiftFlowState::ModalPopup
			? ESlateVisibility::Visible
			: ESlateVisibility::Collapsed);
	}

	if (FlowState == EShiftFlowState::ModalPopup)
	{
		const FShiftModalData& Modal = Subsystem->GetModalData();
		const bool bDangerModal = (
			Modal.ModalType == EShiftModalType::GameOver_Dismissal ||
			Modal.ModalType == EShiftModalType::GameOver_Overwork ||
			Modal.ModalType == EShiftModalType::ColleagueBoom);

		UTexture2D* ModalFrameTex = bDangerModal
			? ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_DialogFrame_Dark.T_UI_DialogFrame_Dark"))
			: Tex_UIDialogFrame.Get();
		ApplyFramedPanelTriple(
			Border_ModalShadow,
			Border_ModalFrame,
			Border_ModalBg,
			ModalFrameTex ? ModalFrameTex : Tex_UIDialogFrame.Get(),
			FMargin(0.20833f),
			ShiftPixelStyle::PanelBg(),
			FMargin(28.0f, 22.0f, 32.0f, 24.0f),
			FLinearColor::White,
			ShiftPixelStyle::Black(),
			4.0f,
			1.0f);

		// 顶部通告横幅底板（T_UI_ModalHeader / T_UI_ModalHeader_Danger @ 2x）
		if (WidgetTree)
		{
			if (UBorder* ModalHdr = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_ModalHeader"))))
			{
				UTexture2D* HdrTex = bDangerModal
					? ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_ModalHeader_Danger.T_UI_ModalHeader_Danger"))
					: ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_ModalHeader.T_UI_ModalHeader"));
				ShiftPixelStyle::ApplyNineSliceBorder(
					ModalHdr,
					HdrTex,
					FMargin(0.1875f, 0.25f, 0.1875f, 0.25f),
					bDangerModal ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::PanelMid(),
					FLinearColor::White,
					1.0f);
				ModalHdr->SetPadding(FMargin(24.0f, 10.0f, 24.0f, 12.0f));
			}
		}

		if (Txt_ModalTitle)
		{
			Txt_ModalTitle->SetText(FText::FromString(SanitizePixelString(Modal.Title.ToString())));
			FLinearColor ModalTitleColor = ShiftPixelStyle::BrassHighlight();
			if (Modal.ModalType == EShiftModalType::GameOver_Dismissal || Modal.ModalType == EShiftModalType::GameOver_Overwork)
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

		RebuildModalSprites(Modal);

		if (Txt_ModalBody)
		{
			TArray<FString> Lines;
			for (const FText& Line : Modal.BodyText)
			{
				Lines.Add(SanitizePixelString(Line.ToString()));
			}
			Txt_ModalBody->SetText(FText::FromString(FString::Join(Lines, TEXT("\n\n"))));
			Txt_ModalBody->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
		}

		// 弹窗底部确认按键换装厚实凸起黄铜按键 T_UI_BtnConfirm（64x32 @ 2x）
		UTexture2D* ConfirmBtnTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_BtnConfirm.T_UI_BtnConfirm"));
		StyleButtonWithNineSlice(
			WidgetTree,
			nullptr, TEXT("Border_ModalBtnFrame"), TEXT("Border_ModalBtnBg"),
			Btn_ModalConfirm,
			ConfirmBtnTex,
			FMargin(0.21875f, 0.25f, 0.21875f, 0.3125f),
			ShiftPixelStyle::BrassGold(),
			FMargin(28.0f, 10.0f, 28.0f, 14.0f),
			1.0f);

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
				? FString(TEXT("按 SHIFT 或点击继续"))
				: FooterClean;
			Txt_ModalFooter->SetText(FText::FromString(FooterText));
			Txt_ModalFooter->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
			ShiftPixelStyle::ApplyPixelTextStyle(Txt_ModalFooter, PixelFontAsset, 12.0f, FVector2D::ZeroVector);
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

	// 同步顶栏打卡钟里的表/里态胶囊
	if (WidgetTree)
	{
		if (UBorder* AttPill = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_AttitudePill"))))
		{
			ShiftPixelStyle::ApplyChipPill(
				AttPill,
				bIsDarkMode ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::OceanBlue(),
				FMargin(8.0f, 1.0f, 8.0f, 1.0f));
		}
	}
	if (Txt_ShiftPhase)
	{
		Txt_ShiftPhase->SetText(FText::FromString(bIsDarkMode ? TEXT("里 · 腹黑甩锅") : TEXT("表 · 老实认怂")));
	}

	// 左下角独立悬浮 PBT 机械 SHIFT 键帽（88x40 @ 2x，尺寸 216x54，自带状态 LED 指示灯珠！）
	UTexture2D* ActiveKeycapTex = bIsDarkMode ? Tex_UIKeycapDark.Get() : Tex_UIKeycapNormal.Get();
	const FMargin KeycapSliceMargin(0.18182f, 0.25f, 0.18182f, 0.35f);
	const FLinearColor FallbackKeyNormal = bIsDarkMode ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::PaperCream();

	if (ActiveKeycapTex)
	{
		if (Size_ShiftKeycap)
		{
			Size_ShiftKeycap->SetWidthOverride(216.0f);
			Size_ShiftKeycap->SetHeightOverride(54.0f);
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
				ShiftPixelStyle::BrassGold(),
				ShiftPixelStyle::Muted(),
				1.0f);

			FButtonStyle KeyStyle = Btn_ShiftToggle->GetStyle();
			KeyStyle.SetNormalPadding(FMargin(14.0f, bIsDarkMode ? 12.0f : 6.0f, 28.0f, bIsDarkMode ? 8.0f : 14.0f));
			KeyStyle.SetPressedPadding(FMargin(14.0f, 13.0f, 28.0f, 7.0f));
			Btn_ShiftToggle->SetStyle(KeyStyle);
		}
		else if (Border_ShiftKeycap)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(
				Border_ShiftKeycap,
				ActiveKeycapTex,
				KeycapSliceMargin,
				FallbackKeyNormal,
				FLinearColor::White,
				1.0f);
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
		ShiftPixelStyle::ApplyPixelTextStyle(Txt_ShiftKeycap, PixelFontAsset, 12.0f, FVector2D::ZeroVector);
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

	// 1. 头像刷新（32x32 = 64x64 * 0.5 精确整数缩放）
	const FLinearColor AvatarTint = bGone
		? FLinearColor(0.38f, 0.40f, 0.44f, 0.55f)
		: FLinearColor::White;
	ApplyCrispImage(AvatarImg, GetColleagueAvatarTexture(ColleagueId), FVector2D(32.0f, 32.0f), AvatarTint);

	// 2. V2 公司工牌 9-Slice（64x48 @ 2x，Margin = 0.21875, 0.25, 0.21875, 0.25）
	FLinearColor DesiredFillColor = bTargeted ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::SlotDarkBg();
	UTexture2D* ActiveBadgeTex = bTargeted ? Tex_UIBadgeTarget.Get() : Tex_UIBadgeNormal.Get();
	const FMargin BadgeSliceMargin(0.21875f, 0.25f, 0.21875f, 0.25f);
	const FLinearColor BadgeNineSliceTint = (!bTargeted && bBoomWarn)
		? FLinearColor(1.16f, 0.88f, 0.74f, 1.0f)
		: FLinearColor::White;

	if (BadgeBorder)
	{
		BadgeBorder->SetRenderOpacity(bGone ? 0.38f : 1.0f);
		BadgeBorder->SetRenderTranslation(bTargeted ? FVector2D(0.0f, -3.0f) : FVector2D::ZeroVector);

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
					BadgeNineSliceTint,
					1.0f);
				ResolvedFillBorder->SetPadding(FMargin(12.0f, 9.0f, 14.0f, 10.0f));
			}
			else
			{
				ShiftPixelStyle::ApplyNineSliceBorder(
					BadgeBorder,
					ActiveBadgeTex,
					BadgeSliceMargin,
					DesiredFillColor,
					BadgeNineSliceTint,
					1.0f);
			}
		}
	}

	// 3. 真实 16x16 迷你铸铁黑锅像素图标列（彻底替代旧版 12x10 紫方块！）
	if (PotsBox)
	{
		UTexture2D* PotOnTex    = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_MiniPot_On.T_UI_MiniPot_On"));
		UTexture2D* PotWarnTex  = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_MiniPot_Warn.T_UI_MiniPot_Warn"));
		UTexture2D* PotEmptyTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_MiniPot_Empty.T_UI_MiniPot_Empty"));
		if (PotOnTex && PotWarnTex && PotEmptyTex)
		{
			TArray<UTexture2D*> PotSprites;
			PotSprites.Reserve(MaxColBlame);
			for (int32 PotIdx = 0; PotIdx < MaxColBlame; ++PotIdx)
			{
				PotSprites.Add(PotIdx < State.CurrentBlame ? (bBoomWarn ? PotWarnTex : PotOnTex) : PotEmptyTex);
			}
			PopulatePixelSpriteBar(WidgetTree, PotsBox, PotSprites, FVector2D(16.0f, 16.0f), 2.0f);
		}
		else
		{
			const FLinearColor EmptyPotColor = ShiftPixelStyle::BgDark();
			const FLinearColor ActivePotColor = bBoomWarn ? ShiftPixelStyle::Red() : ShiftPixelStyle::Purple();
			TArray<FLinearColor> PotColors;
			for (int32 PotIdx = 0; PotIdx < MaxColBlame; ++PotIdx)
			{
				PotColors.Add(PotIdx < State.CurrentBlame ? ActivePotColor : EmptyPotColor);
			}
			PopulatePixelBar(PotsBox, PotColors, FVector2D(12.0f, 10.0f));
		}
	}

	// 4. 同事姓名与顶班状态文案
	if (NameText)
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
			NameText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
		}
	}

	// 5. 顶部背锅瞄准 / 满锅危胶囊浮标 + 真实像素准星/警告图标（告别 [背锅!] 括号文字）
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

	if (WidgetTree)
	{
		const TCHAR* IconWidgetName = (ColleagueId == EShiftColleagueId::Li)
			? TEXT("Img_TargetIconLi")
			: ((ColleagueId == EShiftColleagueId::Zhang) ? TEXT("Img_TargetIconZhang") : TEXT("Img_TargetIconChen"));
		if (UImage* TargetIcon = Cast<UImage>(WidgetTree->FindWidget(IconWidgetName)))
		{
			if (bShowTag)
			{
				UTexture2D* TagIconTex = bTargeted
					? ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_Icon_TargetCrosshair.T_Icon_TargetCrosshair"))
					: ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_Icon_BoomWarn.T_Icon_BoomWarn"));
				ApplyCrispImage(TargetIcon, TagIconTex, FVector2D(16.0f, 16.0f));
			}
			else
			{
				TargetIcon->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}

	if (TagText)
	{
		if (bShowTag)
		{
			TagText->SetText(FText::FromString(bTargeted ? TEXT("背锅目标") : TEXT("满锅危!")));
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
		if (bShowTag)
		{
			ShiftPixelStyle::ApplyChipPill(
				ResolvedTagBorder,
				bTargeted ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::Orange(),
				FMargin(6.0f, 1.0f, 6.0f, 1.0f));
		}
		ResolvedTagBorder->SetVisibility(bShowTag ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

		if (UBorder* OuterTagFrame = Cast<UBorder>(ResolvedTagBorder->GetParent()))
		{
			if (OuterTagFrame != BadgeBorder && OuterTagFrame != ExplicitFillBorder)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(OuterTagFrame, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				OuterTagFrame->SetPadding(FMargin(0.0f));
				OuterTagFrame->SetVisibility(bShowTag ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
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

	ClearDynamicBoxChildren(TargetBox);

	for (int32 SegIdx = 0; SegIdx < SegmentColors.Num(); ++SegIdx)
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
		UBorder* PillBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UTextBlock* ChipText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (!PillBorder || !ChipText)
		{
			return;
		}

		ShiftPixelStyle::ApplyChipPill(PillBorder, FillColor, FMargin(8.0f, 2.0f, 8.0f, 2.0f));

		ChipText->SetText(FText::FromString(ChipLabel));
		ChipText->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		ShiftPixelStyle::ApplyPixelTextStyle(ChipText, PixelFontAsset, 9.0f, FVector2D(1.0f, 1.0f));
		PillBorder->SetContent(ChipText);

		if (UHorizontalBoxSlot* HSlot = Box_ResultChips->AddChildToHorizontalBox(PillBorder))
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
			FString::Printf(TEXT("KPI%+d"), Delta.KPI),
			Delta.KPI > 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed());
		++BuiltCount;
	}
	if (Delta.Energy != 0)
	{
		AppendPixelChip(
			FString::Printf(TEXT("精力%+d"), Delta.Energy),
			Delta.Energy > 0 ? ShiftPixelStyle::PillSky() : ShiftPixelStyle::PillOrange());
		++BuiltCount;
	}
	if (Delta.Blame != 0)
	{
		AppendPixelChip(
			FString::Printf(TEXT("黑锅%+d"), Delta.Blame),
			Delta.Blame < 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed());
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
			ShiftPixelStyle::PillPurple());
		++BuiltCount;
	}

	if (BuiltCount == 0)
	{
		AppendPixelChip(TEXT("平稳无损"), ShiftPixelStyle::Dim());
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

		// 弹窗立绘严格采用 2x 整数倍率 128x128（或 4 角色同屏时 96? 保持 64x64 @ 1x 或 128x128 @ 2x！）
		// 这里 3~4 个立绘并排在 700px 弹窗内，用 128x128 在 4 角色时 4*152=608 < 640，完美支持 2x 整数倍率！
		const FVector2D ModalMugshotSize(128.0f, 128.0f);
		SpriteSizeBox->SetWidthOverride(ModalMugshotSize.X);
		SpriteSizeBox->SetHeightOverride(ModalMugshotSize.Y);
		ShiftMainUIInternal::ApplyCrispImage(SpriteImage, SpriteTex, ModalMugshotSize, Tint);
		SpriteSizeBox->SetContent(SpriteImage);

		UTexture2D* EffectiveFrameTex = PortraitBoxTex ? PortraitBoxTex : Tex_UIPortraitNormal.Get();
		ShiftPixelStyle::ApplyNineSliceBorder(
			PortraitFrame,
			EffectiveFrameTex,
			FMargin(0.1875f),
			FallbackBoxColor,
			FLinearColor::White,
			1.0f);
		PortraitFrame->SetPadding(FMargin(10.0f));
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
			AppendModalSprite(Tex_SprLi, Tex_UIPortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("老张")))
		{
			AppendModalSprite(Tex_SprZhang, Tex_UIPortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("陈哥")) || TitleStr.Contains(TEXT("王哥")))
		{
			AppendModalSprite(Tex_SprChen, Tex_UIPortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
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
	if (!EchoText.IsEmpty() && Txt_ActionEcho)
	{
		Txt_ActionEcho->SetText(FText::FromString(ShiftMainUIInternal::SanitizePixelString(EchoText.ToString())));
		Txt_ActionEcho->SetColorAndOpacity(FSlateColor(
			bShake ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::Lime()));
		if (WidgetTree)
		{
			if (UBorder* EchoPill = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_ActionEchoPill"))))
			{
				ShiftPixelStyle::ApplyChipPill(
					EchoPill,
					bShake ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::PanelBg(),
					FMargin(12.0f, 4.0f, 12.0f, 4.0f));
				EchoPill->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
		}
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(EchoClearTimerHandle);
			World->GetTimerManager().SetTimer(
				EchoClearTimerHandle,
				this,
				&UShiftMainWidget::ClearActionEchoText,
				2.4f,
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
		UTexture2D* DropTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_DialogFrame_Drop.T_UI_DialogFrame_Drop"));
		UTexture2D* ActiveFrameTex = (bIsHovered && DropTex) ? DropTex : Tex_UIDialogFrame.Get();
		ShiftMainUIInternal::ApplyFramedPanelTriple(
			Border_EventShadow,
			Border_EventFrame,
			Border_EventBg,
			ActiveFrameTex,
			FMargin(0.20833f),
			ShiftPixelStyle::PanelBg(),
			FMargin(24.0f, 16.0f, 26.0f, 18.0f),
			FLinearColor::White,
			bIsHovered ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::Black(),
			4.0f,
			1.0f);
	}
	else if (Border_EventFrame)
	{
		Border_EventFrame->SetBrushColor(bIsHovered
			? ShiftPixelStyle::BrassGold()
			: ShiftPixelStyle::Black());
	}
}

void UShiftMainWidget::ClearActionEchoText()
{
	if (Txt_ActionEcho)
	{
		Txt_ActionEcho->SetText(FText::GetEmpty());
	}
	if (WidgetTree)
	{
		if (UBorder* EchoPill = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_ActionEchoPill"))))
		{
			EchoPill->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UShiftMainWidget::ReturnFocusToGameViewport() const
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}
