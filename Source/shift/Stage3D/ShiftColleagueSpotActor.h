#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ShiftTypes.h"
#include "ShiftColleagueSpotActor.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTexture2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable)
class SHIFT_API AShiftColleagueSpotActor : public AActor
{
	GENERATED_BODY()

public:
	AShiftColleagueSpotActor();

	static constexpr int32 MaxPotSlotCount = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Config")
	EShiftColleagueId BoundColleagueId = EShiftColleagueId::Li;

	// true = 左侧工位向右延展（左尖角），false = 右侧工位向左延展（右尖角）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Config")
	bool bBubbleExtendsRight = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	TObjectPtr<UTexture2D> ColleagueSpriteTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	TObjectPtr<UTexture2D> ColleagueHighBlameTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals", meta = (ClampMin = "1", ClampMax = "4"))
	int32 HighBlameExpressionThreshold = 2;

	// 需暴露 Texture 参数 SpriteTex，为空时回退默认立牌材质
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	TObjectPtr<UMaterialInterface> StandeeBaseMaterial;

	// 可选暴露 Vector 参数 TintColor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	TObjectPtr<UMaterialInterface> PotBaseMaterial;

	// 仅编辑期预览，PIE 运行时由 Subsystem 接管
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Debug", meta = (ClampMin = "0", ClampMax = "4"))
	int32 EditorPreviewBlame = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	FLinearColor PotNormalColor = FLinearColor(0.08f, 0.09f, 0.14f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	FLinearColor PotWarningColor = FLinearColor(0.92f, 0.18f, 0.28f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout", meta = (ClampMin = "10.0"))
	float PotSpacing = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout", meta = (ClampMin = "80.0"))
	float PotBaseHeight = 172.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout")
	FVector PotBaseScale = FVector(0.22f, 0.22f, 0.16f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	bool bBillboardFaceCamera = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals", meta = (ClampMin = "0.2", ClampMax = "6.0"))
	float BlameHighlightDuration = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals", meta = (ClampMin = "0.0"))
	float BlameHighlightLightIntensity = 12000.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<USceneComponent> SpotRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> SpotDeskMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> SpotMonitorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> SpotChairMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> StandeeBaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> ColleagueBodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> PotPipMeshes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UPointLightComponent> BlameHighlightLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
	TObjectPtr<USceneComponent> NameplateAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
	TObjectPtr<USceneComponent> SpeechBubbleAnchor;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void RefreshSpotVisual(int32 CurrentBlame, bool bIsLeaves);

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void TriggerTalkBounce();

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void TriggerBlameHighlight(float DurationSeconds = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void SetAimedTarget(bool bInAimed);

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void ApplyStandeeMaterial();

	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	FVector GetNameplateWorldLocation() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	FVector GetSpeechBubbleWorldLocation() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	bool ShouldBubbleExtendRight() const { return bBubbleExtendsRight; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D")
	void BP_OnSpotVisualRefreshed(int32 CurrentBlame, bool bIsLeaves);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StandeeMID;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> PotMIDs;

	int32 DisplayedBlame = 0;
	int32 CachedMaxBlame = 4;
	bool bDisplayedLeaves = false;
	bool bShowingHighBlameTexture = false;
	bool bIsAimedTarget = false;
	float AimedRampAlpha = 0.0f;

	FVector InitialStandeeLocation = FVector::ZeroVector;
	FRotator InitialStandeeRotation = FRotator::ZeroRotator;
	FVector InitialStandeeScale = FVector::OneVector;

	float AnimElapsed = 0.0f;
	float BounceRemaining = 0.0f;
	float ExpressionShakeRemaining = 0.0f;
	float BlameHighlightRemaining = 0.0f;
	float LeaveFallAlpha = 0.0f;
	TArray<float> PotPopTimers;

	float LastAppliedHighlightIntensity = -1.0f;
	float LastAppliedHighlightStrength = -1.0f;
	int32 LastLaidOutActivePots = -1;

	void EnsureDefaultVisualAssets();
	void UpdateStandeeExpressionTexture(bool bHighBlame);
	void LayoutPotPips(int32 VisibleCount, float TimeSec, bool bWarningMode);
	FLinearColor GetColleagueHighlightColor() const;

	UFUNCTION()
	void OnColleagueUpdatedHandler(EShiftColleagueId ColleagueId, int32 NewBlame, bool bIsLeave);

	UFUNCTION()
	void OnFeedbackCueTriggeredHandler(const FShiftFeedbackCueData& CueData);

	UFUNCTION()
	void OnStateChangedHandler();
};
