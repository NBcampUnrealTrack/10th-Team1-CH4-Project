// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "CameraOcclusionComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPrimitiveComponent;

// 페이드 중인 컴포넌트 하나의 상태
USTRUCT()
struct FOcclusionFadeEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> OriginalMaterials; // 페이드가 끝나면 되돌릴 원본

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterials;

	UPROPERTY()
	float CurrentAlpha = 1.f;

	UPROPERTY()
	bool bOccluding = false; // 이번 틱에 시야를 가리고 있는지
};

/**
 * 카메라와 뷰 타깃 사이를 가리는 벽/소품을 반투명하게 만든다. 로컬 플레이어 컨트롤러에만 붙는다.
 * 대상 머티리얼에는 FadeParameterName 스칼라 파라미터(1 = 불투명)가 있어야 한다.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NINJAACADEMY_API UCameraOcclusionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCameraOcclusionComponent();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void CollectOccluders(const FVector& Start, const FVector& End, const AActor* ViewTarget, TSet<UPrimitiveComponent*>& OutOccluders) const;
	void BeginFade(UPrimitiveComponent* Component, FOcclusionFadeEntry& Entry) const;
	void ApplyAlpha(const FOcclusionFadeEntry& Entry) const;
	void EndFade(UPrimitiveComponent* Component, const FOcclusionFadeEntry& Entry) const;

protected:
	// 가려졌을 때 목표 불투명도 (0 = 완전히 사라짐, 1 = 그대로)
	UPROPERTY(EditDefaultsOnly, Category = "CameraOcclusion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FadedAlpha = 0.25f;

	// 초당 알파 변화량
	UPROPERTY(EditDefaultsOnly, Category = "CameraOcclusion")
	float FadeSpeed = 4.f;

	// 가리는 오브젝트를 다시 찾는 주기(초). 알파 보간은 이 값과 상관없이 매 프레임 진행된다.
	UPROPERTY(EditDefaultsOnly, Category = "CameraOcclusion")
	float TraceInterval = 0.05f;

	// 스윕 구체 반경. 클수록 벽 모서리를 더 일찍 투명하게 만든다.
	UPROPERTY(EditDefaultsOnly, Category = "CameraOcclusion")
	float TraceRadius = 12.f;

	UPROPERTY(EditDefaultsOnly, Category = "CameraOcclusion")
	FName FadeParameterName = TEXT("FadeAlpha");

	// 이 태그가 붙은 액터/컴포넌트는 페이드하지 않는다. (바닥, 외곽 지형 등)
	UPROPERTY(EditDefaultsOnly, Category = "CameraOcclusion")
	FName NoFadeTag = TEXT("NoFade");

private:
	UPROPERTY(Transient)
	TMap<TObjectPtr<UPrimitiveComponent>, FOcclusionFadeEntry> FadeEntries;

	TSet<TWeakObjectPtr<UPrimitiveComponent>> CachedOccluders; // 마지막 스윕 결과
	float TraceTimer = 0.f;
};
