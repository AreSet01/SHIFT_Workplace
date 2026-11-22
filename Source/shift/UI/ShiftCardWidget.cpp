#include "UI/ShiftCardWidget.h"
#include "UI/ShiftCardDragDropOp.h"
#include "UI/ShiftPixelStyle.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"

namespace ShiftCardUIInternal
{
	static FString GetEventTypeShortLabel(EShiftEventType Type)
	{
		switch (Type)
		{
		case EShiftEventType::TypeA: return TEXT("稳步推进");
		case EShiftEventType::TypeB: return TEXT("翻车倒后");
		case EShiftEventType::TypeC: return TEXT("飞来横事");
		default: return TEXT("未知");
		}
	}

	static FString GetEventTypeCompactChipTag(EShiftEventType Type)
	{
		switch (Type)
		{
		case EShiftEventType::TypeA: return TEXT("推进");
		case EShiftEventType::TypeB: return TEXT("翻车");
		case EShiftEventType::TypeC: return TEXT("横事");
		default: return TEXT("未知");
		}
	}

	static FString StripLeadingBracketPrefix(const FString& RawTitle)
	{
		FString Cleaned = RawTitle;
		Cleaned.TrimStartAndEndInline();

		bool bStripped = true;
		while (bStripped)
		{
			bStripped = false;
			if (Cleaned.StartsWith(TEXT("[")))
			{
				int32 CloseIdx = INDEX_NONE;
				if (Cleaned.FindChar(TEXT(']'), CloseIdx) && CloseIdx > 0)
				{
					Cleaned.RightChopInline(CloseIdx + 1, EAllowShrinking::No);
					Cleaned.TrimStartInline();
					bStripped = true;
				}
			}
			else if (Cleaned.StartsWith(TEXT("【")))
			{
				int32 CloseIdx = INDEX_NONE;
				if (Cleaned.FindChar(TEXT('】'), CloseIdx) && CloseIdx > 0)
				{
					Cleaned.RightChopInline(CloseIdx + 1, EAllowShrinking::No);
					Cleaned.TrimStartInline();
					bStripped = true;
				}
			}
		}

		return Cleaned.IsEmpty() ? RawTitle : Cleaned;
	}

	static FString GetColleagueFallbackName(EShiftColleagueId Id)
	{
		switch (Id)
		{
		case EShiftColleagueId::Li:    return TEXT("小李");
		case EShiftColleagueId::Zhang: return TEXT("老张");
		case EShiftColleagueId::Chen:  return TEXT("陈哥");
		default: return FString();
		}
	}

	static FString FormatSideEffectPreview(const FShiftCardSide& Side, const FString& TargetShortName)
	{
		TArray<FString> Parts;
		if (Side.CardAttribute.KPI != 0)
		{
			Parts.Add(FString::Printf(TEXT("KPI%+d"), Side.CardAttribute.KPI));
		}
		if (Side.CardAttribute.Energy != 0)
		{
			Parts.Add(FString::Printf(TEXT("精力%+d"), Side.CardAttribute.Energy));
		}
		if (Side.CardAttribute.Blame != 0)
		{
			Parts.Add(FString::Printf(TEXT("黑锅%+d"), Side.CardAttribute.Blame));
		}
		if (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame != 0 && !TargetShortName.IsEmpty())
		{
			Parts.Add(FString::Printf(TEXT("%s锅%+d"), *TargetShortName, Side.ColleagueBlame));
		}
		return Parts.IsEmpty() ? TEXT("平稳过渡") : FString::Join(Parts, TEXT(" "));
	}

	/** 计算轻量扇形微倾角度与弧形纵偏移（返回 X=AngleDeg, Y=ArcYOffset） */
	static FVector2D ComputeCardFanPose(int32 HandIdx, int32 TotalCount)
	{
		if (TotalCount <= 1 || HandIdx < 0)
		{
			return FVector2D::ZeroVector;
		}
		const float Center = static_cast<float>(TotalCount - 1) * 0.5f;
		const float Rel = static_cast<float>(HandIdx) - Center;
		const float AngleDeg = FMath::Clamp(Rel * 1.45f, -3.2f, 3.2f);
		const float ArcYOffset = Rel * Rel * 2.2f;
		return FVector2D(AngleDeg, ArcYOffset);
	}

	static void DestroySubtree(UWidgetTree* Tree, UWidget* Node)
	{
		if (!Tree || !Node)
		{
			return;
		}
		if (UPanelWidget* Panel = Cast<UPanelWidget>(Node))
		{
			for (int32 i = Panel->GetChildrenCount() - 1; i >= 0; --i)
			{
				DestroySubtree(Tree, Panel->GetChildAt(i));
			}
			Panel->ClearChildren();
		}
		Tree->RemoveWidget(Node);
	}

	static void RebuildEffectChipPills(
		UWidgetTree* Tree,
		UHorizontalBox* ChipBox,
		const FShiftCardSide& Side,
		const FString& TargetShortName,
		UObject* PixelFont)
	{
		if (!Tree || !ChipBox)
		{
			return;
		}

		for (int32 i = ChipBox->GetChildrenCount() - 1; i >= 0; --i)
		{
			DestroySubtree(Tree, ChipBox->GetChildAt(i));
		}
		ChipBox->ClearChildren();

		auto AddPill = [Tree, ChipBox, PixelFont](const FString& Label, const FLinearColor& FillCol)
		{
			UBorder* Pill = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
			UTextBlock* Txt = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			if (!Pill || !Txt)
			{
				return;
			}

			ShiftPixelStyle::ApplyChipPill(Pill, FillCol, FMargin(4.0f, 1.0f, 4.0f, 1.0f));
			Txt->SetText(FText::FromString(Label));
			Txt->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
			ShiftPixelStyle::ApplyPixelTextStyle(Txt, PixelFont, 9.0f, FVector2D(1.0f, 1.0f));
			Pill->SetContent(Txt);

			if (UHorizontalBoxSlot* HSlot = ChipBox->AddChildToHorizontalBox(Pill))
			{
				HSlot->SetPadding(FMargin(0.0f, 0.0f, 3.0f, 0.0f));
				HSlot->SetVerticalAlignment(VAlign_Center);
			}
		};

		int32 Count = 0;
		if (Side.CardAttribute.KPI != 0)
		{
			AddPill(
				FString::Printf(TEXT("KPI%+d"), Side.CardAttribute.KPI),
				Side.CardAttribute.KPI > 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed());
			++Count;
		}
		if (Side.CardAttribute.Energy != 0)
		{
			AddPill(
				FString::Printf(TEXT("精%+d"), Side.CardAttribute.Energy),
				Side.CardAttribute.Energy > 0 ? ShiftPixelStyle::PillSky() : ShiftPixelStyle::PillOrange());
			++Count;
		}
		if (Side.CardAttribute.Blame != 0)
		{
			AddPill(
				FString::Printf(TEXT("锅%+d"), Side.CardAttribute.Blame),
				Side.CardAttribute.Blame < 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed());
			++Count;
		}
		if (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame != 0 && !TargetShortName.IsEmpty())
		{
			AddPill(
				FString::Printf(TEXT("%s%+d"), *TargetShortName, Side.ColleagueBlame),
				ShiftPixelStyle::PillPurple());
			++Count;
		}
		if (Count == 0)
		{
			AddPill(TEXT("平稳"), ShiftPixelStyle::PillSlate());
		}
	}
}

void UShiftCardWidget::SetupCardView(
	int32 InHandIndex,
	const FShiftHandCardInstance& InInstance,
	const FShiftCardDefinition& InDef,
	bool bInCanPlay,
	bool bInIsRelevant,
	bool bInIsDragVisual)
{
	using namespace ShiftCardUIInternal;

	HandIndex = InHandIndex;
	CardInstanceId = InInstance.InstanceId;
	bIsFlipped = InInstance.bIsFlipped;
	bCanPlay = bInCanPlay;
	bCardRelevant = bInIsRelevant;
	bIsDragVisual = bInIsDragVisual;

	const FShiftCardSide& Side = bIsFlipped ? InDef.BackSide : InDef.FrontSide;
	ActiveTargetColleagueId = Side.TargetColleagueId;

	// 解析目标同事短名
	FString TargetShortName;
	if (Side.TargetColleagueId != EShiftColleagueId::None)
	{
		if (const UGameInstance* GI = GetGameInstance())
		{
			if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
			{
				if (const UShiftGameDataAsset* GameData = Subsystem->GetGameData())
				{
					FShiftColleagueDefinition ColDef;
					if (GameData->GetColleagueDefinition(Side.TargetColleagueId, ColDef))
					{
						TargetShortName = ColDef.ShortName.ToString();
					}
				}
			}
		}
		if (TargetShortName.IsEmpty())
		{
			TargetShortName = GetColleagueFallbackName(Side.TargetColleagueId);
		}
	}

	const FString EffectPreview = FormatSideEffectPreview(Side, TargetShortName);

	// 1. 顶部深色标题带：完整显示牌名（0 截断；取消硬裁切避免扇形微倾时削顶）
	if (Txt_CardTitle)
	{
		const FString DisplayTitle = StripLeadingBracketPrefix(InDef.CardTitle.ToString());
		Txt_CardTitle->SetText(FText::FromString(DisplayTitle));
		Txt_CardTitle->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::TitleCream()));
		Txt_CardTitle->SetClipping(EWidgetClipping::Inherit);
		Txt_CardTitle->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	}

	// 2. 适配事件类型标签胶囊（专精切题翠绿 / 通用深灰蓝 / 不切题警戒红）
	FString ChipFitLabel;
	FString FullFitLabel;
	if (InDef.FitEventTypes.IsEmpty())
	{
		ChipFitLabel = TEXT("通用");
		FullFitLabel = TEXT("[通用卡牌]");
	}
	else
	{
		TArray<FString> FullFitNames;
		TArray<FString> CompactFitNames;
		for (EShiftEventType EvType : InDef.FitEventTypes)
		{
			FullFitNames.Add(GetEventTypeShortLabel(EvType));
			CompactFitNames.Add(GetEventTypeCompactChipTag(EvType));
		}
		FullFitLabel = FString::Printf(TEXT("[%s]"), *FString::Join(FullFitNames, TEXT(" / ")));
		if (!bCardRelevant)
		{
			ChipFitLabel = TEXT("不切题!");
			FullFitLabel += TEXT(" · 不切题!");
		}
		else
		{
			ChipFitLabel = FString::Join(CompactFitNames, TEXT("·"));
		}
	}

	if (WidgetTree)
	{
		if (UBorder* OldFitFrame = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_FitFrame"))))
		{
			ShiftPixelStyle::ApplyNineSliceBorder(OldFitFrame, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			OldFitFrame->SetPadding(FMargin(0.0f));
		}
		if (UBorder* OldSideFrame = Cast<UBorder>(WidgetTree->FindWidget(TEXT("Border_SideFrame"))))
		{
			ShiftPixelStyle::ApplyNineSliceBorder(OldSideFrame, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			OldSideFrame->SetPadding(FMargin(0.0f));
		}
	}

	if (Border_FitChip)
	{
		const FLinearColor FitChipColor = !bCardRelevant
			? ShiftPixelStyle::PillRed()
			: (InDef.FitEventTypes.IsEmpty() ? ShiftPixelStyle::PillSlate() : ShiftPixelStyle::PillGreen());
		ShiftPixelStyle::ApplyChipPill(Border_FitChip, FitChipColor, FMargin(6.0f, 1.0f, 6.0f, 1.0f));
	}

	if (Txt_FitTag)
	{
		const bool bHasFitChip = (Border_FitChip != nullptr);
		Txt_FitTag->SetText(FText::FromString(bHasFitChip ? ChipFitLabel : FullFitLabel));
		Txt_FitTag->SetColorAndOpacity(FSlateColor(
			bHasFitChip
				? ShiftPixelStyle::PureWhite()
				: (bCardRelevant ? ShiftPixelStyle::Green() : ShiftPixelStyle::Red())));
	}

	// 3. 聊天气泡台词正文 + 彩色像素数值胶囊（V2 优先使用 Box_CardEffectChips，旧蓝图自动回退 Txt_EffectLine）
	UHorizontalBox* EffectChipBox = WidgetTree
		? Cast<UHorizontalBox>(WidgetTree->FindWidget(TEXT("Box_CardEffectChips")))
		: nullptr;

	if (Txt_Quote)
	{
		if (EffectChipBox || Txt_EffectLine)
		{
			Txt_Quote->SetText(Side.CardDesc);
		}
		else
		{
			Txt_Quote->SetText(FText::FromString(FString::Printf(TEXT("「%s」\n[%s]"), *Side.CardDesc.ToString(), *EffectPreview)));
		}
		Txt_Quote->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
	}

	if (EffectChipBox)
	{
		RebuildEffectChipPills(WidgetTree, EffectChipBox, Side, TargetShortName, CachedPixelFont);
		EffectChipBox->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		if (Txt_EffectLine)
		{
			Txt_EffectLine->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	else if (Txt_EffectLine)
	{
		Txt_EffectLine->SetText(FText::FromString(EffectPreview));
		Txt_EffectLine->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::Yellow() : ShiftPixelStyle::TitleNavy()));
		Txt_EffectLine->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	// 4. 正反面态度标签胶囊（表·青蓝 / 里·绯红）
	if (Border_SideChip)
	{
		ShiftPixelStyle::ApplyChipPill(
			Border_SideChip,
			bIsFlipped ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::OceanBlue(),
			FMargin(6.0f, 1.0f, 6.0f, 1.0f));
	}

	if (Txt_SideTag)
	{
		FString SideLabelStr = !Side.CardType.IsEmpty()
			? Side.CardType.ToString()
			: FString(bIsFlipped ? TEXT("甩锅") : TEXT("认怂"));
		if (Side.TargetColleagueId != EShiftColleagueId::None && !TargetShortName.IsEmpty())
		{
			SideLabelStr.ReplaceInline(*FString::Printf(TEXT("·%s"), *TargetShortName), TEXT(""));
			SideLabelStr.TrimStartAndEndInline();
			if (SideLabelStr.IsEmpty())
			{
				SideLabelStr = bIsFlipped ? TEXT("甩锅") : TEXT("认怂");
			}
		}

		Txt_SideTag->SetText(FText::FromString(SideLabelStr));
		Txt_SideTag->SetColorAndOpacity(FSlateColor(
			Border_SideChip != nullptr
				? ShiftPixelStyle::PureWhite()
				: (bIsFlipped ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::TitleNavy())));
	}

	// 5. 甩锅目标短标（若已有彩色数值胶囊包含 "@同事 锅+1"，此处仅在离场或无胶囊时展示避免重复拥挤）
	if (Txt_TargetName)
	{
		if (Side.TargetColleagueId != EShiftColleagueId::None && !TargetShortName.IsEmpty())
		{
			if (!bCanPlay)
			{
				Txt_TargetName->SetText(FText::FromString(FString::Printf(TEXT("@%s·离场"), *TargetShortName)));
				Txt_TargetName->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Red()));
				Txt_TargetName->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			else if (!EffectChipBox)
			{
				const FString Suffix = Side.ColleagueBlame != 0
					? FString::Printf(TEXT(" 锅%+d"), Side.ColleagueBlame)
					: TEXT("");
				Txt_TargetName->SetText(FText::FromString(FString::Printf(TEXT("@%s%s"), *TargetShortName, *Suffix)));
				Txt_TargetName->SetColorAndOpacity(FSlateColor(
					bIsFlipped ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::TitleNavy()));
				Txt_TargetName->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			else
			{
				Txt_TargetName->SetText(FText::GetEmpty());
				Txt_TargetName->SetVisibility(ESlateVisibility::Collapsed);
			}
			Txt_TargetName->SetClipping(EWidgetClipping::ClipToBounds);
		}
		else
		{
			Txt_TargetName->SetText(FText::GetEmpty());
			Txt_TargetName->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 6. 2x 像素九宫格卡面/气泡/头像框与金色像素悬停指针初始化
	EnsureCardFrameAssetsLoaded();

	if (WidgetTree)
	{
		if (UImage* HoverArrowImg = Cast<UImage>(WidgetTree->FindWidget(TEXT("Img_HoverArrow"))))
		{
			if (UTexture2D* CursorTex = ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_Icon_CursorDown.T_Icon_CursorDown")))
			{
				const FVector2D CursorSize(28.0f, 24.0f); // 14x12 @ 2x
				HoverArrowImg->SetBrushFromTexture(CursorTex, false);
				HoverArrowImg->SetDesiredSizeOverride(CursorSize);
				FSlateBrush CursorBrush = HoverArrowImg->GetBrush();
				CursorBrush.ImageSize = CursorSize;
				HoverArrowImg->SetBrush(CursorBrush);
				HoverArrowImg->SetColorAndOpacity(FLinearColor::White);
			}
		}
	}

	if (Txt_HoverArrow)
	{
		Txt_HoverArrow->SetText(FText::FromString(TEXT("▼")));
		Txt_HoverArrow->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassGold()));
	}

	ApplyCardTypography(CachedPixelFont);

	// 7. 悬停 Tooltip 与初始轻量扇形姿态
	SetRenderTransformPivot(FVector2D(0.5f, 0.85f));
	if (bIsDragVisual)
	{
		ApplyHoverVisuals(false);
	}
	else
	{
		const FString ToolTipStr = FString::Printf(
			TEXT("%s (%s)\n一段效果：%s\n适配范围：%s\n[左键拖入事件框打出 | 右键单张翻面]"),
			*InDef.CardTitle.ToString(),
			bIsFlipped ? TEXT("里·甩锅面") : TEXT("表·认怂面"),
			*EffectPreview,
			*FullFitLabel);
		SetToolTipText(FText::FromString(ToolTipStr));
		RestoreFromDrag();
	}

	BP_OnCardRefreshed(bIsFlipped, bCanPlay, bCardRelevant);
}

void UShiftCardWidget::SetCardFrameAssets(
	UTexture2D* InCardFront,
	UTexture2D* InCardBack,
	UTexture2D* InBubbleLight,
	UTexture2D* InBubbleDark,
	UTexture2D* InPortraitNormal,
	UTexture2D* InPortraitDark)
{
	if (InCardFront)      { Tex_UICardFront = InCardFront; }
	if (InCardBack)       { Tex_UICardBack = InCardBack; }
	if (InBubbleLight)    { Tex_UIBubbleLight = InBubbleLight; }
	if (InBubbleDark)     { Tex_UIBubbleDark = InBubbleDark; }
	if (InPortraitNormal) { Tex_UIPortraitNormal = InPortraitNormal; }
	if (InPortraitDark)   { Tex_UIPortraitDark = InPortraitDark; }

	EnsureCardFrameAssetsLoaded();
	RefreshCardFrameVisuals(!bIsDragVisual && bIsCardHovered && !bIsDraggingCard);
}

void UShiftCardWidget::SetCardVisualAssets(UTexture2D* InAvatarTexture, UObject* InPixelFont)
{
	CachedAvatarTexture = InAvatarTexture;
	CachedPixelFont = InPixelFont;

	if (Size_CardFooter)
	{
		Size_CardFooter->SetHeightOverride(48.0f);
	}

	// 严格整数/2次幂清晰缩放：64x64 @ 0.5x = 32x32，绝不使用 40x40 非整数糊边缩放！
	if (Img_CardAvatar)
	{
		if (InAvatarTexture)
		{
			const FVector2D CrispCardMugshot(32.0f, 32.0f);
			Img_CardAvatar->SetBrushFromTexture(InAvatarTexture, false);
			Img_CardAvatar->SetDesiredSizeOverride(CrispCardMugshot);
			FSlateBrush AvatarBrush = Img_CardAvatar->GetBrush();
			AvatarBrush.ImageSize = CrispCardMugshot;
			Img_CardAvatar->SetBrush(AvatarBrush);
			Img_CardAvatar->SetColorAndOpacity(bCanPlay
				? FLinearColor::White
				: FLinearColor(0.45f, 0.45f, 0.48f, 0.85f));
			Img_CardAvatar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Img_CardAvatar->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 刷新彩色数值胶囊字体（SetupCardView 时 CachedPixelFont 可能尚未注入）
	if (WidgetTree)
	{
		if (UHorizontalBox* EffectChipBox = Cast<UHorizontalBox>(WidgetTree->FindWidget(TEXT("Box_CardEffectChips"))))
		{
			for (int32 i = 0; i < EffectChipBox->GetChildrenCount(); ++i)
			{
				if (UBorder* Pill = Cast<UBorder>(EffectChipBox->GetChildAt(i)))
				{
					if (UTextBlock* PillTxt = Cast<UTextBlock>(Pill->GetContent()))
					{
						ShiftPixelStyle::ApplyPixelTextStyle(PillTxt, InPixelFont, 9.0f, FVector2D(1.0f, 1.0f));
					}
				}
			}
		}
	}

	ApplyCardTypography(InPixelFont);
}

void UShiftCardWidget::RestoreFromDrag()
{
	bIsDraggingCard = false;
	bIsCardHovered = false;
	SetRenderOpacity(bCanPlay ? 1.0f : 0.45f);
	ApplyHoverVisuals(false);
	SetTargetHighlightActive(false);
}

void UShiftCardWidget::NativeDestruct()
{
	bIsDraggingCard = false;
	bIsCardHovered = false;
	ApplyHoverVisuals(false);
	SetTargetHighlightActive(false);

	Super::NativeDestruct();
}

void UShiftCardWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	if (bIsDragVisual)
	{
		return;
	}

	bIsCardHovered = true;
	if (!bIsDraggingCard)
	{
		ApplyHoverVisuals(true);
	}
	SetTargetHighlightActive(true);
}

void UShiftCardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	if (bIsDragVisual)
	{
		return;
	}

	bIsCardHovered = false;
	ApplyHoverVisuals(false);
	if (!bIsDraggingCard)
	{
		SetTargetHighlightActive(false);
	}
}

FReply UShiftCardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragVisual)
	{
		return FReply::Unhandled();
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		return FReply::Unhandled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		Subsystem->FlipSingleHandCard(HandIndex);
		return FReply::Handled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UShiftCardWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragVisual)
	{
		return FReply::Unhandled();
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		return FReply::Unhandled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton ||
		InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		Subsystem->FlipSingleHandCard(HandIndex);
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}

void UShiftCardWidget::NativeOnDragDetected(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent,
	UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

	if (bIsDragVisual)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		return;
	}

	const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	if (!GameData || !HandCards.IsValidIndex(HandIndex))
	{
		return;
	}

	const FShiftHandCardInstance& Instance = HandCards[HandIndex];
	FShiftCardDefinition CardDef;
	if (!GameData->GetCardDefinition(Instance.CardId, CardDef))
	{
		return;
	}

	UShiftCardDragDropOp* DragOp = NewObject<UShiftCardDragDropOp>(this);
	DragOp->HandIndex = HandIndex;
	DragOp->CardInstanceId = CardInstanceId;
	DragOp->SourceCardWidget = this;
	DragOp->Pivot = EDragPivot::MouseDown;

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (UShiftCardWidget* DragVisual = CreateWidget<UShiftCardWidget>(PC, GetClass()))
		{
			DragVisual->SetCardFrameAssets(
				Tex_UICardFront,
				Tex_UICardBack,
				Tex_UIBubbleLight,
				Tex_UIBubbleDark,
				Tex_UIPortraitNormal,
				Tex_UIPortraitDark);
			DragVisual->SetupCardView(HandIndex, Instance, CardDef, bCanPlay, bCardRelevant, true);
			DragVisual->SetCardVisualAssets(CachedAvatarTexture, CachedPixelFont);
			DragVisual->SetVisibility(ESlateVisibility::HitTestInvisible);
			DragVisual->SetRenderOpacity(0.94f);
			DragOp->DefaultDragVisual = DragVisual;
		}
	}

	bIsDraggingCard = true;
	ApplyHoverVisuals(false);
	SetTargetHighlightActive(true);
	SetRenderOpacity(0.25f);
	OutOperation = DragOp;
}

void UShiftCardWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
	RestoreFromDrag();
}

void UShiftCardWidget::EnsureCardFrameAssetsLoaded()
{
	if (bTriedAutoLoadFrameAssets)
	{
		return;
	}
	bTriedAutoLoadFrameAssets = true;

	auto TryLoadCardTex = [](TObjectPtr<UTexture2D>& SlotPtr, const TCHAR* AssetPath)
	{
		if (!SlotPtr)
		{
			SlotPtr = LoadObject<UTexture2D>(nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
	};

	TryLoadCardTex(Tex_UICardFront, TEXT("/Game/UI/PixelArt/T_UI_CardFront.T_UI_CardFront"));
	TryLoadCardTex(Tex_UICardBack, TEXT("/Game/UI/PixelArt/T_UI_CardBack.T_UI_CardBack"));
	TryLoadCardTex(Tex_UIBubbleLight, TEXT("/Game/UI/PixelArt/T_UI_BubbleLight.T_UI_BubbleLight"));
	TryLoadCardTex(Tex_UIBubbleDark, TEXT("/Game/UI/PixelArt/T_UI_BubbleDark.T_UI_BubbleDark"));
	TryLoadCardTex(Tex_UIPortraitNormal, TEXT("/Game/UI/PixelArt/T_UI_PortraitBox_Normal.T_UI_PortraitBox_Normal"));
	TryLoadCardTex(Tex_UIPortraitDark, TEXT("/Game/UI/PixelArt/T_UI_PortraitBox_Dark.T_UI_PortraitBox_Dark"));
}

void UShiftCardWidget::RefreshCardFrameVisuals(bool bShowHoverVisual)
{
	if (Size_CardFooter)
	{
		Size_CardFooter->SetHeightOverride(48.0f);
	}

	const bool bHighlightFace = bIsDragVisual || bShowHoverVisual;

	// 1. V2 卡牌正反面 9-Slice 复古暖米工单卡 / 暗紫机密卡（80x104 @ 2x，Margin = 0.20, 0.17308, 0.20, 0.17308）
	UTexture2D* HoverCardTex = bIsFlipped
		? ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_CardBack_Hover.T_UI_CardBack_Hover"))
		: ShiftPixelStyle::LoadPixelTex(TEXT("/Game/UI/PixelArt/T_UI_CardFront_Hover.T_UI_CardFront_Hover"));
	UTexture2D* BaseCardTex = bIsFlipped ? Tex_UICardBack.Get() : Tex_UICardFront.Get();
	UTexture2D* ActiveCardTex = (bHighlightFace && HoverCardTex) ? HoverCardTex : BaseCardTex;
	const FLinearColor FallbackCardCol = bIsFlipped ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::CardFrontBg();

	if (ActiveCardTex && Border_CardBg)
	{
		if (Border_CardShadow)
		{
			Border_CardShadow->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Border_HoverFrame)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_HoverFrame, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			Border_HoverFrame->SetPadding(FMargin(0.0f));
		}

		ShiftPixelStyle::ApplyNineSliceBorder(
			Border_CardBg,
			ActiveCardTex,
			FMargin(0.20f, 0.17308f, 0.20f, 0.17308f),
			FallbackCardCol,
			FLinearColor::White,
			1.0f);
		// 内边距精确对齐 2x 预烘焙 160x208 顶栏深蓝/暗红标题带（y=4..31，28px 高）与右侧/底部 6px 硬影
		Border_CardBg->SetPadding(FMargin(10.0f, 6.0f, 16.0f, 16.0f));
	}
	else
	{
		if (Border_CardShadow)
		{
			Border_CardShadow->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		if (Border_HoverFrame)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(
				Border_HoverFrame,
				nullptr,
				FMargin(0.0f),
				bHighlightFace ? ShiftPixelStyle::Yellow() : ShiftPixelStyle::Black());
			Border_HoverFrame->SetPadding(FMargin(3.0f));
		}
		ShiftPixelStyle::ApplyNineSliceBorder(Border_CardBg, nullptr, FMargin(0.0f), FallbackCardCol);
	}

	// 2. V2 漫画聊天气泡 9-Slice（64x64 @ 2x，Margin = 0.21875, 0.1875, 0.21875, 0.25，底部留出清晰气泡小尖角）
	UTexture2D* ActiveBubbleTex = bIsFlipped ? Tex_UIBubbleDark.Get() : Tex_UIBubbleLight.Get();
	const FLinearColor FallbackBubbleCol = bIsFlipped ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::BubbleFrontBg();
	if (ActiveBubbleTex && Border_BubbleBg)
	{
		if (Border_BubbleFrame)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_BubbleFrame, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			Border_BubbleFrame->SetPadding(FMargin(0.0f));
		}
		ShiftPixelStyle::ApplyNineSliceBorder(
			Border_BubbleBg,
			ActiveBubbleTex,
			FMargin(0.21875f, 0.1875f, 0.21875f, 0.25f),
			FallbackBubbleCol,
			FLinearColor::White,
			1.0f);
		Border_BubbleBg->SetPadding(FMargin(10.0f, 8.0f, 10.0f, 20.0f));
	}
	else
	{
		if (Border_BubbleFrame)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_BubbleFrame, nullptr, FMargin(0.0f), ShiftPixelStyle::Black());
			Border_BubbleFrame->SetPadding(FMargin(2.0f));
		}
		ShiftPixelStyle::ApplyNineSliceBorder(Border_BubbleBg, nullptr, FMargin(0.0f), FallbackBubbleCol);
	}

	// 3. 右下角 32x32 清晰头像凹槽框（2x 预烘焙 128x128，8px 边框 -> 8+32+8=48px 严丝合缝！）
	UTexture2D* ActivePortraitTex = bIsFlipped ? Tex_UIPortraitDark.Get() : Tex_UIPortraitNormal.Get();
	if (ActivePortraitTex)
	{
		if (Border_CardAvatarFrame)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(
				Border_CardAvatarFrame,
				ActivePortraitTex,
				FMargin(0.1875f),
				ShiftPixelStyle::SlotDarkBg(),
				FLinearColor::White,
				1.0f);
			Border_CardAvatarFrame->SetPadding(FMargin(8.0f));
			if (Border_CardAvatarBg)
			{
				ShiftPixelStyle::ApplyNineSliceBorder(Border_CardAvatarBg, nullptr, FMargin(0.0f), FLinearColor::Transparent);
				Border_CardAvatarBg->SetPadding(FMargin(0.0f));
			}
		}
		else if (Border_CardAvatarBg)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(
				Border_CardAvatarBg,
				ActivePortraitTex,
				FMargin(0.1875f),
				ShiftPixelStyle::SlotDarkBg(),
				FLinearColor::White,
				1.0f);
			Border_CardAvatarBg->SetPadding(FMargin(5.0f));
		}
	}
	else
	{
		if (Border_CardAvatarFrame)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_CardAvatarFrame, nullptr, FMargin(0.0f), ShiftPixelStyle::Black());
			Border_CardAvatarFrame->SetPadding(FMargin(2.0f));
		}
		if (Border_CardAvatarBg)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_CardAvatarBg, nullptr, FMargin(0.0f), ShiftPixelStyle::SlotDarkBg());
			Border_CardAvatarBg->SetPadding(FMargin(0.0f));
		}
	}
}

void UShiftCardWidget::ApplyHoverVisuals(bool bShowHoverVisual)
{
	RefreshCardFrameVisuals(bShowHoverVisual);

	UImage* HoverArrowImg = WidgetTree
		? Cast<UImage>(WidgetTree->FindWidget(TEXT("Img_HoverArrow")))
		: nullptr;

	if (bIsDragVisual)
	{
		SetRenderTransformAngle(0.0f);
		SetRenderTranslation(FVector2D::ZeroVector);
		SetRenderScale(FVector2D(1.04f, 1.04f));
		if (HoverArrowImg)
		{
			HoverArrowImg->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Txt_HoverArrow)
		{
			Txt_HoverArrow->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	// 计算当前手牌轻量扇形微倾基准姿态（悬停时瞬间回正 0° + 上浮 -22px + 微放大 1.06x！）
	int32 TotalHandCount = 4;
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			TotalHandCount = FMath::Max(1, Subsystem->GetHandCards().Num());
		}
	}
	const FVector2D FanPose = ShiftCardUIInternal::ComputeCardFanPose(HandIndex, TotalHandCount);

	if (bShowHoverVisual)
	{
		SetRenderTransformAngle(0.0f);
		SetRenderTranslation(FVector2D(0.0f, -22.0f));
		SetRenderScale(FVector2D(1.06f, 1.06f));
	}
	else
	{
		SetRenderTransformAngle(FanPose.X);
		SetRenderTranslation(FVector2D(0.0f, FanPose.Y));
		SetRenderScale(FVector2D(1.0f, 1.0f));
	}

	if (HoverArrowImg)
	{
		HoverArrowImg->SetVisibility(bShowHoverVisual
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
		if (Txt_HoverArrow)
		{
			Txt_HoverArrow->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	else if (Txt_HoverArrow)
	{
		Txt_HoverArrow->SetVisibility(bShowHoverVisual
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}
}

void UShiftCardWidget::SetTargetHighlightActive(bool bActive)
{
	if (bIsDragVisual || bTargetHighlightActive == bActive)
	{
		return;
	}

	bTargetHighlightActive = bActive;
	OnCardHoverTargetChanged.Broadcast(ActiveTargetColleagueId, bActive);
}

void UShiftCardWidget::ApplyCardTypography(UObject* InPixelFont)
{
	const FVector2D SmShadow(1.0f, 1.0f);
	const FLinearColor ShadowCol(0.0f, 0.0f, 0.0f, 0.88f);

	// 严格对齐 Zpix 清晰字号栅格：标题 12pt，台词 12pt，小标签 9pt！
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_CardTitle, InPixelFont, 12.0f, SmShadow, ShadowCol);

	const FVector2D BodyShadow = bIsFlipped ? SmShadow : FVector2D::ZeroVector;
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_Quote, InPixelFont, 12.0f, BodyShadow, ShadowCol);
	if (Txt_Quote)
	{
		Txt_Quote->SetLineHeightPercentage(1.28f);
	}
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EffectLine, InPixelFont, 9.0f, BodyShadow, ShadowCol);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_TargetName, InPixelFont, 9.0f, BodyShadow, ShadowCol);

	ShiftPixelStyle::ApplyPixelTextStyle(Txt_SideTag, InPixelFont, 9.0f, SmShadow, ShadowCol);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_FitTag, InPixelFont, 9.0f, SmShadow, ShadowCol);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_HoverArrow, InPixelFont, 12.0f, SmShadow, ShadowCol);
}
