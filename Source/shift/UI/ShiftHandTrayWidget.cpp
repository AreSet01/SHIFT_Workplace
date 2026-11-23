#include "UI/ShiftHandTrayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "shift.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SWidget.h"

void UShiftHandTrayWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Size_EndCard)
	{
		Size_EndCard->SetWidthOverride(162.0f);
		Size_EndCard->SetHeightOverride(246.0f);
	}

	if (Btn_EndPhase)
	{
		Btn_EndPhase->OnClicked.AddUniqueDynamic(this, &UShiftHandTrayWidget::OnEndPhaseClicked);
	}
}

void UShiftHandTrayWidget::NativeDestruct()
{
	if (Btn_EndPhase)
	{
		Btn_EndPhase->OnClicked.RemoveDynamic(this, &UShiftHandTrayWidget::OnEndPhaseClicked);
	}

	ClearAllActiveCards();

	Super::NativeDestruct();
}

void UShiftHandTrayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const float TargetEndHover = (Btn_EndPhase && Btn_EndPhase->IsHovered() && Btn_EndPhase->GetIsEnabled() && CurrentInspectBlurAlpha <= 0.05f)
		? 1.0f
		: 0.0f;
	if (!FMath::IsNearlyEqual(CurrentEndCardHoverAlpha, TargetEndHover, 0.002f))
	{
		const float Speed = (TargetEndHover > CurrentEndCardHoverAlpha) ? 16.0f : 12.0f;
		CurrentEndCardHoverAlpha = FMath::FInterpTo(CurrentEndCardHoverAlpha, TargetEndHover, InDeltaTime, Speed);
		if (FMath::Abs(CurrentEndCardHoverAlpha - TargetEndHover) < 0.004f)
		{
			CurrentEndCardHoverAlpha = TargetEndHover;
		}
		UpdateEndCardAnimatedTransform();
	}
}

void UShiftHandTrayWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	for (TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
	{
		if (UShiftCardWidget* Card = Pair.Value.Get())
		{
			Card->InitTheme(InTheme);
		}
	}

	if (Size_EndCard)
	{
		Size_EndCard->SetWidthOverride(162.0f);
		Size_EndCard->SetHeightOverride(246.0f);
	}
}

void UShiftHandTrayWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const bool bHandInteractive = (FlowState == EShiftFlowState::HandReady);
	const bool bPhaseResolved = Subsystem->IsPhaseResolved();
	const int32 MaxPhases = FMath::Max(1, GameData ? GameData->MaxPhaseOneDay : 6);
	const bool bIsFinalPhase = (Subsystem->GetPhaseIndex() >= MaxPhases - 1);

	// 1. 刷新右侧摸鱼 / 下一阶段打卡票行动卡（支持专属 Hover 贴图与 4 态按压手感）
	RefreshEndPhaseTicket(bPhaseResolved, bIsFinalPhase, bHandInteractive);

	// 2. 刷新底部手牌区：按 CardInstanceId 差量复用 UShiftCardWidget
	if (!Box_HandArea)
	{
		return;
	}

	Box_HandArea->SetRenderOpacity(bHandInteractive ? 1.0f : 0.38f);
	Box_HandArea->SetVisibility(bHandInteractive
		? ESlateVisibility::SelfHitTestInvisible
		: ESlateVisibility::HitTestInvisible);

	EnsureCardWidgetClassResolved();

	const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
	if (!CardWidgetClass)
	{
		ClearAllActiveCards();
		Box_HandArea->ClearChildren();
		if (!HandCards.IsEmpty())
		{
			UE_LOG(LogShift, Warning, TEXT("UShiftHandTrayWidget::RefreshFromSubsystem - CardWidgetClass 未配置，请在 WBP_HandTray 类默认值中指定 WBP_Card！"));
		}
		return;
	}

	if (!GameData)
	{
		ClearAllActiveCards();
		Box_HandArea->ClearChildren();
		return;
	}

	// 收集本帧合法手牌索引与存活 InstanceId 集合
	TArray<int32> ValidIndices;
	TSet<int32> CurrentIds;
	ValidIndices.Reserve(HandCards.Num());
	CurrentIds.Reserve(HandCards.Num());
	for (int32 CardIdx = 0; CardIdx < HandCards.Num(); ++CardIdx)
	{
		FShiftCardDefinition TmpDef;
		if (GameData->GetCardDefinition(HandCards[CardIdx].CardId, TmpDef))
		{
			ValidIndices.Add(CardIdx);
			CurrentIds.Add(HandCards[CardIdx].InstanceId);
		}
	}

	// 步骤 A：移除已打出/消失的手牌，解绑委托并安全通知清除可能残留的悬停目标高亮
	for (auto It = ActiveCardWidgets.CreateIterator(); It; ++It)
	{
		UShiftCardWidget* ExistingCard = It.Value().Get();
		if (!ExistingCard || !CurrentIds.Contains(It.Key()))
		{
			if (ExistingCard)
			{
				const bool bWasHovered = ExistingCard->IsCardHovered();
				const EShiftColleagueId OldTarget = ExistingCard->GetTargetColleagueId();
				ExistingCard->OnCardHoverTargetChanged.RemoveAll(this);
				ExistingCard->OnBlurredCardClicked.RemoveAll(this);
				ExistingCard->RemoveFromParent();
				if (bWasHovered && OldTarget != EShiftColleagueId::None)
				{
					OnCardHoverTargetChanged.Broadcast(OldTarget, false);
				}
			}
			It.RemoveCurrent();
		}
	}

	// 步骤 B：检测 Box_HandArea 当前子项是否已与目标手牌顺序完全一致
	const int32 TotalValidCount = ValidIndices.Num();
	bool bExactSameOrder = (Box_HandArea->GetChildrenCount() == TotalValidCount);
	if (bExactSameOrder)
	{
		for (int32 SlotIdx = 0; SlotIdx < TotalValidCount; ++SlotIdx)
		{
			const UShiftCardWidget* ChildCard = Cast<UShiftCardWidget>(Box_HandArea->GetChildAt(SlotIdx));
			if (!ChildCard || ChildCard->GetCardInstanceId() != HandCards[ValidIndices[SlotIdx]].InstanceId)
			{
				bExactSameOrder = false;
				break;
			}
		}
	}

	TArray<TSharedPtr<SWidget>> KeepAliveSlateWidgets;
	if (!bExactSameOrder)
	{
		// 在重排槽位期间保活存活手牌的底层 SWidget，防止 ClearChildren 触发 SObjectWidget 卸载与 NativeDestruct
		KeepAliveSlateWidgets.Reserve(ActiveCardWidgets.Num());
		for (const TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
		{
			if (const UShiftCardWidget* SurvivingCard = Pair.Value.Get())
			{
				TSharedPtr<SWidget> CachedSlate = SurvivingCard->GetCachedWidget();
				if (CachedSlate.IsValid())
				{
					KeepAliveSlateWidgets.Add(CachedSlate);
				}
			}
		}
		Box_HandArea->ClearChildren();
	}

	// 步骤 C：原地更新存活卡（触发 BP_OnCardFlipped）或仅创建新抽手牌，并严格保持手牌顺序
	APlayerController* OwningPC = GetOwningPlayer();
	for (int32 SlotIdx = 0; SlotIdx < TotalValidCount; ++SlotIdx)
	{
		const int32 CardIdx = ValidIndices[SlotIdx];
		const FShiftHandCardInstance& Instance = HandCards[CardIdx];
		FShiftCardDefinition CardDef;
		if (!GameData->GetCardDefinition(Instance.CardId, CardDef))
		{
			continue;
		}

		FText UnusedFailReason;
		const bool bCanPlay = Subsystem->CanPlayCard(CardIdx, UnusedFailReason);
		const bool bRelevant = Subsystem->IsCardRelevantToCurrentEvent(CardIdx);

		UShiftCardWidget* CardWidget = nullptr;
		if (TObjectPtr<UShiftCardWidget>* FoundPtr = ActiveCardWidgets.Find(Instance.InstanceId))
		{
			CardWidget = FoundPtr->Get();
		}

		if (!CardWidget)
		{
			CardWidget = OwningPC
				? CreateWidget<UShiftCardWidget>(OwningPC, CardWidgetClass)
				: CreateWidget<UShiftCardWidget>(GetWorld(), CardWidgetClass);
			if (!CardWidget)
			{
				continue;
			}

			CardWidget->InitTheme(ThemeAsset.Get());
			CardWidget->OnCardHoverTargetChanged.AddUObject(this, &UShiftHandTrayWidget::HandleChildCardHoverTargetChanged);
			CardWidget->OnBlurredCardClicked.AddUObject(this, &UShiftHandTrayWidget::HandleChildCardBlurredClicked);
			CardWidget->SetInspectBlurAlpha(CurrentInspectBlurAlpha);
			ActiveCardWidgets.Add(Instance.InstanceId, CardWidget);
		}

		CardWidget->SetupCardView(CardIdx, TotalValidCount, Instance, CardDef, bCanPlay, bRelevant, false);

		if (!bExactSameOrder)
		{
			UPanelSlot* AddedSlot = Box_HandArea->AddChild(CardWidget);
			if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(AddedSlot))
			{
				HSlot->SetPadding(FMargin(7.0f, 0.0f));
				HSlot->SetVerticalAlignment(VAlign_Bottom);
			}
		}
	}
}

void UShiftHandTrayWidget::SetInspectBlurAlpha(float InAlpha)
{
	const float ClampedAlpha = FMath::Clamp(InAlpha, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(CurrentInspectBlurAlpha, ClampedAlpha, 0.002f))
	{
		return;
	}

	CurrentInspectBlurAlpha = ClampedAlpha;

	for (TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
	{
		if (UShiftCardWidget* Card = Pair.Value.Get())
		{
			Card->SetInspectBlurAlpha(CurrentInspectBlurAlpha);
		}
	}

	UpdateEndCardAnimatedTransform();
}

bool UShiftHandTrayWidget::IsAnyInteractiveControlHovered() const
{
	if (Btn_EndPhase && Btn_EndPhase->IsHovered())
	{
		return true;
	}

	for (const TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
	{
		if (const UShiftCardWidget* Card = Pair.Value.Get())
		{
			if (Card->IsHovered() || Card->IsCardHovered())
			{
				return true;
			}
		}
	}

	return false;
}

EShiftColleagueId UShiftHandTrayWidget::GetCurrentHoveredTargetColleague() const
{
	if (!Box_HandArea)
	{
		return EShiftColleagueId::None;
	}

	for (int32 ChildIdx = 0; ChildIdx < Box_HandArea->GetChildrenCount(); ++ChildIdx)
	{
		if (const UShiftCardWidget* CardWidget = Cast<UShiftCardWidget>(Box_HandArea->GetChildAt(ChildIdx)))
		{
			if (CardWidget->IsCardHovered())
			{
				return CardWidget->GetTargetColleagueId();
			}
		}
	}

	return EShiftColleagueId::None;
}

UShiftCardWidget* UShiftHandTrayWidget::FindCardWidgetByInstanceId(int32 InstanceId) const
{
	if (const TObjectPtr<UShiftCardWidget>* FoundPtr = ActiveCardWidgets.Find(InstanceId))
	{
		return FoundPtr->Get();
	}
	return nullptr;
}

void UShiftHandTrayWidget::OnEndPhaseClicked()
{
	if (CurrentInspectBlurAlpha > 0.20f)
	{
		OnBlurredCardClicked.Broadcast();
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			Subsystem->EndCurrentPhase();
		}
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftHandTrayWidget::EnsureCardWidgetClassResolved()
{
	if (CardWidgetClass || bTriedResolveCardClass)
	{
		return;
	}
	bTriedResolveCardClass = true;

	CardWidgetClass = LoadClass<UShiftCardWidget>(
		nullptr,
		TEXT("/Game/Blueprint/UI/WBP_Card.WBP_Card_C"),
		nullptr,
		LOAD_NoWarn | LOAD_Quiet);
}

void UShiftHandTrayWidget::RefreshEndPhaseTicket(bool bPhaseResolved, bool bIsFinalPhase, bool bHandInteractive)
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;

	if (Size_EndCard)
	{
		Size_EndCard->SetWidthOverride(162.0f);
		Size_EndCard->SetHeightOverride(246.0f);
	}

	UTexture2D* EndBaseTex = ThemeAsset
		? (bPhaseResolved ? ThemeAsset->UI_EndCardSafe.Get() : ThemeAsset->UI_EndCard.Get())
		: nullptr;
	UTexture2D* EndHoverTex = ThemeAsset
		? (bPhaseResolved ? ThemeAsset->UI_EndCardSafe_Hover.Get() : ThemeAsset->UI_EndCard_Hover.Get())
		: nullptr;
	const FLinearColor FallbackNormal = bPhaseResolved ? ShiftPixelStyle::EndCardSafeBg() : ShiftPixelStyle::EndCardBg();
	const FLinearColor FallbackHover = bPhaseResolved ? ShiftPixelStyle::Green() : ShiftPixelStyle::BrassMid();
	const FLinearColor FallbackPress = bPhaseResolved ? ShiftPixelStyle::GreenDark() : ShiftPixelStyle::BrassDark();

	// 1. Btn_EndPhase 直接承载单层 4 态 9-Slice（含 UI_EndCard_Hover / UI_EndCardSafe_Hover 悬停高光）
	if (Btn_EndPhase)
	{
		Btn_EndPhase->SetIsEnabled(bHandInteractive);

		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_EndPhase,
			EndBaseTex,
			ShiftSliceMargins::CardFrame,
			FallbackNormal,
			FallbackHover,
			FallbackPress,
			1.0f,
			EndHoverTex);

		const FMargin TicketPadding = EndBaseTex
			? FMargin(8.0f, 4.0f, 12.0f, 16.0f)
			: FMargin(8.0f, 6.0f, 8.0f, 8.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_EndPhase, TicketPadding, 2.0f);

		// 确保内部 VBox 填满整张打卡票高度，使顶部 Txt_EndPhaseHeader 精准居中落在橙/绿票头带内
		if (UButtonSlot* EndBtnSlot = Cast<UButtonSlot>(Btn_EndPhase->GetContentSlot()))
		{
			EndBtnSlot->SetHorizontalAlignment(HAlign_Fill);
			EndBtnSlot->SetVerticalAlignment(VAlign_Fill);
			EndBtnSlot->SetPadding(FMargin(0.0f));
		}

		if (Border_EndCardBg)
		{
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(Border_EndCardBg, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			Border_EndCardBg->SetPadding(FMargin(0.0f));
			Border_EndCardBg->SetRenderOpacity(bHandInteractive ? 1.0f : 0.45f);
		}
	}
	else if (Border_EndCardBg)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_EndCardBg,
			EndBaseTex,
			ShiftSliceMargins::CardFrame,
			FallbackNormal,
			FLinearColor::White,
			1.0f);
		Border_EndCardBg->SetPadding(EndBaseTex
			? FMargin(8.0f, 2.0f, 12.0f, 16.0f)
			: FMargin(8.0f, 6.0f, 8.0f, 8.0f));
		Border_EndCardBg->SetRenderOpacity(bHandInteractive ? 1.0f : 0.45f);
	}

	// 2. 顶部打卡票类别条（12pt 纯白字 + 硬边阴影）
	if (Txt_EndPhaseHeader)
	{
		Txt_EndPhaseHeader->SetText(FText::FromString(bPhaseResolved
			? (bIsFinalPhase ? TEXT("准点下班") : TEXT("推进班次"))
			: TEXT("摸鱼通道")));
		Txt_EndPhaseHeader->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseHeader,
			FontAsset,
			ShiftPixelStyle::FontSizeSM,
			FVector2D(1.0f, 1.0f));
	}

	// 3. 中央 64x64（32x32 严格 2x 整数倍率）奶茶 / 下班绿箭头图标（V4 轻量化留白更舒展）
	if (Img_EndPhaseIcon)
	{
		UTexture2D* EndSprite = ThemeAsset
			? (bPhaseResolved ? ThemeAsset->Icon_ClockOut.Get() : ThemeAsset->Icon_Slacking.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyCrispImage(Img_EndPhaseIcon, EndSprite, FVector2D(64.0f, 64.0f));
	}

	// 4. 打卡票主副文案（高对比深靛墨色 + 深绿/深咖啡副标题）
	if (Txt_EndPhaseLabel)
	{
		Txt_EndPhaseLabel->SetText(FText::FromString(bPhaseResolved ? TEXT("下一阶段") : TEXT("硬扛摸鱼")));
		Txt_EndPhaseLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseLabel,
			FontAsset,
			ShiftPixelStyle::FontSizeMD,
			FVector2D::ZeroVector);
	}

	if (Txt_EndPhaseSub)
	{
		Txt_EndPhaseSub->SetText(FText::FromString(bPhaseResolved
			? TEXT("结束本时段\n[Space]")
			: TEXT("硬扛+1牌\n[Space]")));
		Txt_EndPhaseSub->SetColorAndOpacity(FSlateColor(
			bPhaseResolved ? ShiftPixelStyle::GreenDark() : ShiftPixelStyle::CoffeeDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseSub,
			FontAsset,
			ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
		Txt_EndPhaseSub->SetLineHeightPercentage(1.30f);
	}

	UpdateEndCardAnimatedTransform();
	BP_OnEndPhaseCardRefreshed(bPhaseResolved, bIsFinalPhase, bHandInteractive);
}

void UShiftHandTrayWidget::UpdateEndCardAnimatedTransform()
{
	UWidget* TargetTicketWidget = Size_EndCard ? static_cast<UWidget*>(Size_EndCard.Get()) : static_cast<UWidget*>(Btn_EndPhase.Get());
	if (!TargetTicketWidget)
	{
		return;
	}

	const float HoverEase = 1.0f - FMath::Pow(1.0f - FMath::Clamp(CurrentEndCardHoverAlpha, 0.0f, 1.0f), 2.2f);
	float EndY = CurrentInspectBlurAlpha * 30.0f - HoverEase * 12.0f;
	if (CurrentEndCardHoverAlpha <= 0.005f || CurrentEndCardHoverAlpha >= 0.995f)
	{
		EndY = FMath::RoundToFloat(EndY);
	}

	TargetTicketWidget->SetRenderTranslation(FVector2D(0.0f, EndY));
	TargetTicketWidget->SetRenderOpacity(FMath::Lerp(1.0f, 0.16f, CurrentInspectBlurAlpha));
}

void UShiftHandTrayWidget::HandleChildCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered)
{
	OnCardHoverTargetChanged.Broadcast(TargetColleague, bIsHovered);
}

void UShiftHandTrayWidget::HandleChildCardBlurredClicked()
{
	OnBlurredCardClicked.Broadcast();
}

void UShiftHandTrayWidget::ClearAllActiveCards()
{
	for (TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
	{
		if (UShiftCardWidget* Card = Pair.Value.Get())
		{
			Card->OnCardHoverTargetChanged.RemoveAll(this);
			Card->OnBlurredCardClicked.RemoveAll(this);
			Card->RemoveFromParent();
		}
	}
	ActiveCardWidgets.Empty();
}
