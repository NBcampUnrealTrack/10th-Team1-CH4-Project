// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NACharacterMovementComponent.generated.h"

/**
 * 캡슐 + 변신 메시 콜리전으로 이동/회전을 막는 CharacterMovement
 *
 * CMC는 이동이든 회전(Orient Rotation To Movement)이든 전부 MoveUpdatedComponent를 거침
 * → 거기 하나만 재정의
 *
 * 1. 캡슐로 평소처럼 이동/회전
 * 2. 메시 콜리전 모양이 전보다 더 깊이 박혔으면 → 취소하고 "막혔다"고 알려줌
 *
 * 메시 콜리전 모양
 *  - 동물: Physics Asset의 캡슐들 (다리처럼 낮은 건 제외 → 바닥/계단은 캡슐 담당)
 *  - 물체: StaticMesh의 Simple Collision 그대로 (엔진이 컴포넌트 모양으로 직접 검사)
 *
 * 네트워크: 서버/클라가 같은 검사를 하므로 부모 CMC 예측/보정이 그대로 동작
 *
 * 위치 고정 (학생: 이동하지 않고 A/D로 제자리 회전)
 *  - 회전 입력을 입력 핸들러에서 직접 돌리지 않고, 이동 데이터(압축 플래그)에 실어 서버로 보냄
 *  - 서버/클라가 PhysicsRotation에서 같은 입력으로 같은 회전을 계산 → 예측, MoveCombine, 재실행, 서버 권위가 그대로 동작
 *  - 위치 고정이 아닌 이동(교수, AI 동물, 평소의 학생)은 기존 동작과 같음
 */
UCLASS()
class NINJAACADEMY_API UNACharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;

protected:
	virtual bool MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep,
		FHitResult* OutHit = nullptr, ETeleportType Teleport = ETeleportType::None) override;
	virtual void ControlledCharacterMove(const FVector& InputVector, float DeltaSeconds) override;
	virtual void PhysicsRotation(float DeltaTime) override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;

public:
	// 위치 고정 중 회전 속도 (초당 도). 학생 캐릭터가 BeginPlay에서 설정한다. (서버와 클라이언트가 같아야 한다)
	float PositionLockTurnRate = 120.f;

	// 이 캐릭터를 조종하는 머신에서, 위치 고정을 원하는지 알려 준다. (서버는 이동 데이터로 받는다)
	void SetWantsPositionLock(bool bWants) { bPositionLockIntent = bWants; }

	// 위치 고정 중 회전 입력 (-1: 왼쪽, 1: 오른쪽). 다음 이동에 쓰이고 비워진다. (AddMovementInput과 같은 방식)
	void SetPositionLockTurnInput(float Input) { PendingPositionLockTurn = Input; }

	// 지금 처리 중인 이동이 위치 고정인지. 이동마다 서버와 클라이언트가 같은 값을 쓴다.
	bool IsPositionLocked() const { return bWantsPositionLock; }

	// 이번 이동의 위치 고정 상태. 이동 데이터(압축 플래그)로 서버에 전달되므로 외부에서 직접 쓰지 않는다.
	bool bWantsPositionLock = false;
	int8 PositionLockTurn = 0;

private:
	struct FBodyShape
	{
		FCollisionShape Shape;
		FVector Location;
		FQuat Rotation;
	};

	// 변신 메시 (플레이어: 변신 상태에 따라 / AI 동물: SkeletalMesh / 없으면 nullptr)
	UPrimitiveComponent* GetBodyComponent() const;

	// 몸 앞/뒤 끝 아래의 땅을 찾아서, 그 기울기에 맞춰 변신 메시를 기울임 (캡슐은 세워 둠)
	void UpdateSlopeTilt(UPrimitiveComponent* Body, float DeltaTime);

	// 동물: 캡슐이 CapsuleTransform에 있을 때 Physics Asset 캡슐들의 월드 위치 (다리 제외)
	void GetBodyShapes(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, TArray<FBodyShape>& OutShapes) const;

	// 캡슐이 CapsuleTransform에 있을 때 변신 메시가 박혀 있는 컴포넌트와 그 깊이
	void GetPenetrations(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, TMap<UPrimitiveComponent*, float>& OutDepths) const;

	// Old → New로 바뀔 때 새로 박히거나 더 깊이 들어갔는지
	bool IsBodyMoveBlocked(const UPrimitiveComponent* Body, const FTransform& OldCapsule, const FTransform& NewCapsule) const;

public:
	// 캡슐 바닥에서 이 높이까지는 메시 검사 안 함 (턱, 계단, 경사 시작 부분은 캡슐이 넘어가므로)
	//  - 동물: 이 높이보다 아래로 내려오는 Physics Asset 캡슐(다리)을 제외
	//  - 물체: 이 높이만큼 들어 올린 위치에서 검사
	UPROPERTY(EditAnywhere, Category = "Body Collision", meta = (ClampMin = "0"))
	float IgnoreBodyHeight = 30.f;

	// 벽에 이만큼(cm)까지 겹치는 건 허용 (살짝 닿은 정도, 애니메이션 흔들림)
	UPROPERTY(EditAnywhere, Category = "Body Collision", meta = (ClampMin = "0"))
	float DepthTolerance = 1.f;

	// 경사면에 맞춰 메시가 기울어지는 속도 (0이면 즉시)
	UPROPERTY(EditAnywhere, Category = "Body Collision", meta = (ClampMin = "0"))
	float SlopeTiltSpeed = 10.f;

	// 검사 모양 그리기 (초록: 안 겹침, 빨강: 겹침) + 막힐 때 로그
	UPROPERTY(EditAnywhere, Category = "Body Collision")
	bool bDebugBodyCollision = false;

private:
	// 로컬 플레이어가 원하는 위치 고정 여부. 이동 재실행이 bWantsPositionLock을 덮어써도 영향받지 않도록 따로 둔다.
	bool bPositionLockIntent = false;

	// 아직 이동에 쓰이지 않은 회전 입력
	float PendingPositionLockTurn = 0.f;

	// 지금 메시가 캡슐 기준으로 기울어져 있는 정도
	FQuat SlopeTilt = FQuat::Identity;

	// 몸 앞/뒤 끝 아래의 땅 (밟고 있는 바닥처럼 메시 검사에서 제외)
	TWeakObjectPtr<UPrimitiveComponent> FrontGround;
	TWeakObjectPtr<UPrimitiveComponent> RearGround;
};
