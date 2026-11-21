#include "UI/ShiftCardWidget.h"
#include "UI/ShiftCardDragDropOp.h"
#include "UI/ShiftPixelStyle.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Border.h"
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
		return Parts.IsEmpty() ? TEXT("无直接数值变化") : FString::Join(Parts, TEXT(" "));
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

	// 1. 标题（剥离冗余 [业务卡]/[通用卡] 前缀避免顶栏挤压，启用裁剪+省略号；Tooltip 保留完整标题）
	if (Txt_CardTitle)
	{
		const FString DisplayTitle = StripLeadingBracketPrefix(InDef.CardTitle.ToString());
		Txt_CardTitle->SetText(FText::FromString(DisplayTitle));
		Txt_CardTitle->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::TitleNavy()));
		Txt_CardTitle->SetClipping(EWidgetClipping::ClipToBounds);
		Txt_CardTitle->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	}

	// 2. 适配事件类型标签与底块（专精切题 #38B764 / 通用 #495670 / 不切题 #E64858）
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

	if (Border_FitChip)
	{
		const FLinearColor FitChipColor = !bCardRelevant
			? ShiftPixelStyle::Red()
			: (InDef.FitEventTypes.IsEmpty() ? ShiftPixelStyle::Dim() : ShiftPixelStyle::Green());
		Border_FitChip->SetBrushColor(FitChipColor);
	}

	if (Txt_FitTag)
	{
		const bool bHasFitChip = (Border_FitChip != nullptr);
		Txt_FitTag->SetText(FText::FromString(bHasFitChip ? ChipFitLabel : FullFitLabel));
		if (bHasFitChip)
		{
			Txt_FitTag->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		}
		else
		{
			Txt_FitTag->SetColorAndOpacity(FSlateColor(
				bCardRelevant
					? (bIsFlipped ? ShiftPixelStyle::Lime() : ShiftPixelStyle::Green())
					: ShiftPixelStyle::Red()));
		}
	}

	// 3. 聊天气泡台词文本 + 一段结算预览（9-Slice 气泡底框在 RefreshCardFrameVisuals 中统一应用）
	if (Txt_EffectLine)
	{
		if (Txt_Quote)
		{
			Txt_Quote->SetText(Side.CardDesc);
			Txt_Quote->SetColorAndOpacity(FSlateColor(
				bIsFlipped ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
		}
		Txt_EffectLine->SetText(FText::FromString(EffectPreview));
		Txt_EffectLine->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::Yellow() : ShiftPixelStyle::TitleNavy()));
		Txt_EffectLine->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	else if (Txt_Quote)
	{
		const FString QuoteAndEffect = FString::Printf(
			TEXT("「%s」\n[%s]"),
			*Side.CardDesc.ToString(),
			*EffectPreview);
		Txt_Quote->SetText(FText::FromString(QuoteAndEffect));
		Txt_Quote->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
	}

	// 4. 左下角正反面态度标签块（表面 #41A6F6 天蓝 / 里面 #E64858 绯红；有目标同事时去重 "·姓名"）
	if (Border_SideChip)
	{
		Border_SideChip->SetBrushColor(
			bIsFlipped ? ShiftPixelStyle::Red() : ShiftPixelStyle::Sky());
	}

	if (Txt_SideTag)
	{
		FString SideLabelStr = !Side.CardType.IsEmpty()
			? Side.CardType.ToString()
			: FString(bIsFlipped ? TEXT("甩锅") : TEXT("认怂"));
		if (Txt_TargetName != nullptr &&
			Side.TargetColleagueId != EShiftColleagueId::None &&
			!TargetShortName.IsEmpty())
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

	// 5. 甩锅目标标签
	if (Txt_TargetName)
	{
		if (Side.TargetColleagueId != EShiftColleagueId::None && !TargetShortName.IsEmpty())
		{
			const FString Suffix = !bCanPlay
				? TEXT("·离场")
				: (Side.ColleagueBlame != 0 ? FString::Printf(TEXT(" 锅%+d"), Side.ColleagueBlame) : TEXT(""));
			Txt_TargetName->SetText(FText::FromString(FString::Printf(TEXT("@%s%s"), *TargetShortName, *Suffix)));
			Txt_TargetName->SetColorAndOpacity(FSlateColor(
				bIsFlipped ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::TitleNavy()));
			Txt_TargetName->SetClipping(EWidgetClipping::ClipToBounds);
			Txt_TargetName->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Txt_TargetName->SetText(FText::GetEmpty());
			Txt_TargetName->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 6. 9-Slice 漫画像素卡面/气泡/头像框与悬停指示箭头初值
	EnsureCardFrameAssetsLoaded();

	if (Txt_HoverArrow)
	{
		Txt_HoverArrow->SetText(FText::FromString(TEXT("▼")));
		Txt_HoverArrow->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Yellow()));
	}

	ApplyCardTypography(CachedPixelFont);

	// 7. 悬停 Tooltip 与初始交互态恢复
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
		Size_CardFooter->SetHeightOverride(46.0f);
	}

	if (Img_CardAvatar)
	{
		if (InAvatarTexture)
		{
			const FVector2D MugshotCardSize(40.0f, 40.0f);
			Img_CardAvatar->SetBrushFromTexture(InAvatarTexture, false);
			Img_CardAvatar->SetDesiredSizeOverride(MugshotCardSize);
			FSlateBrush AvatarBrush = Img_CardAvatar->GetBrush();
			AvatarBrush.ImageSize = MugshotCardSize;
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

	// 右键单击单张翻面
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		Subsystem->FlipSingleHandCard(HandIndex);
		return FReply::Handled();
	}

	// 左键按下开启拖拽检测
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

	// 左键或右键双击均可单张翻面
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
			DragVisual->SetRenderOpacity(0.92f);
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
		Size_CardFooter->SetHeightOverride(46.0f);
	}

	const bool bHighlightFace = bIsDragVisual || bShowHoverVisual;

	// 1. 卡牌正反面 9-Slice 工单卡 / 反派暗紫卡（64x80，Margin = 0.25, 0.20, 0.25, 0.20）
	UTexture2D* ActiveCardTex = bIsFlipped ? Tex_UICardBack.Get() : Tex_UICardFront.Get();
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

		const FLinearColor HoverWarmTint = bIsFlipped
			? FLinearColor(1.18f, 1.08f, 1.15f, 1.0f)
			: FLinearColor(1.08f, 1.05f, 0.92f, 1.0f);
		ShiftPixelStyle::ApplyNineSliceBorder(
			Border_CardBg,
			ActiveCardTex,
			FMargin(0.25f, 0.20f, 0.25f, 0.20f),
			FallbackCardCol,
			bHighlightFace ? HoverWarmTint : FLinearColor::White);
		Border_CardBg->SetPadding(FMargin(9.0f, 8.0f, 11.0f, 10.0f));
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

	// 2. 漫画聊天气泡 9-Slice（48x48，Margin = 0.25，底部带像素气泡小尖角）
	UTexture2D* ActiveBubbleTex = bIsFlipped ? Tex_UIBubbleDark.Get() : Tex_UIBubbleLight.Get();
	const FLinearColor FallbackBubbleCol = bIsFlipped ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::BubbleFrontBg();
	if (ActiveBubbleTex && Border_BubbleBg)
	{
		if (Border_BubbleFrame)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(Border_BubbleFrame, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			Border_BubbleFrame->SetPadding(FMargin(0.0f));
		}
		ShiftPixelStyle::ApplyNineSliceBorder(Border_BubbleBg, ActiveBubbleTex, FMargin(0.25f), FallbackBubbleCol);
		Border_BubbleBg->SetPadding(FMargin(8.0f, 6.0f, 8.0f, 9.0f));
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

	// 3. 右下角角色半身像网点凹槽框 9-Slice（48x48，Margin = 0.1875）
	UTexture2D* ActivePortraitTex = bIsFlipped ? Tex_UIPortraitDark.Get() : Tex_UIPortraitNormal.Get();
	if (ActivePortraitTex)
	{
		if (Border_CardAvatarFrame)
		{
			ShiftPixelStyle::ApplyNineSliceBorder(
				Border_CardAvatarFrame,
				ActivePortraitTex,
				FMargin(0.1875f),
				ShiftPixelStyle::SlotDarkBg());
			Border_CardAvatarFrame->SetPadding(FMargin(3.0f));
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
				ShiftPixelStyle::SlotDarkBg());
			Border_CardAvatarBg->SetPadding(FMargin(3.0f));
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

	if (bIsDragVisual)
	{
		SetRenderTranslation(FVector2D::ZeroVector);
		if (Txt_HoverArrow)
		{
			Txt_HoverArrow->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	SetRenderTranslation(bShowHoverVisual ? FVector2D(0.0f, -14.0f) : FVector2D::ZeroVector);
	if (Txt_HoverArrow)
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
	const FVector2D CrispDarkShadow(1.5f, 1.5f);
	const FLinearColor ShadowCol(0.0f, 0.0f, 0.0f, 0.85f);

	// 正面浅底（#D9E0EA / #FFFFFF）深色字禁用阴影保持锐利；反面暗紫底与深色标签启用 (1.5, 1.5) 硬像素阴影
	const FVector2D BodyShadow = bIsFlipped ? CrispDarkShadow : FVector2D::ZeroVector;
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_CardTitle, InPixelFont, 11.0f, BodyShadow, ShadowCol);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_Quote, InPixelFont, 10.5f, BodyShadow, ShadowCol);
	if (Txt_Quote)
	{
		Txt_Quote->SetLineHeightPercentage(1.25f);
	}
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_EffectLine, InPixelFont, 9.5f, BodyShadow, ShadowCol);
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_TargetName, InPixelFont, 9.0f, BodyShadow, ShadowCol);

	const FVector2D SideShadow = (Border_SideChip != nullptr || bIsFlipped) ? CrispDarkShadow : FVector2D::ZeroVector;
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_SideTag, InPixelFont, 9.0f, SideShadow, ShadowCol);

	const FVector2D FitShadow = (Border_FitChip != nullptr || bIsFlipped) ? CrispDarkShadow : FVector2D::ZeroVector;
	ShiftPixelStyle::ApplyPixelTextStyle(Txt_FitTag, InPixelFont, 8.5f, FitShadow, ShadowCol);

	ShiftPixelStyle::ApplyPixelTextStyle(Txt_HoverArrow, InPixelFont, 12.0f, CrispDarkShadow, ShadowCol);
}
