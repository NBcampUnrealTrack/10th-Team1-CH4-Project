// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"

#include "NACharacterMovementComponent.generated.h"

/**
 * 캡슐 + 변신 메시로 이동/회전을 막는 CharacterMovement
 *
 * CMC는 이동이든 회전이든 전부 MoveUpdatedComponent를 거침 → 거기 하나만 재정의
 *  1. 캡슐로 평소처럼 이동/회전
 *  2. 변신 메시가 벽에 전보다 더 깊이 박혔으면 → 되돌리고 "막혔다"고 알려줌
 *     (바닥, 경사로, 계단처럼 위를 보는 면은 캡슐 담당이라 무시)
 *
 * 캐릭터끼리 (학생, 교수, AI)
 *  - 캡슐은 Pawn을 무시하고, 메시가 Pawn 타입 + Pawn Block → 캐릭터끼리는 캡슐이 아니라 메시 모양으로 부딪힌다.
 *  - 이동 전에 메시 모양들을 이동 방향으로 쓸어서, 다른 캐릭터의 메시에 먼저 닿는 곳까지만 이동하고 그 닿음 정보를 CMC에 준다.
 *    → 벽에 막힌 것과 같이 미끄러지거나 제자리에 서서 애니메이션만 재생된다. (되돌리지 않으므로 떨리지 않음)
 *  - 올라서기: 캡슐은 다른 캐릭터를 무시하지만, 바닥 검사와 낙하 착지에서만 "올라설 수 있는 캐릭터"
 *    (CanBeBaseForCharacter: 물체로 변신한 플레이어)의 메시를 바닥으로 인정한다.
 *  - 올라설 수 없는 캐릭터(동물 AI, 동물로 변신한 플레이어, 학생/교수 모습) 위로 떨어지면 그 위에 서지 못한다.
 *    닿은 자리에서 멈춘 뒤 그 캐릭터에서 튕겨 낸다. (그냥 두면 캡슐이 다른 캐릭터를 무시해서 그 캐릭터를 통과해 버린다)
 *  - 물체 변신(스태틱 메시)은 기존 검사를 그대로 쓴다. 위에 올라선 캐릭터는 물체 변신한 쪽의 이동을 막지 않는다.
 *
 * 움직이는 플레이어 위에서 떨어뜨리기
 *  - 밟고 있는 바닥(무브먼트 베이스)이 다른 플레이어이고 그 플레이어가 움직이고 있으면, 이동 직전에 위에 선 캐릭터를 Launch로 튕겨 낸다.
 *    (밑 플레이어가 움직이는 반대 방향으로 밀고 위로 살짝 띄움 → 낙하 상태가 되어 밑 플레이어에서 떨어진다)
 *  - 밑 플레이어의 속도만 보므로 제자리 회전(위치 고정)이나 가만히 서 있는 경우에는 떨어지지 않는다.
 *  - 서버/클라가 같은 검사를 하므로 부모 CMC 예측/보정이 그대로 동작
 *
 * 매 틱: 밟은 바닥 기울기에 맞춰 메시만 기울임 (보이는 것만)
 *
 * 네트워크: 서버/클라가 같은 검사를 하므로 부모 CMC 예측/보정이 그대로 동작
 *
 * 위치 고정 (학생: 이동하지 않고 A/D로 제자리 회전)
 *  - 회전 입력을 입력 핸들러에서 직접 돌리지 않고, 이동 데이터(압축 플래그)에 실어 서버로 보냄
 *  - 서버/클라가 PhysicsRotation에서 같은 입력으로 같은 회전을 계산 → 예측, MoveCombine, 재실행, 서버 권위가 그대로 동작
 *  - 서버가 위치 보정을 보낼 때 서버의 회전도 함께 보냄 (ShouldCorrectRotation)
 *    → 클라이언트가 보정 후 이동을 다시 실행할 때 같은 회전이 한 번 더 더해지는 것을 막음
 *  - 위치 고정이 아닌 이동(교수, AI 동물, 평소의 학생)은 기존 동작과 같음
 *
 * 달리기 (학생, 교수)
 *  - 걷기/달리기 전환을 RPC로 MaxWalkSpeed를 바꾸지 않고, 이동 데이터(압축 플래그)에 실어 서버로 보냄
 *    → 서버가 클라이언트와 같은 이동에서 같은 속도(GetMaxSpeed)를 써서, 달리기를 시작/멈출 때 위치 보정이 생기지 않는다.
 *  - 걷기 속도는 MaxWalkSpeed, 달리기 속도는 MaxRunSpeed (둘 다 캐릭터의 Current 속도 값을 복제로 받아 설정)
 */
UCLASS()
class NINJAACADEMY_API UNACharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual bool ShouldCorrectRotation() const override;
	virtual float GetMaxSpeed() const override;

protected:
	virtual void BeginPlay() override;
	virtual bool MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep,
										  FHitResult* OutHit = nullptr, ETeleportType Teleport = ETeleportType::None) override;
	virtual bool FloorSweepTest(FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel,
								const struct FCollisionShape& CollisionShape, const struct FCollisionQueryParams& Params, const struct FCollisionResponseParams& ResponseParam) const override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void UpdateCharacterStateAfterMovement(float DeltaSeconds) override;
	virtual void ControlledCharacterMove(const FVector& InputVector, float DeltaSeconds) override;
	virtual void PhysicsRotation(float DeltaTime) override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;

public:
	// 이 캐릭터를 조종하는 머신에서, 위치 고정을 원하는지 알려 준다. (서버는 이동 데이터로 받는다)
	void SetWantsPositionLock(bool bWants) { bPositionLockIntent = bWants; }

	// 위치 고정 중 회전 입력 (-1: 왼쪽, 1: 오른쪽). 다음 이동에 쓰이고 비워진다. (AddMovementInput과 같은 방식)
	void SetPositionLockTurnInput(float Input) { PendingPositionLockTurn = Input; }

	// 지금 처리 중인 이동이 위치 고정인지. 이동마다 서버와 클라이언트가 같은 값을 쓴다.
	bool IsPositionLocked() const { return bWantsPositionLock; }

	// 이번 이동의 위치 고정 상태. 이동 데이터(압축 플래그)로 서버에 전달되므로 외부에서 직접 쓰지 않는다.
	bool bWantsPositionLock = false;
	int8 PositionLockTurn = 0;

	// 이 캐릭터를 조종하는 머신에서, 달리기를 원하는지 알려 준다. (서버는 이동 데이터로 받는다)
	void SetWantsToRun(bool bWants) { bRunIntent = bWants; }

	// 달릴 때의 최대 속도. 걸을 때는 MaxWalkSpeed를 쓴다. 서버와 클라이언트가 같은 값을 써야 한다.
	void SetMaxRunSpeed(float InMaxRunSpeed) { MaxRunSpeed = InMaxRunSpeed; }

	// 이번 이동의 달리기 상태. 이동 데이터(압축 플래그)로 서버에 전달되므로 외부에서 직접 쓰지 않는다.
	// 걷기/달리기 전환이 이동 데이터와 함께 가기 때문에, 서버와 클라이언트가 같은 이동에서 같은 속도를 쓴다.
	bool bWantsToRun = false;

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

	// 캐릭터끼리 충돌을 맡는 스켈레탈 메시 (학생, 교수, AI, 동물 변신 모두 자기 메시 / 메시 콜리전이 꺼져 있거나 물체 변신이면 nullptr)
	const UPrimitiveComponent* GetPawnBodyComponent(const UPrimitiveComponent* DisguiseBody) const;

	// 메시 모양들을 Delta만큼 쓸어서 다른 캐릭터의 메시에 처음 막히는 지점을 구함 (0~1, 안 막히면 1)
	float SweepBodyAgainstPawns(const UPrimitiveComponent* Body, const FVector& Delta, FHitResult& OutHit) const;

	// 낙하 중 캡슐이 다른 캐릭터의 메시 위에 닿는 지점을 구함 (0~1, 안 닿으면 1)
	// 닿은 캐릭터가 올라설 수 없는 캐릭터면 OutUnclimbablePawn에 그 캐릭터를 돌려줌 (올라설 수 있는 캐릭터면 nullptr 그대로)
	float SweepLanding(const FVector& Delta, FHitResult& OutHit, const APawn*& OutUnclimbablePawn) const;

	// 올라설 수 없는 캐릭터 위에서 튕겨 낼 속도 (FromPawn 반대쪽으로 밀고 위로 띄움)
	FVector GetKnockOffVelocityFrom(const AActor* FromPawn) const;

	// 움직이는 플레이어 위에 서 있어서 떨어져야 하면, 튕겨 낼 속도를 구함 (아니면 false)
	bool GetKnockOffVelocity(FVector& OutLaunchVelocity) const;

	// 캡슐이 CapsuleTransform에 있을 때의 검사 모양들
	//  - 동물: Physics Asset 캡슐들. bExcludeLowShapes가 true면 발바닥 + IgnoreBodyHeight 보다 아래로 내려오는 캡슐(다리)을 제외 (벽 검사용)
	//          false면 모든 캡슐 (캐릭터끼리 충돌용. 작은 동물은 몸 전체가 낮아서 제외하면 모양이 남지 않는다)
	//  - 물체: 메시를 감싸는 상자 하나 (깊이 계산용)
	void GetBodyShapes(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, bool bExcludeLowShapes, TArray<FBodyShape>& OutShapes) const;

	// 캡슐이 CapsuleTransform에 있을 때 변신 메시가 벽에 박힌 깊이의 합 (cm, 안 박혔으면 0)
	float GetPenetrationDepth(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform) const;

	// 밟은 바닥 기울기에 맞춰 메시를 천천히 기울임 (캡슐은 세워 둠)
	void UpdateSlopeTilt(UPrimitiveComponent* Body, float DeltaTime);

public:
	// 캡슐 바닥에서 이 높이까지는 메시 "벽 검사" 안 함 (턱, 계단은 캡슐이 넘어가므로). 캐릭터끼리 충돌에는 적용되지 않는다.
	//  - 동물: 이 높이보다 아래로 내려오는 Physics Asset 캡슐(다리)을 벽 검사에서 제외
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

	// 밟고 있는 플레이어가 움직이면 떨어질지 여부
	UPROPERTY(EditAnywhere, Category = "Knock Off")
	bool bKnockOffFromMovingPlayer;

	// 밑 플레이어가 이 속도(cm/s)보다 빠르게 움직이면 "움직인다"고 본다. (정지 직전의 미세한 속도로 떨어지지 않게)
	UPROPERTY(EditAnywhere, Category = "Knock Off", meta = (ClampMin = "0", EditCondition = "bKnockOffFromMovingPlayer"))
	float KnockOffBaseSpeed;

	// 튕겨 낼 때 밑 플레이어가 움직이는 반대 방향으로 미는 속도(cm/s). 밑 플레이어 위를 벗어날 만큼 커야 다시 올라서지 않는다.
	UPROPERTY(EditAnywhere, Category = "Knock Off", meta = (ClampMin = "0", EditCondition = "bKnockOffFromMovingPlayer"))
	float KnockOffPushSpeed;

	// 튕겨 낼 때 위로 띄우는 속도(cm/s). 0이면 바로 다시 밑 플레이어 위에 착지하므로 0보다 커야 한다.
	UPROPERTY(EditAnywhere, Category = "Knock Off", meta = (ClampMin = "1", EditCondition = "bKnockOffFromMovingPlayer"))
	float KnockOffHopSpeed;

private:
	// 로컬 플레이어가 원하는 위치 고정 여부. 이동 재실행이 bWantsPositionLock을 덮어써도 영향받지 않도록 따로 둔다.
	bool bPositionLockIntent = false;

	// 로컬 플레이어가 원하는 달리기 여부. 이동 재실행이 bWantsToRun을 덮어써도 영향받지 않도록 따로 둔다.
	bool bRunIntent = false;

	float MaxRunSpeed = 0.f;

	// 아직 이동에 쓰이지 않은 회전 입력
	float PendingPositionLockTurn = 0.f;

	// 위치 고정 중 회전 속도 (초당 도). BeginPlay에서 NADataAsset의 값을 읽는다. (서버와 클라이언트가 같은 값을 써야 한다)
	float PositionLockTurnRate = 120.f;

	// 지금 메시가 캡슐 기준으로 기울어져 있는 정도
	FQuat SlopeTilt = FQuat::Identity;

	// 이번 이동에서 위로 떨어진, 올라설 수 없는 캐릭터. 이동이 끝나면 그 캐릭터에서 튕겨 내고 비운다. (이동마다 새로 정하므로 서버/클라이언트 재실행에도 남지 않음)
	TWeakObjectPtr<const APawn> UnclimbablePawnLandedOn;
};
