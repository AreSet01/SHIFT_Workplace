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

/**
 * 替罪羊同事 3D 工位 Actor（关卡中放 3 个，分别绑定 Li / Zhang / Chen）：
 * 采用“方案 A：2.5D 像素立牌同事 + 3D 工位与头顶悬浮黑锅”，
 * 只读订阅 UShiftGameSubsystem 委托实时刷新立牌受惊弹跳、爆煲倒伏离场与头顶 0~4 颗锅块表现。
 */
UCLASS(Blueprintable)
class SHIFT_API AShiftColleagueSpotActor : public AActor
{
	GENERATED_BODY()

public:
	AShiftColleagueSpotActor();

	static constexpr int32 MaxPotSlotCount = 6;

	// =========================================================================
	// 1. Properties：工位绑定标识、2.5D 立牌材质配置与 3D 组件树
	// =========================================================================

	/** 该工位绑定的替罪羊同事（在关卡细节面板分别设为 Li / Zhang / Chen） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Config")
	EShiftColleagueId BoundColleagueId = EShiftColleagueId::Li;

	/** [V3 增量] 气泡延展偏好方向：true 表示位于舞台左侧（漫画气泡向右上方延展、左尖角），false 表示右侧（向左上方延展、右尖角） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Config")
	bool bBubbleExtendsRight = true;

	/** 可选：自定义像素立牌贴图（低锅正常态）；为空时按 BoundColleagueId 自动回退加载 /Game/UI/PixelArt/T_Spr_Li|Zhang|Chen */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	TObjectPtr<UTexture2D> ColleagueSpriteTexture;

	/** [V5] 可选：高锅破防态像素立牌贴图；为空时自动回退加载 /Game/UI/PixelArt/T_Spr_Li_High|Zhang_High|Chen_High */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	TObjectPtr<UTexture2D> ColleagueHighBlameTexture;

	/** [V5] 触发立牌切换为高锅破防表情的黑锅阈值（默认 >= 2 锅即进入高压破防态） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals", meta = (ClampMin = "1", ClampMax = "4"))
	int32 HighBlameExpressionThreshold = 2;

	/** 可选：2.5D 像素立牌基础材质（需暴露 Texture 参数 SpriteTex）；为空时自动回退 /Game/Art/Stage3D/Materials/M_ShiftPixelStandee */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	TObjectPtr<UMaterialInterface> StandeeBaseMaterial;

	/** 可选：头顶 3D 锅块基础材质（可选暴露 Vector 参数 TintColor） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	TObjectPtr<UMaterialInterface> PotBaseMaterial;

	/** 编辑器预览用背锅数（仅编辑期预览，PIE 运行时立即由 Subsystem 接管） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Debug", meta = (ClampMin = "0", ClampMax = "4"))
	int32 EditorPreviewBlame = 0;

	/** 锅块常态色（深铸铁炭黑） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	FLinearColor PotNormalColor = FLinearColor(0.08f, 0.09f, 0.14f, 1.0f);

	/** 锅块临界爆煲预警色（高饱和警示红） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	FLinearColor PotWarningColor = FLinearColor(0.92f, 0.18f, 0.28f, 1.0f);

	/** 头顶锅块横向间距（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout", meta = (ClampMin = "10.0"))
	float PotSpacing = 30.0f;

	/** 头顶锅块基础高度（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout", meta = (ClampMin = "80.0"))
	float PotBaseHeight = 172.0f;

	/** 锅块标准缩放 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout")
	FVector PotBaseScale = FVector(0.22f, 0.22f, 0.16f);

	/** 是否让 2.5D 像素立牌始终沿水平面正对玩家镜头（避免左右环顾时立牌出现斜切透视变形） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals")
	bool bBillboardFaceCamera = true;

	/** 被甩锅命中后的 3D 高亮持续时长（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals", meta = (ClampMin = "0.2", ClampMax = "6.0"))
	float BlameHighlightDuration = 2.2f;

	/** 被甩锅命中时打亮该同事立牌的局部补光峰值强度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals", meta = (ClampMin = "0.0"))
	float BlameHighlightLightIntensity = 12000.0f;

	/** 根节点 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<USceneComponent> SpotRoot;

	/** 同事工位桌面几何体占位 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> SpotDeskMesh;

	/** 同事桌面显示器占位（偏侧摆放，避免遮挡同事立牌正脸） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> SpotMonitorMesh;

	/** 同事办公椅靠背占位 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> SpotChairMesh;

	/** 2.5D 像素立牌底座 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> StandeeBaseMesh;

	/** 2.5D 像素立牌本体（保留文档命名 ColleagueBodyMesh，阶段 2 可直接精修换皮） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> ColleagueBodyMesh;

	/** 同事头顶悬浮的 3D 锅块（固定 6 槽位，按 CurrentBlame 动态居中显隐） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> PotPipMeshes;

	/** 被甩锅命中时的局部 3D 高亮聚光（不投阴影，仅在甩锅后脉冲点亮一会再平滑熄灭） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UPointLightComponent> BlameHighlightLight;

	// --- [V3 增量] 2D HUD 投影锚点（可在关卡细节面板微调相对偏移） ---
	/** 角色随身铭牌锚点（默认置于立牌底座前/胸口下方，承载 WBP_ColleagueBadge） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
	TObjectPtr<USceneComponent> NameplateAnchor;

	/** 在座同事漫画气泡锚点（默认置于立牌头部嘴侧，承载 WBP_WorldSpeechBubble） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
	TObjectPtr<USceneComponent> SpeechBubbleAnchor;

	// =========================================================================
	// 2. Functions：视觉刷新、锚点查询与委托监听
	// =========================================================================

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	/** 刷新当前工位的 3D 表现（同事立牌状态 + 头顶 0~4 颗锅块居中显隐与预警） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void RefreshSpotVisual(int32 CurrentBlame, bool bIsLeaves);

	/** 触发一次同事立牌对话命中弹跳（用于玩家话语飞达工位时的反馈） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void TriggerTalkBounce();

	/** 触发被甩锅后的 3D 持续高亮（局部点光 + 立牌微幅放大脉冲 + 头顶锅块红光闪烁） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void TriggerBlameHighlight(float DurationSeconds = -1.0f);

	/** [V5] 当玩家悬停/拖拽甩锅牌或二段蓄力瞄准该同事时，立牌实时受惊抖动与惊慌表情预览 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void SetAimedTarget(bool bInAimed);

	/** 应用或重新解析像素立牌材质与角色贴图 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void ApplyStandeeMaterial();

	/** [V3 增量] 获取角色随身铭牌锚点的世界坐标（供 UShiftMainWidget 投影定位 WBP_ColleagueBadge） */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	FVector GetNameplateWorldLocation() const;

	/** [V3 增量] 获取在座同事漫画气泡锚点的世界坐标（供 UShiftMainWidget 投影定位 WBP_WorldSpeechBubble） */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	FVector GetSpeechBubbleWorldLocation() const;

	/** [V3 增量] 查询该工位的漫画气泡是否偏好向右上方延展（true=左尖角向右延展，false=右尖角向左延展） */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	bool ShouldBubbleExtendRight() const { return bBubbleExtendsRight; }

	/** 蓝图扩展钩子（后续可在此挂载受惊音效、爆煲粒子等） */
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
