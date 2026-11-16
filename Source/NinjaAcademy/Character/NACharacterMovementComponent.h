// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NACharacterMovementComponent.generated.h"

/**
 * 캡슐 + 변신 메시로 이동/회전을 막는 CharacterMovement
 *
 * CMC는 이동이든 회전이든 전부 MoveUpdatedComponent를 거침 → 거기 하나만 재정의
 *  1. 캡슐로 평소처럼 이동/회전
 *  2. 변신 메시가 벽에 전보다 더 깊이 박혔으면 → 되돌리고 "막혔다"고 알려줌
 *     (바닥, 경사로, 계단처럼 위를 보는 면은 캡슐 담당이라 무시)
 *
 * 매 틱: 밟은 바닥 기울기에 맞춰 메시만 기울임 (보이는 것만)
 *
 * 네트워크: 서버/클라가 같은 검사를 하므로 부모 CMC 예측/보정이 그대로 동작
 */
UCLASS()
class NINJAACADEMY_API UNACharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual bool MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep,
		FHitResult* OutHit = nullptr, ETeleportType Teleport = ETeleportType::None) override;

private:
	// 검사 모양 하나 (월드 위치/회전)
	struct FBodyShape
	{
		FCollisionShape Shape;
		FVector Location;
		FQuat Rotation;
	};

	// 변신 메시 (플레이어: 변신 상태에 따라 / AI 동물: SkeletalMesh / 없으면 nullptr)
	UPrimitiveComponent* GetBodyComponent() const;

	// 캡슐이 CapsuleTransform에 있을 때의 검사 모양들
	//  - 동물: Physics Asset 캡슐들 (다리 제외)
	//  - 물체: 메시를 감싸는 상자 하나 (깊이 계산용)
	void GetBodyShapes(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, TArray<FBodyShape>& OutShapes) const;

	// 캡슐이 CapsuleTransform에 있을 때 변신 메시가 벽에 박힌 깊이의 합 (cm, 안 박혔으면 0)
	float GetPenetrationDepth(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform) const;

	// 밟은 바닥 기울기에 맞춰 메시를 천천히 기울임 (캡슐은 세워 둠)
	void UpdateSlopeTilt(UPrimitiveComponent* Body, float DeltaTime);

public:
	// 캡슐 바닥에서 이 높이까지는 메시 검사 안 함 (턱, 계단은 캡슐이 넘어가므로)
	//  - 동물: 이 높이보다 아래로 내려오는 Physics Asset 캡슐(다리)을 제외
	//  - 물체: 이 높이만큼 들어 올린 위치에서 검사
	UPROPERTY(EditAnywhere, Category = "Body Collision", meta = (ClampMin = "0"))
	float IgnoreBodyHeight = 30.f;

	// 벽에 이만큼(cm)까지 박히는 건 허용 (살짝 닿은 정도, 애니메이션 흔들림)
	UPROPERTY(EditAnywhere, Category = "Body Collision", meta = (ClampMin = "0"))
	float DepthTolerance = 1.f;

	// 경사면에 맞춰 메시가 기울어지는 속도
	UPROPERTY(EditAnywhere, Category = "Body Collision", meta = (ClampMin = "0"))
	float SlopeTiltSpeed = 10.f;

	// 검사 모양 그리기 (초록: 안 박힘, 빨강: 박힘)
	UPROPERTY(EditAnywhere, Category = "Body Collision")
	bool bDebugBodyCollision = false;

private:
	// 지금 메시가 캡슐 기준으로 기울어져 있는 정도
	FQuat SlopeTilt = FQuat::Identity;
};
