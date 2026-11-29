#include "UI/ShiftHandTrayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "shift.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Text/TextLayout.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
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

	if (bPendingFullShuffleSwap)
	{
		FullShuffleExitRemaining -= InDeltaTime;
		if (FullShuffleExitRemaining <= 0.0f)
		{
			bPendingFullShuffleSwap = false;
			FullShuffleExitRemaining = 0.0f;
			if (UGameInstance* GI = GetGameInstance())
			{
				if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
				{
					const bool bPlayFullDeal = (Subsystem->GetFlowState() == EShiftFlowState::HandReady);
					SyncHandWidgetsNow(Subsystem, false, bPlayFullDeal, true);
				}
			}
		}
	}

	const bool bEndInteractable = IsVisible() && Btn_EndPhase && Btn_EndPhase->GetIsEnabled() && CurrentInspectBlurAlpha <= 0.05f;
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_EndPhase, bEndInteractable, 1.05f);
	const float TargetEndHover = (bEndInteractable && Btn_EndPhase->IsHovered())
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
	const bool bMismatchBeat = Subsystem->IsMismatchBeatActive();
	const bool bHandInteractive = (FlowState == EShiftFlowState::HandReady) && !bMismatchBeat;
	const bool bPhaseResolved = Subsystem->IsPhaseResolved();
	const int32 MaxPhases = FMath::Max(1, GameData ? GameData->MaxPhaseOneDay : 6);
	const bool bIsFinalPhase = (Subsystem->GetPhaseIndex() >= MaxPhases - 1);
	const int32 ExtraSlackBlame = Subsystem->GetCurrentSlackExtraBlame();

	RefreshEndPhaseTicket(bPhaseResolved, bIsFinalPhase, bHandInteractive, ExtraSlackBlame);

	if (!Box_HandArea)
	{
		return;
	}

	Box_HandArea->SetRenderOpacity(bHandInteractive ? 1.0f : (bMismatchBeat ? 0.52f : 0.38f));
	Box_HandArea->SetVisibility(bHandInteractive
		? ESlateVisibility::SelfHitTestInvisible
		: ESlateVisibility::HitTestInvisible);

	const int32 CurRefreshRev = Subsystem->GetHandRefreshRevision();
	const EShiftHandRefreshKind RefreshKind = Subsystem->GetLastHandRefreshKind();
	const bool bHasNewRefresh = (LastObservedHandRefreshRevision != CurRefreshRev);
	const EShiftFlowState PrevFlowState = LastObservedFlowState;
	LastObservedFlowState = FlowState;

	if (FlowState != EShiftFlowState::HandReady)
	{
		// 非出牌态取消收牌延迟；若期间重洗则延后到回到 HandReady 再播发牌动画
		bPendingFullShuffleSwap = false;
		FullShuffleExitRemaining = 0.0f;
		if (bHasNewRefresh)
		{
			LastObservedHandRefreshRevision = CurRefreshRev;
			if (RefreshKind == EShiftHandRefreshKind::FullRedraw)
			{
				bPendingOpeningDealWhenReady = true;
			}
		}
		SyncHandWidgetsNow(Subsystem, false, false, bHasNewRefresh);
		return;
	}

	if (bPendingOpeningDealWhenReady && PrevFlowState != EShiftFlowState::HandReady && !bMismatchBeat)
	{
		bPendingOpeningDealWhenReady = false;
		LastObservedHandRefreshRevision = CurRefreshRev;
		bPendingFullShuffleSwap = false;
		FullShuffleExitRemaining = 0.0f;
		SyncHandWidgetsNow(Subsystem, false, true, true);
		PlayDealAudioCue(true);
		return;
	}

	// 等待旧牌收走动画结束，期间跳过普通刷新
	if (bPendingFullShuffleSwap && !bHasNewRefresh)
	{
		return;
	}

	if (bHasNewRefresh)
	{
		LastObservedHandRefreshRevision = CurRefreshRev;

		// 整手重洗先播旧牌下收动画，结束后再错峰发新牌
		if (RefreshKind == EShiftHandRefreshKind::FullRedraw &&
			ActiveCardWidgets.Num() > 0 &&
			!bPendingFullShuffleSwap &&
			!bMismatchBeat)
		{
			for (TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
			{
				if (UShiftCardWidget* OldCard = Pair.Value.Get())
				{
					OldCard->PlayShuffleOut(0.14f);
				}
			}
			bPendingFullShuffleSwap = true;
			FullShuffleExitRemaining = 0.14f;
			PlayDealAudioCue(true);
			return;
		}

		bPendingFullShuffleSwap = false;
		FullShuffleExitRemaining = 0.0f;
		const bool bDoFullDeal = (RefreshKind == EShiftHandRefreshKind::FullRedraw);
		const bool bDoSingleDraw = (RefreshKind == EShiftHandRefreshKind::SingleDraw);
		SyncHandWidgetsNow(Subsystem, bDoSingleDraw, bDoFullDeal, true);
		if (bDoFullDeal || bDoSingleDraw)
		{
			PlayDealAudioCue(bDoFullDeal);
		}
		return;
	}

	SyncHandWidgetsNow(Subsystem, false, false, false);
}

void UShiftHandTrayWidget::SyncHandWidgetsNow(
	const UShiftGameSubsystem* Subsystem,
	bool bAnimateSingleDraw,
	bool bAnimateFullRedraw,
	bool bClearExistingNewBadges)
{
	if (!Subsystem || !Box_HandArea)
	{
		return;
	}

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const EShiftFlowState FlowState = Subsystem->GetFlowState();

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
		// 保活存活卡的 SWidget，防止 ClearChildren 卸载并触发 NativeDestruct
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

	APlayerController* OwningPC = GetOwningPlayer();
	const float CardPadX = (TotalValidCount >= 5) ? 4.0f : 7.0f;
	const float CardStepWidth = 184.0f + CardPadX * 2.0f;
	int32 NewCardOrdinal = 0;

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
		bool bNewlyCreated = false;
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
			bNewlyCreated = true;
		}

		CardWidget->SetupCardView(CardIdx, TotalValidCount, Instance, CardDef, bCanPlay, bRelevant, false);

		if (!bExactSameOrder)
		{
			UPanelSlot* AddedSlot = Box_HandArea->AddChild(CardWidget);
			if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(AddedSlot))
			{
				HSlot->SetPadding(FMargin(CardPadX, 0.0f));
				HSlot->SetVerticalAlignment(VAlign_Bottom);
			}
		}
		else if (UHorizontalBoxSlot* ExistingSlot = Cast<UHorizontalBoxSlot>(CardWidget->Slot))
		{
			ExistingSlot->SetPadding(FMargin(CardPadX, 0.0f));
		}

		if (bAnimateFullRedraw)
		{
			CardWidget->PlayDealEntrance(
				static_cast<float>(SlotIdx) * 0.060f,
				FVector2D(44.0f, 108.0f),
				6.0f,
				false);
		}
		else if (bNewlyCreated)
		{
			if (bAnimateSingleDraw && FlowState == EShiftFlowState::HandReady)
			{
				CardWidget->PlayDealEntrance(
					static_cast<float>(NewCardOrdinal) * 0.065f,
					FVector2D(150.0f, 92.0f),
					9.0f,
					true);
				++NewCardOrdinal;
			}
		}
		else
		{
			if (bClearExistingNewBadges)
			{
				CardWidget->SetNewBadgeVisible(false);
			}
			if (FlowState == EShiftFlowState::HandReady)
			{
				if (const int32* OldSlotPtr = PreviousSlotIndexByInstanceId.Find(Instance.InstanceId))
				{
					const int32 SlotDelta = (*OldSlotPtr) - SlotIdx;
					if (SlotDelta != 0)
					{
						CardWidget->TriggerSlotSlideFromDeltaX(static_cast<float>(SlotDelta) * CardStepWidth);
					}
				}
			}
		}
	}

	// 仅在 HandReady 更新槽位历史，保证二段交锋返回后仍能计算补位滑移
	if (FlowState == EShiftFlowState::HandReady)
	{
		PreviousSlotIndexByInstanceId.Reset();
		for (int32 SlotIdx = 0; SlotIdx < TotalValidCount; ++SlotIdx)
		{
			PreviousSlotIndexByInstanceId.Add(HandCards[ValidIndices[SlotIdx]].InstanceId, SlotIdx);
		}
	}
}

void UShiftHandTrayWidget::PlayDealAudioCue(bool bIsFullShuffle)
{
	if (ThemeAsset)
	{
		if (USoundBase* DealSFX = ThemeAsset->ResolveCardDealSFX(bIsFullShuffle))
		{
			float MasterVol = 1.0f;
			if (UGameInstance* GI = GetGameInstance())
			{
				if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
				{
					MasterVol = GS->GetSFXVolume();
				}
			}
			if (MasterVol > KINDA_SMALL_NUMBER)
			{
				const float Pitch = bIsFullShuffle ? 1.0f : FMath::FRandRange(0.95f, 1.06f);
				UGameplayStatics::PlaySound2D(this, DealSFX, (bIsFullShuffle ? 0.88f : 0.82f) * MasterVol, Pitch);
			}
		}
	}
}

void UShiftHandTrayWidget::TriggerWaveFlipRipple()
{
	if (!Box_HandArea)
	{
		return;
	}
	const int32 ChildCount = Box_HandArea->GetChildrenCount();
	for (int32 ChildIdx = 0; ChildIdx < ChildCount; ++ChildIdx)
	{
		if (UShiftCardWidget* Card = Cast<UShiftCardWidget>(Box_HandArea->GetChildAt(ChildIdx)))
		{
			Card->ApplyWaveFlipDelay(static_cast<float>(ChildIdx) * 0.036f);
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

UShiftCardWidget* UShiftHandTrayWidget::FindCardWidgetByCardId(FName CardId) const
{
	if (CardId.IsNone() || !Box_HandArea)
	{
		return nullptr;
	}
	const int32 ChildCount = Box_HandArea->GetChildrenCount();
	for (int32 i = 0; i < ChildCount; ++i)
	{
		if (UShiftCardWidget* Card = Cast<UShiftCardWidget>(Box_HandArea->GetChildAt(i)))
		{
			if (Card->GetCardId() == CardId)
			{
				return Card;
			}
		}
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
			if (Subsystem->GetFlowState() == EShiftFlowState::HandReady && !Subsystem->IsMismatchBeatActive())
			{
				ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::ClockPunch, 0.82f, 1.0f);
			}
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

void UShiftHandTrayWidget::RefreshEndPhaseTicket(bool bPhaseResolved, bool bIsFinalPhase, bool bHandInteractive, int32 ExtraSlackBlame)
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	if (Size_EndCard)
	{
		Size_EndCard->SetWidthOverride(162.0f);
		Size_EndCard->SetHeightOverride(246.0f);
	}

	UTexture2D* EndBaseTex = ThemeAsset ? ThemeAsset->UI_EndCard.Get() : nullptr;
	UTexture2D* EndHoverTex = ThemeAsset ? ThemeAsset->UI_EndCard_Hover.Get() : nullptr;
	const FLinearColor FallbackNormal = ShiftPixelStyle::EndCardBg();
	const FLinearColor FallbackHover = ShiftPixelStyle::BrassMid();
	const FLinearColor FallbackPress = ShiftPixelStyle::BrassDark();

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
			? FMargin(8.0f, 2.0f, 12.0f, 16.0f)
			: FMargin(8.0f, 6.0f, 8.0f, 8.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_EndPhase, TicketPadding, 2.0f);

		// 填满按钮高度以使顶部票头文本对齐贴图票头带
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

	if (Txt_EndPhaseHeader)
	{
		Txt_EndPhaseHeader->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SLACK PASS"), TEXT("摸鱼通道"))));
		Txt_EndPhaseHeader->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		Txt_EndPhaseHeader->SetJustification(ETextJustify::Center);
		Txt_EndPhaseHeader->SetClipping(EWidgetClipping::ClipToBounds);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseHeader,
			FontAsset,
			ShiftPixelStyle::FontSizeSM,
			FVector2D(1.0f, 1.0f));
		if (USizeBox* HeaderSizeBox = Cast<USizeBox>(Txt_EndPhaseHeader->GetParent()))
		{
			HeaderSizeBox->SetHeightOverride(24.0f);
		}
		if (USizeBoxSlot* HeaderSizeSlot = Cast<USizeBoxSlot>(Txt_EndPhaseHeader->Slot))
		{
			HeaderSizeSlot->SetHorizontalAlignment(HAlign_Center);
			HeaderSizeSlot->SetVerticalAlignment(VAlign_Center);
			HeaderSizeSlot->SetPadding(FMargin(0.0f, ShiftLoc::IsEN() ? 0.0f : 2.0f, 0.0f, 0.0f));
		}
		else if (UVerticalBoxSlot* HeaderVSlot = Cast<UVerticalBoxSlot>(Txt_EndPhaseHeader->Slot))
		{
			HeaderVSlot->SetHorizontalAlignment(HAlign_Center);
			HeaderVSlot->SetVerticalAlignment(VAlign_Center);
			HeaderVSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 4.0f));
		}
	}

	if (Img_EndPhaseIcon)
	{
		UTexture2D* EndSprite = ThemeAsset ? ThemeAsset->Icon_Slacking.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyCrispImage(Img_EndPhaseIcon, EndSprite, FVector2D(64.0f, 64.0f));
	}

	if (Txt_EndPhaseLabel)
	{
		Txt_EndPhaseLabel->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SLACK OFF"), TEXT("摸鱼"))));
		Txt_EndPhaseLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseLabel,
			FontAsset,
			ShiftPixelStyle::FontSizeMD,
			FVector2D::ZeroVector);
	}

	if (Txt_EndPhaseSub)
	{
		const FString SubStr = (ExtraSlackBlame > 0)
			? (ShiftLoc::IsEN()
				? FString::Printf(TEXT("[Space]\nCRUNCH +%d"), ExtraSlackBlame)
				: FString::Printf(TEXT("[Space]\n高压锅+%d"), ExtraSlackBlame))
			: FString(TEXT("[Space]"));
		Txt_EndPhaseSub->SetText(FText::FromString(SubStr));
		Txt_EndPhaseSub->SetColorAndOpacity(FSlateColor(
			(ExtraSlackBlame > 0) ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::CoffeeDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseSub,
			FontAsset,
			(ExtraSlackBlame > 0) ? ShiftPixelStyle::FontSizeXS : ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
		Txt_EndPhaseSub->SetLineHeightPercentage(1.22f);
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
	PreviousSlotIndexByInstanceId.Empty();
	bPendingFullShuffleSwap = false;
	FullShuffleExitRemaining = 0.0f;
}
