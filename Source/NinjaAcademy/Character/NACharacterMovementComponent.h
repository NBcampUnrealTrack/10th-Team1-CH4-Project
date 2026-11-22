// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"

#include "NACharacterMovementComponent.generated.h"

class USkeletalMesh;

/**
 * 캐릭터끼리 충돌은 엔진 기본(캡슐)에 맡기고, 캡슐로 표현되지 않는 몸만 추가로 검사하는 CharacterMovement
 *
 * 몸 모양별 충돌 (설정은 ANAPlayerCharacter::ApplyBodyCollision)
 *  - 사람 모습 (학생, 교수): 캡슐만 Pawn을 막는다. 메시는 Pawn을 무시한다. → 엔진 기본 동작 그대로
 *  - 동물 모습 (동물 AI, 동물로 변신한 플레이어): 캡슐과 Physics Asset 메시가 모두 Pawn을 막는다.
 *      사족 보행 동물은 캡슐 반지름이 높이보다 커질 수 없어서 캡슐로는 몸 전체를 못 감싼다.
 *      그래서 이동 전에 Physics Asset 캡슐들을 이동 방향으로 쓸어서, 캡슐 바깥으로 튀어나온 몸(머리, 꼬리)이 다른 캐릭터에 먼저 닿으면 거기까지만 이동한다.
 *      제자리 회전도 상대에 더 깊이 겹치게 되면 되돌린다. 이 모양들은 애니메이션 포즈가 아니라 기본 포즈로 만든다. (서버와 클라이언트가 같은 판정을 하도록)
 *  - 물체 변신: 캡슐은 Pawn을 무시하고 DisguiseStaticMeshComponent의 스태틱 메시만 충돌한다.
 *      이동 후 스태틱 메시가 벽에 전보다 더 깊이 박혔으면 되돌리고 "막혔다"고 알려준다. (바닥, 경사로, 계단처럼 위를 보는 면은 캡슐 담당)
 *      올라설 수 없는 캐릭터(사람, 동물 모습)는 동물 몸과 같이, 이동 전에 상자를 쓸어서 닿기 직전에 멈춘다. 겹치지 않으므로 상대가 밀려나거나 떨리지 않는다.
 *      이 상자는 메시 바닥 면적 그대로 발바닥부터 PawnGuardHeight까지 올라가는 기둥이다. 메시만 쓰면 작은 물체가 상대 캡슐의 둥근 아랫부분 밑으로 파고들 수 있고,
 *      낮게 점프한 캐릭터 밑으로도 지나갈 수 있다. 기둥은 어떤 높이에서든 상대의 발 밑으로 들어갈 수 없게 한다. (상대 위에 올라서 있는 것은 제외)
 *      물체 모습의 캡슐은 메시 안쪽에 들어가는 크기로 줄어든다. (ANAPlayerCharacter::UpdateCapsuleSize, AStudentCharacter::GetObjectBodyCapsuleSize)
 *      사람 크기의 투명한 캡슐이 벽, 다른 물체와 먼저 부딪히지 않고, 낮은 물체는 캡슐의 수직 벽 부분에 닿아 엔진의 턱 오르기로 올라선다. (캡슐이 크면 낮은 물체의 윗면 가장자리에 걸려 떨린다)
 *      캡슐이 메시보다 좁으므로 벽에는 메시가 먼저 닿을 수 있다. 위의 벽 검사가 막고, 막힌 이동은 그 벽 면을 따라 미끄러진다.
 *      캡슐이 메시보다 높은 물체(작은 물체는 턱을 오르려고 캡슐을 키운다)에서는 그 위에 올라선 다른 물체의 메시가 캡슐 안에 들어올 수 있다. (탑을 쌓은 경우)
 *
 * 부딪혔을 때
 *  - 서로 밀지 않는다. 다른 캐릭터는 월드의 벽과 같이 막기만 하고, 막힌 쪽이 벽을 따라 미끄러지거나 제자리에 선다.
 *  - 엔진은 캐릭터끼리 겹치면(네트워크 지연으로 상대 위치가 겹쳐 들어오는 경우 등) 겹침을 풀려고 캐릭터를 밀어낸다.
 *    그래서 캐릭터와의 겹침은 밀어내지 않고(GetPenetrationAdjustment), 이미 겹쳐 있어도 밖으로 나가는 이동은 막지 않는다. 더 깊이 들어가는 이동만 막힌다.
 *    2cm 이하로 살짝 겹친 것은 엔진이 풀게 둔다. (안 풀면 겹친 채로 나가는 방향 말고는 모든 이동이 막혀서, 옆면에 붙은 채 움직이지도 점프하지도 못한다)
 *  - 변신 등으로 갑자기 크게 겹치면(탑의 밑 플레이어가 변신을 풀 때 등) 밀어서 풀 수 없으므로, 겹쳐 있는 동안은 서로 무시해서 걸어 나오게 한다. (UpdateOverlappedPawnIgnores)
 *  - 캐릭터에 막혀 제자리에 서 있어도 이동 입력이 있으면 속도를 유지해서(UpdateCharacterStateAfterMovement) 걷기 애니메이션이 계속 재생된다.
 *
 * 올라서기 (엔진 기본 동작)
 *  - 다른 캐릭터 위에 올라서면 ACharacter::BaseChange가 그 캐릭터의 CanBeBaseForCharacter를 확인한다.
 *    false면 UCharacterMovementComponent::JumpOff가 불려서 통통 튀며 미끄러져 내려온다. (동물 AI, 학생/교수 모습, 동물 변신)
 *    엔진 기본은 너무 세게 튕겨 내서 속도를 JumpOffMaxSpeed, JumpOffMaxHopSpeed로 줄인다.
 *  - 물체로 변신한 플레이어만 true라서 그 위에 설 수 있다. 걸어서 부딪히면(턱 오르기, 경사로, 바닥 높이 보정 등 엔진 기본 동작) 올라서고, 점프해서 위에 떨어져도 선다. 밑 플레이어가 움직이면 위에 선 캐릭터는 무브먼트 베이스로 같이 실려 간다.
 *    밑 플레이어가 돌면 위에 선 캐릭터도 같이 돈다. (엔진 기본 무브먼트 베이스 동작) 다만 캐릭터 위에서는 메시를 기울이지 않는다.
 *  - 물체 변신을 푼 플레이어의 새 캡슐에 몸이 겹쳤거나 그 위에 서 있던 플레이어는 겹친 채로 남지 않고 바깥쪽으로 튕겨 난다. (EjectFrom. ANAPlayerCharacter::ApplyBodyCollision이 서버에서 부른다)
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
	virtual FVector GetPenetrationAdjustment(const FHitResult& Hit) const override;
	virtual void JumpOff(AActor* MovementBaseActor) override;
	virtual void SetBase(UPrimitiveComponent* NewBase, const FName BoneName = NAME_None, bool bNotifyActor = true) override;
	virtual void FindFloor(const FVector& CapsuleLocation, FFindFloorResult& OutFloorResult, bool bCanUseCachedLocation, const FHitResult* DownwardSweepResult = nullptr) const override;
	virtual bool CanStepUp(const FHitResult& Hit) const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual bool ShouldCorrectRotation() const override;
	virtual float GetMaxSpeed() const override;

protected:
	virtual void BeginPlay() override;
	virtual bool MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep,
										  FHitResult* OutHit = nullptr, ETeleportType Teleport = ETeleportType::None) override;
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

	// Other가 변신을 풀어 캡슐이 생겼는데 이 캐릭터가 그 안에 겹쳐 있거나 그 위에 서 있을 때 부른다. 모든 머신에서 부른다.
	//  - 튕겨 나는 동안(EjectIgnoreDuration)은 Other를 이동에서 무시한다. 겹친 채로는 Other의 몸에 막혀서 튕겨 나지 못하고 제자리에 걸리기 때문이다.
	//    조종하는 클라이언트도 똑같이 무시해야 서버와 같은 이동을 예측해서, 서버 보정으로 겹친 자리에 되돌려지지 않는다.
	//  - bLaunch가 true(서버)면 Other의 바깥쪽으로 튕겨 낸다. 방향은 Other의 위치에서 이 캐릭터로 향하는 수평 방향이다. (엔진 기본 JumpOff는 무작위 방향이다)
	void EjectFrom(const AActor* Other, bool bLaunch);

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

	// 캡슐이 이미 겹쳐 있는 다른 캐릭터를, 겹침이 풀릴 때까지 캡슐 이동에서 무시한다.
	// 변신으로 갑자기 겹친 경우(탑의 밑 플레이어가 변신을 풀면 위 플레이어가 새 캡슐 안에 들어온다, 낮은 물체는 캡슐이 메시보다 높아서 위에 선 플레이어의 메시가 캡슐 안에 들어온다)
	// 엔진은 겹침을 밀어서 풀지만 우리는 밀지 않으므로(GetPenetrationAdjustment), 겹친 채로 서로 막혀 못 빠져나오거나 바닥 검사가 흔들린다.
	// 무시하는 동안은 서로 자유롭게 움직여 걸어 나올 수 있고, 겹침이 풀리면 다시 서로 막는다. 위에 올라서 있는 것(밀어서 풀 방향이 위쪽)은 겹침으로 보지 않는다.
	// 엔진이 풀어 주는 2cm 이하의 겹침(PawnDepenetrationLimit)도 무시하지 않는다.
	// 물체 몸은 몸 위에 서 있는 캐릭터만 무시한다. 다른 물체의 메시가 캡슐에 겹치는 일이 있는데, 이것까지 무시하면 두 물체의 메시가 서로 통과한다.
	void UpdateOverlappedPawnIgnores();

	// 캡슐과 함께 검사할 몸 (플레이어: 변신 상태에 따라 / AI 동물: SkeletalMesh / 사람 모습이거나 없으면 nullptr)
	//  - 동물: 스켈레탈 메시 (Physics Asset)
	//  - 물체: DisguiseStaticMeshComponent
	UPrimitiveComponent* GetBodyComponent() const;

	// 변신한 몸(동물: Physics Asset 모양들 / 물체: 상자)을 Delta만큼 쓸어서 올라설 수 없는 다른 캐릭터에 처음 막히는 지점을 구함 (0~1, 안 막히면 1)
	float SweepBodyAgainstPawns(const UPrimitiveComponent* Body, const FVector& Delta, FHitResult& OutHit) const;

	// 변신한 몸이 CapsuleTransform에 있을 때 올라설 수 없는 다른 캐릭터에 겹친 깊이의 합 (cm, 안 겹쳤으면 0)
	float GetPawnPenetrationDepth(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform) const;

	// Other가 내 몸(Body) 위에 서 있거나, 내가 Other 위에 서 있는가. 이런 캐릭터와는 서로 막지 않는다.
	// 무브먼트 베이스가 그 몸이라는 것만으로는 부족하고, 발이 그 몸 높이의 절반보다 위에 있어야 한다. (IsStandingOnTop)
	// 베이스만 보면 옆에서 겹친 캐릭터가 베이스로 잡히는 순간 이 몸이 그 캐릭터를 막지 않게 되어, 몸이 그대로 파고들어 그 캐릭터를 끌고 다닌다.
	bool IsRidingOrCarrying(const APawn* Other, const UPrimitiveComponent* Body) const;

	// Character의 발이 Base 바운드 높이의 절반보다 위에 있는가. 땅에 서서 옆에서 겹쳐 있으면 false
	static bool IsStandingOnTop(const ACharacter* Character, const UPrimitiveComponent* Base);

	// 캡슐이 CapsuleTransform에 있을 때의 검사 모양들
	//  - 동물: Physics Asset 캡슐/구/상자들. bExcludeLowShapes가 true면 발바닥 + IgnoreBodyHeight 보다 아래로 내려오는 모양(다리)을 제외 (벽 검사용)
	//          false면 모든 모양 (캐릭터끼리 충돌용. 작은 동물은 몸 전체가 낮아서 제외하면 모양이 남지 않는다)
	//  - 물체: 메시를 감싸는 상자 하나
	//          bExcludeLowShapes가 true면 IgnoreBodyHeight만큼 들어 올린 상자 (벽 검사용)
	//          false면 메시 바닥 면적 그대로 발바닥부터 PawnGuardHeight까지 올라가는, 똑바로 선 기둥 (캐릭터끼리 충돌용. 경사에 맞춰 메시가 기울어도 기울지 않는다)
	void GetBodyShapes(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, bool bExcludeLowShapes, TArray<FBodyShape>& OutShapes) const;

	// 캡슐이 CapsuleTransform에 있을 때 변신 메시가 벽에 박힌 깊이의 합 (cm, 안 박혔으면 0)
	// OutPushDirection: 박힘을 풀려면 몸을 밀어야 하는 방향(벽 면의 바깥 방향). 막힌 이동이 그 벽을 따라 미끄러질 방향을 정하는 데 쓴다. (박히지 않았으면 0)
	float GetPenetrationDepth(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, FVector* OutPushDirection = nullptr) const;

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

	// 물체 변신의 몸이 올라설 수 없는 캐릭터와 부딪힐 때 쓰는 기둥의 높이(cm). 메시 바닥 면적 그대로 발바닥부터 이 높이까지 막는다.
	// 사람 캡슐보다 조금 높게 둔다. 낮으면 작은 물체가 상대 발 밑이나 낮게 뛴 캐릭터 밑으로 들어갈 수 있다.
	UPROPERTY(EditAnywhere, Category = "Body Collision", meta = (ClampMin = "0"))
	float PawnGuardHeight = 180.f;

	// 경사면에 맞춰 메시가 기울어지는 속도
	UPROPERTY(EditAnywhere, Category = "Body Collision", meta = (ClampMin = "0"))
	float SlopeTiltSpeed = 10.f;

	// 검사 모양 그리기 (초록: 안 박힘, 빨강: 박힘)
	UPROPERTY(EditAnywhere, Category = "Body Collision")
	bool bDebugBodyCollision = false;

	// 올라설 수 없는 캐릭터 위에서 튕겨 날 때의 최대 수평 속도(cm/s)
	// 엔진 기본은 달리기 속도의 85%라서 달리다 올라서면 너무 세게 튕겨 난다.
	UPROPERTY(EditAnywhere, Category = "Jump Off", meta = (ClampMin = "0"))
	float JumpOffMaxSpeed = 250.f;

	// 튕겨 날 때 위로 띄우는 최대 속도(cm/s). 엔진 기본은 점프 속도의 절반이다. 0이면 바로 다시 그 위에 올라서므로 0보다 커야 한다.
	UPROPERTY(EditAnywhere, Category = "Jump Off", meta = (ClampMin = "1"))
	float JumpOffMaxHopSpeed = 200.f;

	// 밑 플레이어가 변신을 풀 때 위에 선 캐릭터가 튕겨 나는 수평 속도(cm/s). (EjectFrom)
	UPROPERTY(EditAnywhere, Category = "Eject", meta = (ClampMin = "0"))
	float EjectSpeed = 350.f;

	// 튕겨 날 때 위로 띄우는 속도(cm/s). 새로 생긴 캡슐 위로 떨어지지 않고 바깥으로 벗어날 만큼 떠야 한다.
	UPROPERTY(EditAnywhere, Category = "Eject", meta = (ClampMin = "1"))
	float EjectHopSpeed = 250.f;

	// 튕겨 나는 동안 변신을 푼 캐릭터를 이동에서 무시하는 시간(초). 튕겨 나 착지할 때까지의 시간보다 길어야 한다.
	UPROPERTY(EditAnywhere, Category = "Eject", meta = (ClampMin = "0"))
	float EjectIgnoreDuration = 1.f;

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

	// 캡슐이 이동에서 무시 중인, 겹쳐 있는 다른 캐릭터 (UpdateOverlappedPawnIgnores)
	TSet<TWeakObjectPtr<const AActor>> IgnoredOverlappedPawns;

	// 이번 이동을 시작할 때의 캡슐 Transform. 이동이 끝난 뒤 물체 몸이 다른 캐릭터에 새로 겹쳤는지 확인하는 데 쓴다.
	FTransform TickStartTransform;
	bool bHasTickStartTransform = false;

	// 튕겨 나는 동안 이동에서 무시 중인 캐릭터와, 무시를 끝낼 시각 (EjectFrom)
	TWeakObjectPtr<const AActor> EjectedFromActor;
	double EjectIgnoreEndTime = 0.0;

	// 진단 로그 (콘솔 NA.Collision.Log 0으로 끈다)
	TWeakObjectPtr<const AActor> EjectLogActor;
	double EjectLogEndTime = 0.0;
	double NextEjectLogTime = 0.0;
	double NextOverlapLogTime = 0.0;

	// 동물 몸의 검사 모양에 쓰는, 메시의 기본 포즈(Reference Pose)에서 본마다의 컴포넌트 공간 Transform (GetBodyShapes). 메시가 바뀔 때만 다시 만든다.
	mutable TWeakObjectPtr<const USkeletalMesh> RefPoseMesh;
	mutable TArray<FTransform> RefPoseComponentSpace;

	// 이번 이동에서 다른 캐릭터에 막혔는가. 막혀서 제자리에 서 있어도 걷기 애니메이션이 재생되도록 속도를 유지하는 데 쓴다.
	bool bBlockedByPawn = false;

	// 이번 이동에서 속도 계산(CalcVelocity)이 낸, 막히기 전의 속도
	FVector IntendedVelocity = FVector::ZeroVector;
};
